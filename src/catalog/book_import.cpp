#include "catalog/book_service.h"
#include "catalog/catalog_xlsx.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSqlError>
#include <QSqlQuery>
#include <utility>

namespace {
QString normalizeHeader(QString value)
{
    value = value.trimmed();
    if (value == "编号" || value == "书号" || value == "书籍编号") return "图书编号";
    if (value == "图书名称" || value == "书籍名称") return "书名";
    if (value == "馆藏" || value == "馆藏总量" || value == "馆藏数" || value == "数量"
        || value == "库存数量" || value == "馆藏数量（册）") return "馆藏数量";
    if (value == "图书分类" || value == "类别") return "分类";
    return value;
}

BookImportResult failed(const QString &message)
{
    BookImportResult result;
    result.error = message;
    return result;
}

QString reportPath(const QString &path)
{
    const QFileInfo file(path);
    const QString base = file.completeBaseName().left(60) + "_导入错误_"
        + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString name = file.dir().filePath(base + ".xlsx");
    for (int i = 2; QFileInfo::exists(name); ++i)
        name = file.dir().filePath(base + "_" + QString::number(i) + ".xlsx");
    return name;
}

struct Stock {
    int id;
    int borrowed;
    int category;
};
} // namespace

QStringList CatalogService::importHeaders()
{
    return {"图书编号", "书名", "作者", "馆藏数量", "分类"};
}

BookImportResult CatalogService::importExcel(const UserSession &session, const QString &path,
                                             bool preview)
{
    const auto permission = requireAdmin(session);
    if (!permission.ok())
        return failed(permission.message);

    QList<CatalogXlsx::Row> input;
    QString error;
    if (!CatalogXlsx::read(path, &input, &error))
        return failed(error);
    const auto header = input.takeFirst();
    if (!header.error.isEmpty())
        return failed("表头应为纯文本，请使用导入模板。");
    const QStringList fields = importHeaders();
    QList<int> columns;
    for (const QString &field : fields) {
        int index = -1;
        for (int col = 0; col < header.cells.size(); ++col) {
            if (normalizeHeader(header.cells[col]) != field)
                continue;
            if (index >= 0)
                return failed(QStringLiteral("表头“%1”重复，请只保留一列。").arg(field));
            index = col;
        }
        if (index < 0 && field != "分类")
            return failed(QStringLiteral("第一张工作表缺少“%1”列，请核对表头。").arg(field));
        columns.append(index);
    }
    if (input.isEmpty())
        return failed("工作表只有表头，请先填写图书信息。");

    BookImportResult result;
    QHash<QString, int> occurrences;
    for (const auto &source : std::as_const(input)) {
        BookImportRow row;
        row.number = source.number;
        row.error = source.error;
        for (int col : std::as_const(columns))
            row.values.append(source.cells.value(col).trimmed());
        ++occurrences[row.values.first().toCaseFolded()];
        result.rows.append(row);
    }

    // 在同一份库存快照下校验和写入。只有确认导入才提交，异常时整批回滚。
    if (!m_db.transaction())
        return failed("数据库正忙，无法启动导入。请稍后重试。");
    auto rollback = qScopeGuard([this] { m_db.rollback(); });
    QHash<QString, Stock> books;
    QHash<QString, int> categories;
    QSqlQuery query(m_db);
    if (!query.exec("SELECT id, code, total_count - available_count, category_id FROM books"))
        return failed(query.lastError().text());
    while (query.next()) {
        const auto key = query.value(1).toString().toCaseFolded();
        if (!occurrences.contains(key))
            continue;
        if (books.contains(key))
            return failed(QStringLiteral("数据库内有多个编号匹配 %1，无法确定要更新的书目。").arg(key));
        books.insert(key, {query.value(0).toInt(), query.value(2).toInt(), query.value(3).toInt()});
    }
    if (query.lastError().isValid() || !query.exec("SELECT name, id FROM categories"))
        return failed(query.lastError().text());
    while (query.next())
        categories.insert(query.value(0).toString(), query.value(1).toInt());
    if (query.lastError().isValid())
        return failed(query.lastError().text());
    query.finish();

    QSqlQuery insert(m_db), update(m_db), categoryInsert(m_db);
    if (!preview) {
        if (!insert.prepare("INSERT INTO books (title, author, total_count, available_count, "
                            "category_id, code) VALUES (?, ?, ?, ?, ?, ?)")
            || !update.prepare("UPDATE books SET title = ?, author = ?, total_count = ?, "
                               "available_count = ?, category_id = ? WHERE id = ?")
            || !categoryInsert.prepare("INSERT INTO categories (name) VALUES (?)"))
            return failed("无法准备批量写入，请检查数据库结构。");
    }

    static const QRegularExpression integer(QStringLiteral("^[0-9]+(?:\\.0+)?$"));
    QList<QStringList> errors;
    for (auto &row : result.rows) {
        const QStringList &v = row.values;
        const QString key = v[0].toCaseFolded();
        const auto stock = books.value(key, {0, 0, categories.value("未分类", 1)});
        row.existing = stock.id != 0;
        bool ok = false;
        const int total = v[3].section('.', 0, 0).toInt(&ok);
        QStringList reasons;
        if (!row.error.isEmpty())
            reasons << row.error;
        if (!v[0].isEmpty() && occurrences.value(key) > 1)
            reasons << "本表中图书编号重复，请只保留一行";
        const bool validNumber = ok && integer.match(v[3]).hasMatch();
        const QString validation = validateDraft({v[0], v[1], v[2], validNumber ? total : 0});
        if (!validation.isEmpty())
            reasons << validation;
        if (!validNumber)
            reasons << "馆藏数量必须是 0 到 100000 的整数，不能为负数或小数";
        else if (!row.existing && total == 0)
            reasons << "新增图书的馆藏数量至少为 1 册";
        else if (total < stock.borrowed)
            reasons << QStringLiteral("已借出 %1 册，馆藏数量不能少于 %1 册").arg(stock.borrowed);
        if (v[4].size() > 30)
            reasons << "分类不能超过 30 个字符";

        if (!reasons.isEmpty()) {
            row.error = reasons.join(QStringLiteral("；"));
            ++result.rejected;
            errors.append(v + QStringList{QString::number(row.number), row.error});
            continue;
        }
        if (row.existing)
            ++result.updated;
        else
            ++result.added;
        if (preview)
            continue;

        int category = stock.category;
        if (!v[4].isEmpty()) {
            if (!categories.contains(v[4])) {
                categoryInsert.bindValue(0, v[4]);
                if (!categoryInsert.exec())
                    return failed(categoryInsert.lastError().text());
                categories.insert(v[4], categoryInsert.lastInsertId().toInt());
            }
            category = categories.value(v[4]);
        }
        // 编号只用于匹配，保留原书的主键、在架状态和借阅关系。
        QSqlQuery &save = row.existing ? update : insert;
        save.bindValue(0, v[1]);
        save.bindValue(1, v[2]);
        save.bindValue(2, total);
        save.bindValue(3, total - stock.borrowed);
        save.bindValue(4, category);
        save.bindValue(5, row.existing ? QVariant(stock.id) : QVariant(v[0]));
        if (!save.exec() || save.numRowsAffected() != 1)
            return failed(QStringLiteral("第 %1 行写入失败，整批未导入。%2")
                          .arg(row.number).arg(save.lastError().text()));
    }

    if (preview)
        return result;
    if (!errors.isEmpty()) {
        result.errorFile = reportPath(path);
        const auto headers = fields + QStringList{"原始行号", "错误原因"};
        if (!CatalogXlsx::write(result.errorFile, headers, errors, &error))
            return failed(QStringLiteral("错误表未保存，本次未导入。%1").arg(error));
    }
    if (!m_db.commit()) {
        if (!result.errorFile.isEmpty())
            QFile::remove(result.errorFile);
        return failed("数据库提交失败，本次导入已撤销。");
    }
    rollback.dismiss();
    return result;
}
