#include "catalog/admin_catalog_page.h"
#include "catalog/admin_loan_page.h"
#include "catalog/book_service.h"
#include "common/session.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QtTest>

#ifndef CATALOG_SCHEMA_FILE
#error "CATALOG_SCHEMA_FILE must point to tests/fixtures/schema_contract.sql"
#endif

namespace {

bool applySchema(QSqlDatabase db)
{
    QFile schema(QStringLiteral(CATALOG_SCHEMA_FILE));
    if (!schema.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QString script;
    for (const QString &line : QString::fromUtf8(schema.readAll()).split(QLatin1Char('\n'))) {
        if (line.trimmed().startsWith(QLatin1String("--")))
            continue;
        script += line + QLatin1Char('\n');
    }
    for (const QString &statement : script.split(QLatin1Char(';'))) {
        const QString trimmed = statement.trimmed();
        if (trimmed.isEmpty())
            continue;
        QSqlQuery query(db);
        if (!query.exec(trimmed))
            return false;
    }
    return true;
}

class FakeLoanQuery : public ILoanQuery {
public:
    LoanListResult result;

    LoanListResult listLoans(const UserSession &) override { return result; }
};

// 表格按书名排序，测试按编号定位行，避免依赖中文排序结果。
int rowOfCode(QTableWidget *table, const QString &code)
{
    for (int row = 0; row < table->rowCount(); ++row) {
        if (table->item(row, 0) && table->item(row, 0)->text() == code)
            return row;
    }
    return -1;
}

} // namespace

class TestCatalogUi : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void pageListsBooksWithStock();
    void searchFiltersRows();
    void inactiveBooksHiddenUntilToggled();
    void selectionDrivesButtons();
    void loanPageRendersRecords();
    void loanPageShowsFailureMessage();

private:
    QSqlDatabase openDatabase();

    QString m_dbPath;
    QSqlDatabase m_db;
    int m_counter = 0;
};

void TestCatalogUi::init()
{
    // 数据库文件直接放在项目内的 .test-work 目录：沙箱环境会限制新建子目录的写入权限。
    const QString workBase = QDir::currentPath() + QStringLiteral("/.test-work");
    QVERIFY(QDir().mkpath(workBase));

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                     QStringLiteral("catalog_ui_%1").arg(++m_counter));
    m_dbPath = QStringLiteral("%1/ui_%2.db").arg(workBase).arg(m_counter);
    m_db.setDatabaseName(m_dbPath);
    QVERIFY2(m_db.open(), qPrintable(m_db.lastError().text()));
    QVERIFY(applySchema(m_db));

    QSqlQuery seed(m_db);
    QVERIFY(seed.exec(QStringLiteral(
        "INSERT INTO users (id, username, display_name, password_hash, role, is_active) VALUES "
        "(1, 'admin', '管理员', 'x', 'admin', 1), (2, 'reader', '张同学', 'x', 'reader', 1)")));
    QVERIFY(seed.exec(QStringLiteral(
        "INSERT INTO books (code, title, author, total_count, available_count, is_active) VALUES "
        "('B-1001', '算法导论', 'Cormen', 3, 2, 1),"
        "('B-1002', '深入理解计算机系统', 'Bryant', 1, 0, 1),"
        "('B-1003', '已下架书目', '匿名', 2, 2, 0)")));
    QVERIFY(seed.exec(QStringLiteral(
        "INSERT INTO loans (book_id, reader_id, borrowed_at, returned_at) VALUES "
        "(1, 2, '2026-03-01T09:30:00', '2026-03-05T10:00:00'),"
        "(2, 2, '2026-03-06T14:10:00', NULL)")));
}

void TestCatalogUi::cleanup()
{
    if (m_db.isOpen())
        m_db.close();
    const QString name = QStringLiteral("catalog_ui_%1").arg(m_counter);
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
    QFile::remove(m_dbPath);
    QFile::remove(m_dbPath + QStringLiteral("-journal"));
    QFile::remove(m_dbPath + QStringLiteral("-wal"));
}

void TestCatalogUi::pageListsBooksWithStock()
{
    CatalogService service(m_db);
    UserSession admin;
    admin.userId = 1;
    admin.role = UserRole::Admin;

    AdminCatalogPage page(&service, admin);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("bookTable"));
    QVERIFY(table);

    QCOMPARE(table->rowCount(), 2); // 默认只显示在架图书
    QCOMPARE(table->columnCount(), 7);

    const int row = rowOfCode(table, QStringLiteral("B-1001"));
    QVERIFY(row >= 0);
    QCOMPARE(table->item(row, 1)->text(), QStringLiteral("算法导论"));
    QCOMPARE(table->item(row, 3)->text(), QStringLiteral("3"));
    QCOMPARE(table->item(row, 4)->text(), QStringLiteral("2"));
    QCOMPARE(table->item(row, 5)->text(), QStringLiteral("1"));
    QCOMPARE(table->item(row, 6)->text(), QStringLiteral("在架"));

    const int borrowedAllRow = rowOfCode(table, QStringLiteral("B-1002"));
    QVERIFY(borrowedAllRow >= 0);
    QCOMPARE(table->item(borrowedAllRow, 4)->text(), QStringLiteral("0"));
}

void TestCatalogUi::searchFiltersRows()
{
    CatalogService service(m_db);
    UserSession admin;
    admin.userId = 1;
    admin.role = UserRole::Admin;

    AdminCatalogPage page(&service, admin);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("bookTable"));
    auto *edit = page.findChild<QLineEdit *>(QStringLiteral("searchEdit"));
    auto *button = page.findChild<QPushButton *>(QStringLiteral("searchButton"));
    QVERIFY(table && edit && button);

    edit->setText(QStringLiteral("Bryant"));
    button->click();
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(table->item(0, 0)->text(), QStringLiteral("B-1002"));

    edit->setText(QStringLiteral("查无此书"));
    button->click();
    QCOMPARE(table->rowCount(), 0);

    edit->clear();
    button->click();
    QCOMPARE(table->rowCount(), 2);
}

void TestCatalogUi::inactiveBooksHiddenUntilToggled()
{
    CatalogService service(m_db);
    UserSession admin;
    admin.userId = 1;
    admin.role = UserRole::Admin;

    AdminCatalogPage page(&service, admin);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("bookTable"));
    auto *toggle = page.findChild<QCheckBox *>(QStringLiteral("showInactiveCheck"));
    QVERIFY(table && toggle);

    QCOMPARE(table->rowCount(), 2);
    toggle->setChecked(true);
    QCOMPARE(table->rowCount(), 3);
    const int inactiveRow = rowOfCode(table, QStringLiteral("B-1003"));
    QVERIFY(inactiveRow >= 0);
    QCOMPARE(table->item(inactiveRow, 6)->text(), QStringLiteral("已下架"));
    toggle->setChecked(false);
    QCOMPARE(table->rowCount(), 2);
}

void TestCatalogUi::selectionDrivesButtons()
{
    CatalogService service(m_db);
    UserSession admin;
    admin.userId = 1;
    admin.role = UserRole::Admin;

    AdminCatalogPage page(&service, admin);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("bookTable"));
    auto *editButton = page.findChild<QPushButton *>(QStringLiteral("editButton"));
    auto *offButton = page.findChild<QPushButton *>(QStringLiteral("deactivateButton"));
    auto *onButton = page.findChild<QPushButton *>(QStringLiteral("reactivateButton"));
    QVERIFY(table && editButton && offButton && onButton);

    QVERIFY(!editButton->isEnabled());
    QVERIFY(!offButton->isEnabled());
    QVERIFY(!onButton->isEnabled());

    table->selectRow(rowOfCode(table, QStringLiteral("B-1001")));
    QVERIFY(editButton->isEnabled());
    QVERIFY(offButton->isEnabled());
    QVERIFY(!onButton->isEnabled());

    auto *toggle = page.findChild<QCheckBox *>(QStringLiteral("showInactiveCheck"));
    toggle->setChecked(true);
    table->selectRow(rowOfCode(table, QStringLiteral("B-1003"))); // 已下架那一行
    QVERIFY(editButton->isEnabled());
    QVERIFY(!offButton->isEnabled());
    QVERIFY(onButton->isEnabled());
}

void TestCatalogUi::loanPageRendersRecords()
{
    FakeLoanQuery fake;
    LoanRecord returned;
    returned.id = 1;
    returned.bookId = 1;
    returned.bookCode = QStringLiteral("B-1001");
    returned.bookTitle = QStringLiteral("算法导论");
    returned.readerId = 2;
    returned.readerName = QStringLiteral("张同学");
    returned.borrowedAt = QStringLiteral("2026-03-01T09:30:00");
    returned.returnedAt = QStringLiteral("2026-03-05T10:00:00");

    LoanRecord open = returned;
    open.id = 2;
    open.bookCode = QStringLiteral("B-1002");
    open.bookTitle = QStringLiteral("深入理解计算机系统");
    open.borrowedAt = QStringLiteral("2026-03-06T14:10:00");
    open.returnedAt.clear();

    fake.result.loans = {returned, open};

    UserSession admin;
    admin.userId = 1;
    admin.role = UserRole::Admin;

    AdminLoanPage page(&fake, admin);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("loanTable"));
    auto *summary = page.findChild<QLabel *>(QStringLiteral("summaryLabel"));
    QVERIFY(table && summary);

    QCOMPARE(table->rowCount(), 2);
    QCOMPARE(table->item(0, 6)->text(), QStringLiteral("已归还"));
    QCOMPARE(table->item(1, 5)->text(), QStringLiteral("—"));
    QCOMPARE(table->item(1, 6)->text(), QStringLiteral("未归还"));
    QVERIFY(summary->text().contains(QStringLiteral("2")));
    QVERIFY(summary->text().contains(QStringLiteral("1")));
}

void TestCatalogUi::loanPageShowsFailureMessage()
{
    FakeLoanQuery fake;
    fake.result.error = BusinessError::PermissionDenied;
    fake.result.message = QStringLiteral("只有管理员可以查看全馆借阅记录");

    UserSession reader;
    reader.userId = 2;
    reader.role = UserRole::Reader;

    AdminLoanPage page(&fake, reader);
    auto *table = page.findChild<QTableWidget *>(QStringLiteral("loanTable"));
    auto *summary = page.findChild<QLabel *>(QStringLiteral("summaryLabel"));
    QVERIFY(table && summary);

    QCOMPARE(table->rowCount(), 0);
    QCOMPARE(summary->text(), fake.result.message);
}

QTEST_MAIN(TestCatalogUi)
#include "tst_catalog_ui.moc"

