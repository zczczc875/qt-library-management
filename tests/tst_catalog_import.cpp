#include "accounts/password_hasher.h"
#include "app/library_database.h"
#include "catalog/book_service.h"
#include "catalog/admin_catalog_page.h"
#include "catalog/book_import_dialog.h"
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include "catalog/catalog_xlsx.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>

namespace {
const UserSession admin{1, QStringLiteral("25334162"), UserRole::Admin, {}};
const UserSession reader{2, QStringLiteral("25334044"), UserRole::Reader, {}};
const QStringList headers{"图书编号", "书名", "作者", "馆藏数量", "分类"};
} // namespace

class TestCatalogImport : public QObject
{
    Q_OBJECT

    std::optional<QTemporaryDir> dir;
    std::optional<LibraryDatabase> db;
    QString path;
    QString error;

    QStringList workbooks() const
    {
        return QDir(dir->path()).entryList({"*.xlsx"}, QDir::Files);
    }

private slots:
    void init()
    {
        dir.emplace();
        QVERIFY(dir->isValid());
        path = dir->filePath("图书 导入.xlsx");
        error.clear();
        db.emplace();
        QVERIFY2(db->open(dir->filePath("demo.sqlite3"), &error), qPrintable(error));
        QVERIFY2(db->seedDemo(PasswordHasher(1000), &error), qPrintable(error));
    }

    void cleanup()
    {
        db.reset();
        dir.reset();
    }

    void requiresAdminAndRequiredHeaders()
    {
        CatalogService service(db->database());
        const QList<QStringList> data{{"B-01", "书名", "作者", "3"}};
        QVERIFY2(CatalogXlsx::write(path, headers.mid(0, 4), data, &error), qPrintable(error));
        QVERIFY(!service.importExcel(reader, path).error.isEmpty());
        QVERIFY(!service.importExcel(reader, path, true).error.isEmpty());
        QVERIFY(!service.importExcel({}, path).error.isEmpty());
        QCOMPARE(service.searchBooks(admin, "B-01", true).books.size(), 0);

        // 缺少必填的数量列应作为整份文件的错误处理。
        const QString bad = dir->filePath("缺少表头.xlsx");
        QVERIFY2(CatalogXlsx::write(bad, headers.mid(0, 3), {{"B-02", "书名", "作者"}}, &error),
                 qPrintable(error));
        QVERIFY(!service.importExcel(admin, bad).error.isEmpty());
        QCOMPARE(service.searchBooks(admin, "B-02", true).books.size(), 0);
        const auto result = service.importExcel(admin, path);
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.added, 1);
        QVERIFY(result.errorFile.isEmpty());
        QCOMPARE(workbooks().size(), 2);
    }

    void validRowsKeepLoansAndInactiveState()
    {
        CatalogService service(db->database());
        const QList<QStringList> data{
            {"000123", "A & B <新版>", "李明", "3", "工程技术"},
            {"demo-001", "星港图书馆（新版）", "顾小舟", "5", ""},
            {"DEMO-003", "旧城书房（新版）", "林远帆", "4", "文学"}};
        QVERIFY2(CatalogXlsx::write(path, headers, data, &error), qPrintable(error));
        const auto result = service.importExcel(admin, path);
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.added, 1);
        QCOMPARE(result.updated, 2);
        QCOMPARE(result.rejected, 0);
        QVERIFY(result.errorFile.isEmpty());
        QCOMPARE(workbooks().size(), 1);

        const auto books = service.searchBooks(admin, "000123").books;
        QCOMPARE(books.size(), 1);
        QCOMPARE(books.first().code, QStringLiteral("000123"));
        QCOMPARE(books.first().title, data.at(0).at(1));
        QCOMPARE(books.first().availableCount, 3);
        QCOMPARE(books.first().categoryName, QStringLiteral("工程技术"));
        const auto onLoan = service.getBook(admin, 1).book;
        QCOMPARE(onLoan.title, data.at(1).at(1));
        QCOMPARE(onLoan.totalCount, 5);
        QCOMPARE(onLoan.availableCount, 4);
        QCOMPARE(onLoan.categoryName, QStringLiteral("科幻文学"));
        const auto inactive = service.getBook(admin, 3).book;
        QVERIFY(!inactive.isActive);
        QCOMPARE(inactive.categoryName, QStringLiteral("文学"));
        QCOMPARE(inactive.availableCount, 4);
    }

    void previewPartialImportAndCorrectedRetry()
    {
        CatalogService service(db->database());
        const QList<QStringList> data{
            {"NEW-1", "新增", "作者", "2", "新分类"},
            {"DUP-1", "重复甲", "作者", "1", "文学"},
            {"DEMO-001", "数量太少", "作者", "0", "文学"},
            {"NEG-1", "负数", "作者", "-1", "文学"},
            {"dup-1", "重复乙", "作者", "2", "文学"},
            {"BAD-1", "非整数", "作者", "1.5", "文学"},
            {"DEMO-002", "有效更新", "作者", "9", "文学"}};
        QVERIFY2(CatalogXlsx::write(path, headers, data, &error), qPrintable(error));
        const auto preview = service.importExcel(admin, path, true);
        QVERIFY2(preview.error.isEmpty(), qPrintable(preview.error));
        QCOMPARE(preview.added, 1);
        QCOMPARE(preview.updated, 1);
        QCOMPARE(preview.rejected, 5);
        QCOMPARE(workbooks().size(), 1);
        QCOMPARE(service.searchBooks(admin, "NEW-1").books.size(), 0);
        QCOMPARE(service.getBook(admin, 2).book.totalCount, 1);
        QSqlQuery q(db->database());
        QVERIFY(q.exec("SELECT COUNT(*) FROM categories WHERE name = '新分类'") && q.next());
        QCOMPARE(q.value(0).toInt(), 0);
        q.finish();

        const auto result = service.importExcel(admin, path);
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.added, 1);
        QCOMPARE(result.updated, 1);
        QCOMPARE(result.rejected, 5);
        QCOMPARE(service.searchBooks(admin, "NEW-1").books.size(), 1);
        QCOMPARE(service.getBook(admin, 2).book.availableCount, 8);
        QCOMPARE(service.getBook(admin, 1).book.totalCount, 2);
        QCOMPARE(service.searchBooks(admin, "DUP-1").books.size(), 0);
        QCOMPARE(workbooks().size(), 2);

        QList<CatalogXlsx::Row> rows;
        QVERIFY2(CatalogXlsx::read(result.errorFile, &rows, &error), qPrintable(error));
        QCOMPARE(rows.size(), 6);
        const auto columns = rows.takeFirst().cells;
        for (const auto &name : headers)
            QVERIFY(columns.contains(name));
        const auto source = columns.indexOf("原始行号");
        const auto reason = columns.indexOf("错误原因");
        QVERIFY(source >= 0 && reason >= 0);
        QSet<int> rejected{3, 4, 5, 6, 7};
        QList<QStringList> fixed;
        for (const auto &row : rows) {
            auto cells = row.cells;
            const int line = cells.value(source).toInt();
            QVERIFY(rejected.remove(line));
            QVERIFY(!cells.value(reason).trimmed().isEmpty());
            QCOMPARE(cells.value(columns.indexOf("书名")), data.at(line - 2).at(1));
            if (line == 6)
                cells[columns.indexOf("图书编号")] = "DUP-2";
            cells[columns.indexOf("馆藏数量")] = "7";
            fixed.append(cells);
        }
        QVERIFY(rejected.isEmpty());
        // 保留错误簿中的两列诊断信息，仅修正业务字段后再次导入。
        QVERIFY2(CatalogXlsx::write(result.errorFile, columns, fixed, &error), qPrintable(error));
        const auto retry = service.importExcel(admin, result.errorFile);
        QVERIFY2(retry.error.isEmpty(), qPrintable(retry.error));
        QCOMPARE(retry.added, 4);
        QCOMPARE(retry.updated, 1);
        QCOMPARE(retry.rejected, 0);
        QVERIFY(retry.errorFile.isEmpty());
        QCOMPARE(service.getBook(admin, 1).book.availableCount, 6);
        QCOMPARE(workbooks().size(), 2);
    }

    void allInvalidRowsStillProduceReport()
    {
        CatalogService service(db->database());
        const QList<QStringList> data{{"BAD-2", "", "作者", "2", "文学"},
                                      {"BAD-3", "无效数量", "作者", "两本", "文学"}};
        QVERIFY2(CatalogXlsx::write(path, headers, data, &error), qPrintable(error));
        const auto result = service.importExcel(admin, path);
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.added + result.updated, 0);
        QCOMPARE(result.rejected, 2);
        QVERIFY(QFileInfo::exists(result.errorFile));
        QCOMPARE(workbooks().size(), 2);
    }

    void previewAndImportJinYongWorkbook()
    {
        const auto sample = QFileInfo(QString::fromUtf8(__FILE__)).dir().filePath(
            QStringLiteral("金庸武侠小说导入测试.xlsx"));
        QVERIFY2(!sample.isEmpty() && QFile::copy(sample, path), qPrintable(sample));
        CatalogService service(db->database());
        AdminCatalogPage catalog(&service, admin);
        auto *entry = catalog.findChild<QPushButton *>("importExcelButton");
        QVERIFY(entry && entry->isEnabled());
        auto *status = catalog.findChild<QLabel *>("statusLabel");
        QVERIFY(status && status->isHidden());
        BookImportDialog dialog(&service, admin);
        auto *confirm = dialog.findChild<QPushButton *>("confirmImportButton");
        auto *table = dialog.findChild<QTableWidget *>("importPreview");
        QVERIFY(confirm && table);
        QVERIFY(!confirm->isEnabled());
        auto *summary = dialog.findChild<QLabel *>("importSummary");
        QVERIFY(summary && summary->isHidden());
        auto visibleLabels = [&dialog] {
            QStringList labels;
            for (auto *label : dialog.findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly))
                if (!label->isHidden() && !label->text().isEmpty())
                    labels.append(label->text());
            return labels;
        };
        QCOMPARE(visibleLabels(), QStringList{QStringLiteral("从 Excel 导入图书")});
        dialog.previewFile(path);
        QVERIFY(!summary->isHidden());
        QCOMPARE(visibleLabels().size(), 3); // 标题、文件名、统计
        QVERIFY(summary->text().contains("不合规 2"));
        QVERIFY2(dialog.resultData().ok(), qPrintable(dialog.resultData().error));
        QVERIFY(confirm->isEnabled());
        QCOMPARE(table->rowCount(), 10);
        QCOMPARE(dialog.resultData().added, 8);
        QCOMPARE(dialog.resultData().rejected, 2);
        QCOMPARE(service.searchBooks(admin, "WX-").books.size(), 0);
        QCOMPARE(workbooks().size(), 1);
        confirm->click();
        QVERIFY2(dialog.completed(), qPrintable(dialog.resultData().error));
        QCOMPARE(visibleLabels().size(), 3);
        QCOMPARE(dialog.resultData().added, 8);
        QCOMPARE(dialog.resultData().rejected, 2);
        const auto result = service.searchBooks(admin, "WX-");
        QCOMPARE(result.books.size(), 8);
        int count = 0;
        for (const auto &book : result.books) {
            QCOMPARE(book.author, QStringLiteral("金庸"));
            QCOMPARE(book.categoryName, QStringLiteral("武侠"));
            count += book.totalCount;
        }
        QCOMPARE(count, 52);
        QCOMPARE(service.getBook(admin, 1).book.totalCount, 2);
        QList<CatalogXlsx::Row> errors;
        const auto report = dialog.resultData().errorFile;
        QVERIFY2(CatalogXlsx::read(report, &errors, &error), qPrintable(error));
        QCOMPARE(errors.size(), 3);
        QCOMPARE(errors.at(1).cells.at(5), QStringLiteral("10"));
        QCOMPARE(errors.at(2).cells.at(5), QStringLiteral("11"));
        QVERIFY(errors.at(1).cells.at(6).contains("负数"));
        QVERIFY(errors.at(2).cells.at(6).contains("已借出"));
        const auto out = qEnvironmentVariable("CATALOG_IMPORT_TEST_OUTPUT");
        if (!out.isEmpty()) {
            QDir().mkpath(out);
            QVERIFY(QFile::copy(report, QDir(out).filePath("rejected.xlsx")));
            dialog.grab().save(QDir(out).filePath("import.png"));
        }
    }

    void rejectsDamagedFileAndHandlesReorderedColumns()
    {
        CatalogService service(db->database());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not an Excel file");
        file.close();
        QVERIFY(!service.importExcel(admin, path).ok());
        QVERIFY(CatalogXlsx::write(path, {"作者", "馆藏总量", "编号", "书名"},
                                   {{"张三", "12", "ALT-01", "测试书名"}}, &error));
        const auto result = service.importExcel(admin, path);
        QVERIFY2(result.ok(), qPrintable(result.error));
        QCOMPARE(result.added, 1);
        QCOMPARE(workbooks().size(), 1);
        QCOMPARE(service.searchBooks(admin, "ALT-01").books.first().totalCount, 12);
    }

    void databaseFailureRollsBackWholeBatch()
    {
        CatalogService service(db->database());
        QSqlQuery q(db->database());
        QVERIFY(q.exec("CREATE TEMP TRIGGER stop_import BEFORE INSERT ON books "
                       "WHEN NEW.code = 'STOP-1' BEGIN SELECT RAISE(ABORT, 'stop_import'); END"));
        const QList<QStringList> data{{"DEMO-001", "改名", "作者", "6", "文学"},
                                      {"OK-1", "新增", "作者", "2", "回滚分类"},
                                      {"STOP-1", "触发失败", "作者", "3", "文学"}};
        QVERIFY2(CatalogXlsx::write(path, headers, data, &error), qPrintable(error));
        const auto result = service.importExcel(admin, path);
        QVERIFY(!result.error.isEmpty());
        QCOMPARE(service.getBook(admin, 1).book.title, QStringLiteral("星港图书馆"));
        QCOMPARE(service.getBook(admin, 1).book.totalCount, 2);
        QCOMPARE(service.searchBooks(admin, "OK-1").books.size(), 0);
        QVERIFY(q.exec("SELECT COUNT(*) FROM categories WHERE name = '回滚分类'") && q.next());
        QCOMPARE(q.value(0).toInt(), 0);
        q.finish();
        QVERIFY(q.exec("DROP TRIGGER stop_import"));
        const auto retry = service.importExcel(admin, path);
        QVERIFY2(retry.error.isEmpty(), qPrintable(retry.error));
        QCOMPARE(retry.added, 2);
        QCOMPARE(retry.updated, 1);
    }
};

QTEST_MAIN(TestCatalogImport)
#include "tst_catalog_import.moc"
