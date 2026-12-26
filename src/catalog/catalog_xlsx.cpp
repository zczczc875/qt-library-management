#include "catalog/catalog_xlsx.h"

// ZIP 操作集中在此处，避免其余模块依赖 Qt 的私有头文件。
#include <QtCore/private/qzipreader_p.h>
#include <QtCore/private/qzipwriter_p.h>
#include <QBuffer>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace CatalogXlsx {
namespace {
constexpr int maxRows = 10001; // 含表头
constexpr int maxColumns = 128;
constexpr int mb = 1024 * 1024;

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

// 接受常见的绝对路径和相对工作簿路径。只读取内存中的 ZIP 条目。
QString targetPath(const QString &target)
{
    return QDir::cleanPath(target.startsWith('/') ? target.mid(1) : "xl/" + target);
}

bool findParts(QZipReader &zip, QString &sheet, QString &strings)
{
    QXmlStreamReader workbook(zip.fileData("xl/workbook.xml"));
    QString id;
    while (!workbook.atEnd()) {
        workbook.readNext();
        if (workbook.isStartElement() && workbook.name() == u"sheet") {
            for (const auto &attr : workbook.attributes())
                if (attr.name() == u"id")
                    id = attr.value().toString();
            break;
        }
    }
    if (id.isEmpty())
        return false;
    QXmlStreamReader rels(zip.fileData("xl/_rels/workbook.xml.rels"));
    while (!rels.atEnd()) {
        rels.readNext();
        if (!rels.isStartElement() || rels.name() != u"Relationship")
            continue;
        const auto attrs = rels.attributes();
        if (attrs.value("TargetMode") == u"External")
            continue;
        const QString path = targetPath(attrs.value("Target").toString());
        const auto type = attrs.value("Type");
        if (type.endsWith(u"/worksheet") && attrs.value("Id") == id)
            sheet = path;
        if (type.endsWith(u"/sharedStrings"))
            strings = path;
    }
    return !rels.hasError() && !sheet.isEmpty();
}

// 富文本可能分为多段 <r><t>，不把拼音注释 <rPh> 拼到原文中。
QString textRuns(QXmlStreamReader &xml)
{
    QString result;
    while (xml.readNextStartElement()) {
        if (xml.name() == u"t")
            result += xml.readElementText();
        else if (xml.name() == u"r") {
            while (xml.readNextStartElement()) {
                if (xml.name() == u"t")
                    result += xml.readElementText();
                else
                    xml.skipCurrentElement();
            }
        } else
            xml.skipCurrentElement();
    }
    return result;
}

int columnOf(QStringView reference)
{
    int n = 0;
    for (const auto ch : reference) {
        if (ch.isDigit())
            break;
        const int digit = ch.toUpper().unicode() - 'A' + 1;
        if (digit < 1 || digit > 26 || n > maxColumns)
            return -1;
        n = n * 26 + digit;
    }
    return n - 1;
}

QString cellValue(QXmlStreamReader &xml, const QStringList &strings, QString &error)
{
    const QString type = xml.attributes().value("t").toString();
    QString value, formula;
    bool hasFormula = false;
    while (xml.readNextStartElement()) {
        if (xml.name() == u"v")
            value = xml.readElementText();
        else if (xml.name() == u"is")
            value = textRuns(xml);
        else if (xml.name() == u"f") {
            hasFormula = true;
            formula = xml.readElementText();
        } else
            xml.skipCurrentElement();
    }
    if (hasFormula) {
        error = QStringLiteral("请将公式粘贴为值后导入");
        return "=" + formula;
    }
    if (type == "s") {
        bool ok = false;
        const int index = value.toInt(&ok);
        if (!ok || index < 0 || index >= strings.size()) {
            xml.raiseError(QStringLiteral("无法找到单元格文本"));
            return {};
        }
        value = strings.at(index);
    } else if (type == "e" || type == "b" || type == "d") {
        error = QStringLiteral("单元格包含错误值、布尔值或日期，请填入文本或整数");
    }
    return value;
}
} // namespace

bool read(const QString &path, QList<Row> *rows, QString *error)
{
    rows->clear();
    if (error)
        error->clear();
    const QFileInfo file(path);
    if (file.suffix().compare("xlsx", Qt::CaseInsensitive) != 0)
        return fail(error, QStringLiteral("请将表格另存为 .xlsx 格式后再导入。"));
    if (!file.isFile() || !file.isReadable() || file.size() > 16 * mb)
        return fail(error, QStringLiteral("文件无法读取或超过 16 MB，请检查文件路径和大小。"));
    QZipReader zip(path);
    const auto entries = zip.fileInfoList();
    qint64 size = 0;
    for (const auto &entry : entries) {
        if (entry.size < 0 || entry.size > 24 * mb || (size += entry.size) > 64 * mb)
            return fail(error, QStringLiteral("解压后的表格过大，请拆分后导入。"));
    }

    QString sheet, shared;
    if (!zip.isReadable() || !findParts(zip, sheet, shared))
        return fail(error, QStringLiteral("未找到第一张工作表。请确认文件未加密，且为有效的 Excel 工作簿。"));
    QStringList strings;
    if (!shared.isEmpty()) {
        QXmlStreamReader text(zip.fileData(shared));
        while (!text.atEnd()) {
            text.readNext();
            if (text.isStartElement() && text.name() == u"si") {
                if (strings.size() >= 300000)
                    return fail(error, QStringLiteral("文本条目过多，请拆分工作簿。"));
                strings.append(textRuns(text));
            }
        }
        if (text.hasError())
            return fail(error, QStringLiteral("工作簿的共享文本已损坏。"));
    }

    QXmlStreamReader xml(zip.fileData(sheet));
    int lastRow = 0;
    qint64 chars = 0;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != u"row")
            continue;
        Row row;
        const auto attrs = xml.attributes();
        row.number = attrs.hasAttribute("r") ? attrs.value("r").toInt() : lastRow + 1;
        if (row.number <= lastRow || row.number > 1048576)
            return fail(error, QStringLiteral("工作表行号异常，请重新保存文件。"));
        lastRow = row.number;
        int nextColumn = 0;
        while (xml.readNextStartElement()) {
            if (xml.name() != u"c") {
                xml.skipCurrentElement();
                continue;
            }
            const auto cell = xml.attributes();
            const int col = cell.hasAttribute("r") ? columnOf(cell.value("r")) : nextColumn;
            if (col < nextColumn || col >= 16384)
                return fail(error, QStringLiteral("第 %1 行单元格位置异常。").arg(lastRow));
            nextColumn = col + 1;
            const QString value = cellValue(xml, strings, row.error);
            if (value.trimmed().isEmpty())
                continue;
            if (col >= maxColumns || (chars += value.size()) > 8 * mb || value.size() > 32767)
                return fail(error, QStringLiteral("表格内容过大，请只保留图书信息列并分批导入。"));
            while (row.cells.size() <= col)
                row.cells.append(QString());
            row.cells[col] = value;
        }
        if (!row.cells.isEmpty() || !row.error.isEmpty())
            rows->append(row);
        if (rows->size() > maxRows)
            return fail(error, QStringLiteral("每次最多导入 10000 行书目，请分批导入。"));
    }
    if (xml.hasError() || zip.status() != QZipReader::NoError)
        return fail(error, QStringLiteral("工作表内容损坏，无法读取。请重新保存后重试。"));
    if (rows->isEmpty())
        return fail(error, QStringLiteral("第一张工作表为空。"));
    return true;
}

namespace {
const char contentTypes[] = R"xml(<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
<Default Extension="xml" ContentType="application/xml"/>
<Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>
<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>
<Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/>
</Types>)xml";
const char rootRels[] = R"xml(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/>
</Relationships>)xml";
const char workbookRels[] = R"xml(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/>
<Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/>
</Relationships>)xml";
const char workbook[] = R"xml(<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">
<sheets><sheet name="图书导入" sheetId="1" r:id="rId1"/></sheets></workbook>)xml";
const char styles[] = R"xml(<styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">
<fonts count="3"><font><sz val="11"/><name val="Microsoft YaHei"/></font><font><b/><color rgb="FFFFFFFF"/><sz val="11"/><name val="Microsoft YaHei"/></font><font><color rgb="FFAC3322"/><sz val="11"/><name val="Microsoft YaHei"/></font></fonts>
<fills count="4"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill><fill><patternFill patternType="solid"><fgColor rgb="FF205A6B"/><bgColor indexed="64"/></patternFill></fill><fill><patternFill patternType="solid"><fgColor rgb="FFFFF1E9"/><bgColor indexed="64"/></patternFill></fill></fills>
<borders count="1"><border><left/><right/><top/><bottom/><diagonal/></border></borders>
<cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs>
<cellXfs count="3">
<xf xfId="0" fontId="0" fillId="0" borderId="0" numFmtId="0" applyAlignment="1"><alignment vertical="center"/></xf>
<xf xfId="0" fontId="1" fillId="2" borderId="0" numFmtId="0" applyFill="1" applyFont="1" applyAlignment="1"><alignment vertical="center"/></xf>
<xf xfId="0" fontId="2" fillId="3" borderId="0" numFmtId="0" applyFill="1" applyFont="1" applyAlignment="1"><alignment vertical="center" wrapText="1"/></xf>
</cellXfs><cellStyles count="1"><cellStyle name="Normal" xfId="0" builtinId="0"/></cellStyles></styleSheet>)xml";

QByteArray worksheet(const QStringList &headers, const QList<QStringList> &data)
{
    QByteArray bytes;
    QXmlStreamWriter xml(&bytes);
    xml.writeStartDocument();
    xml.writeStartElement("worksheet");
    xml.writeDefaultNamespace("http://schemas.openxmlformats.org/spreadsheetml/2006/main");
    xml.writeStartElement("sheetViews");
    xml.writeStartElement("sheetView");
    xml.writeAttribute("workbookViewId", "0");
    xml.writeEmptyElement("pane");
    xml.writeAttribute("ySplit", "1");
    xml.writeAttribute("topLeftCell", "A2");
    xml.writeAttribute("state", "frozen");
    xml.writeEndElement();
    xml.writeEndElement();
    xml.writeStartElement("cols");
    for (int i = 0; i < headers.size(); ++i) {
        xml.writeEmptyElement("col");
        xml.writeAttribute("min", QString::number(i + 1));
        xml.writeAttribute("max", QString::number(i + 1));
        xml.writeAttribute("width", headers.at(i) == "错误原因" ? "58" : (i == 1 ? "30" : "18"));
        xml.writeAttribute("customWidth", "1");
    }
    xml.writeEndElement();
    xml.writeStartElement("sheetData");
    for (int r = 0; r <= data.size(); ++r) {
        const auto &values = r == 0 ? headers : data.at(r - 1);
        xml.writeStartElement("row");
        xml.writeAttribute("r", QString::number(r + 1));
        xml.writeAttribute("ht", r == 0 ? "26" : "32");
        xml.writeAttribute("customHeight", "1");
        for (int i = 0; i < headers.size(); ++i) {
            xml.writeStartElement("c");
            xml.writeAttribute("r", QChar('A' + i) + QString::number(r + 1));
            xml.writeAttribute("s", r == 0 ? "1" : (headers.at(i) == "错误原因" ? "2" : "0"));
            xml.writeAttribute("t", "inlineStr");
            xml.writeStartElement("is");
            xml.writeStartElement("t");
            xml.writeAttribute("xml:space", "preserve");
            xml.writeCharacters(values.value(i));
            xml.writeEndElement();
            xml.writeEndElement();
            xml.writeEndElement();
        }
        xml.writeEndElement();
    }
    xml.writeEndDocument();
    return xml.hasError() ? QByteArray() : bytes;
}
} // namespace

bool write(const QString &path, const QStringList &headers, const QList<QStringList> &data,
           QString *error)
{
    if (error)
        error->clear();
    if (headers.isEmpty() || headers.size() > 26 || data.size() >= maxRows)
        return fail(error, QStringLiteral("导出行列数超出范围。"));
    const QByteArray sheet = worksheet(headers, data);
    if (sheet.isEmpty())
        return fail(error, QStringLiteral("无法生成工作表，请检查单元格内容。"));
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    QZipWriter zip(&buffer);
    zip.addFile("[Content_Types].xml", QByteArray(contentTypes));
    zip.addFile("_rels/.rels", QByteArray(rootRels));
    zip.addFile("xl/workbook.xml", QByteArray(workbook));
    zip.addFile("xl/_rels/workbook.xml.rels", QByteArray(workbookRels));
    zip.addFile("xl/styles.xml", QByteArray(styles));
    zip.addFile("xl/worksheets/sheet1.xml", sheet);
    zip.close();
    if (zip.status() != QZipWriter::NoError)
        return fail(error, QStringLiteral("无法生成 Excel 文件。"));
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(buffer.data()) != buffer.size() || !out.commit())
        return fail(error, QStringLiteral("无法保存文件，请检查目录写入权限或关闭已打开的表格。%1").arg(out.errorString()));
    return true;
}
} // namespace CatalogXlsx
