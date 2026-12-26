#include "catalog/book_import_dialog.h"
#include "catalog/catalog_xlsx.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace {
QString initialFolder()
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int level = 0; level < 5; ++level) {
        for (const auto &name : {QStringLiteral("测试记录与截图"), QStringLiteral("tests")}) {
            if (dir.exists(name + "/金庸武侠小说导入测试.xlsx"))
                return dir.filePath(name);
        }
        if (!dir.cdUp())
            break;
    }
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}
} // namespace

BookImportDialog::BookImportDialog(CatalogService *service, const UserSession &session, QWidget *parent)
    : QDialog(parent), m_service(service), m_session(session)
{
    setWindowTitle("批量导入图书");
    setObjectName("bookImportDialog");
    resize(1000, 630);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);
    auto *title = new QLabel("从 Excel 导入图书", this);
    title->setStyleSheet("font-size: 21px; font-weight: bold; color: #293f3a;");
    layout->addWidget(title);
    auto *help = new QLabel("第一张工作表须有图书编号、书名、作者、馆藏数量，分类可选。"
                            "相同编号会更新原书，馆藏数量填总册数，不会改变已借数量。", this);
    help->setWordWrap(true);
    layout->addWidget(help);
    auto *fileRow = new QHBoxLayout;
    m_choose = new QPushButton("选择 Excel 文件", this);
    m_choose->setObjectName("chooseExcelButton");
    m_template = new QPushButton("保存空白模板", this);
    m_filename = new QLabel("支持 .xlsx 文件，最多 10,000 条书目", this);
    m_filename->setTextFormat(Qt::PlainText);
    m_filename->setWordWrap(true);
    fileRow->addWidget(m_choose);
    fileRow->addWidget(m_filename, 1);
    fileRow->addWidget(m_template);
    layout->addLayout(fileRow);

    m_summary = new QLabel("选好文件后可先预览，确认后才会写入馆藏。", this);
    m_summary->setTextFormat(Qt::PlainText);
    m_summary->setObjectName("importSummary");
    m_summary->setStyleSheet("font-weight: bold; color: #205e57;");
    layout->addWidget(m_summary);
    m_table = new QTableWidget(this);
    m_table->setObjectName("importPreview");
    const auto labels = QStringList{"行号"} + CatalogService::importHeaders() + QStringList{"检查结果"};
    m_table->setColumnCount(labels.size());
    m_table->setHorizontalHeaderLabels(labels);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(35);
    const int widths[] = {68, 120, 177, 104, 106, 99};
    for (int i = 0; i < 6; ++i)
        m_table->setColumnWidth(i, widths[i]);
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    layout->addWidget(m_table, 1);
    m_note = new QLabel("不合规的行会跳过并另存到原表同一文件夹。全部合规时不生成错误表。", this);
    m_note->setWordWrap(true);
    m_note->setTextFormat(Qt::PlainText);
    m_note->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_note);
    auto *actions = new QHBoxLayout;
    m_open = new QPushButton("打开错误表", this);
    m_open->hide();
    m_close = new QPushButton("取消", this);
    m_import = new QPushButton("确认导入", this);
    m_import->setObjectName("confirmImportButton");
    m_import->setProperty("role", "primary");
    m_import->setEnabled(false);
    actions->addWidget(m_open);
    actions->addStretch();
    actions->addWidget(m_close);
    actions->addWidget(m_import);
    layout->addLayout(actions);

    connect(m_choose, &QPushButton::clicked, this, &BookImportDialog::chooseFile);
    connect(m_template, &QPushButton::clicked, this, &BookImportDialog::saveTemplate);
    connect(m_import, &QPushButton::clicked, this, &BookImportDialog::confirm);
    connect(m_close, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_open, &QPushButton::clicked, this, [this] {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_result.errorFile)))
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_result.errorFile).absolutePath()));
    });
}

void BookImportDialog::chooseFile()
{
    const auto path = QFileDialog::getOpenFileName(this, "选择图书表格",
        m_source.filePath().isEmpty() ? initialFolder() : m_source.absolutePath(), "Excel 工作簿 (*.xlsx)");
    if (!path.isEmpty())
        previewFile(path);
}

void BookImportDialog::saveTemplate()
{
    QString path = QFileDialog::getSaveFileName(this, "保存空白导入模板", "图书导入模板.xlsx",
                                                "Excel 工作簿 (*.xlsx)");
    if (path.isEmpty())
        return;
    if (!path.endsWith(".xlsx", Qt::CaseInsensitive))
        path += ".xlsx";
    QString error;
    if (!CatalogXlsx::write(path, CatalogService::importHeaders(), {}, &error))
        QMessageBox::warning(this, "模板未保存", error);
    else
        m_note->setText("模板已保存到 " + QDir::toNativeSeparators(path));
}

void BookImportDialog::previewFile(const QString &path)
{
    m_source = QFileInfo(path);
    m_filename->setText(m_source.fileName());
    m_filename->setToolTip(m_source.absoluteFilePath());
    m_source.stat();
    m_result = m_service->importExcel(m_session, m_source.absoluteFilePath(), true);
    render(false);
}

void BookImportDialog::confirm()
{
    const QFileInfo current(m_source.filePath());
    if (current.size() != m_source.size() || current.lastModified() != m_source.lastModified()) {
        previewFile(current.filePath());
        if (m_result.ok())
            m_note->setText("文件已变更，请核对新的预览后再次确认。");
        return;
    }
    m_result = m_service->importExcel(m_session, current.absoluteFilePath());
    render(true);
}

void BookImportDialog::render(bool completed)
{
    m_import->setEnabled(m_result.ok());
    if (!m_result.ok()) {
        m_table->setRowCount(0);
        m_summary->setText("未导入，请检查后重新选择文件。");
        m_note->setText(m_result.error);
        return;
    }
    const int valid = m_result.added + m_result.updated;
    // 优先展示问题行，保留原始行号，不改变报告内的顺序。
    QList<int> order;
    for (const bool invalid : {true, false}) {
        for (int i = 0; i < m_result.rows.size() && order.size() < 200; ++i)
            if (m_result.rows.at(i).error.isEmpty() != invalid)
                order.append(i);
    }
    const int shown = order.size();
    m_summary->setText((completed ? QStringLiteral("已处理") : QStringLiteral("预览"))
        + QStringLiteral(" %1 行    新增 %2    更新 %3    不合规 %4")
              .arg(m_result.rows.size()).arg(m_result.added).arg(m_result.updated).arg(m_result.rejected)
        + (shown < m_result.rows.size() ? QStringLiteral("    仅预览 200 行，问题行优先") : QString()));
    m_table->setRowCount(0);
    m_table->setRowCount(shown);
    for (int r = 0; r < shown; ++r) {
        const auto &row = m_result.rows.at(order.at(r));
        const bool failed = !row.error.isEmpty();
        const QString state = failed ? row.error : (row.existing ? "更新" : "新增");
        const auto cells = QStringList{QString::number(row.number)} + row.values + QStringList{state};
        for (int c = 0; c < cells.size(); ++c) {
            auto *item = new QTableWidgetItem(cells.at(c));
            item->setToolTip(cells.at(c).toHtmlEscaped());
            if (failed)
                item->setForeground(QColor("#a33224"));
            m_table->setItem(r, c, item);
        }
        if (failed)
            m_table->resizeRowToContents(r);
    }
    m_table->scrollToTop();
    if (!completed) {
        m_import->setText(valid > 0 ? QStringLiteral("确认导入 %1 行").arg(valid) : "生成错误表");
        m_note->setText(m_result.rejected ? "红色行不会写入。确认后将把这些行和错误原因另存到原表同一文件夹。"
                                         : "全部通过校验，本次不会生成错误表。");
        return;
    }
    m_completed = true;
    m_choose->setEnabled(false);
    m_template->hide();
    m_import->hide();
    m_close->setText("完成");
    m_close->setFocus();
    m_open->setVisible(!m_result.errorFile.isEmpty());
    m_note->setText(m_result.errorFile.isEmpty() ? "所有书目已成功导入。"
        : "请修正错误表后重新导入。文件已保存到 " + QDir::toNativeSeparators(m_result.errorFile));
}
