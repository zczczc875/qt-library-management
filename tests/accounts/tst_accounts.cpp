#include "accounts/account_repository.h"
#include "accounts/auth_service.h"
#include "accounts/in_memory_account_repository.h"
#include "accounts/password_hasher.h"
#include "accounts/reader_account_service.h"

#include <QtTest>

namespace {
AccountRecord makeAccount(int id,
                          const QString &username,
                          const QString &displayName,
                          UserRole role,
                          bool isActive,
                          const PasswordHasher &passwordHasher,
                          const QString &password)
{
    return {id,
            username,
            displayName,
            passwordHasher.hashPassword(password),
            role,
            isActive};
}
} // namespace

class AccountsTest : public QObject
{
    Q_OBJECT

private slots:
    void passwordHashRoundTrip();
    void loginFlow();
    void readerManagementPermissionsAndRules();
};

void AccountsTest::passwordHashRoundTrip()
{
    const PasswordHasher hasher(2000);
    const QString encoded = hasher.hashPassword(QStringLiteral("Reader123"));

    QVERIFY(encoded.startsWith(QStringLiteral("pbkdf2_sha256$2000$")));
    QVERIFY(hasher.verifyPassword(QStringLiteral("Reader123"), encoded));
    QVERIFY(!hasher.verifyPassword(QStringLiteral("reader123"), encoded));
    QVERIFY(!hasher.verifyPassword(QStringLiteral("Reader123"),
                                   QStringLiteral("not-a-password-hash")));
}

void AccountsTest::loginFlow()
{
    const PasswordHasher hasher(2000);
    InMemoryAccountRepository repository({
        makeAccount(1, QStringLiteral("admin"), QStringLiteral("管理员"),
                    UserRole::Admin, true, hasher, QStringLiteral("Admin123")),
        makeAccount(2, QStringLiteral("disabled"), QStringLiteral("停用账号"),
                    UserRole::Reader, false, hasher, QStringLiteral("Reader123")),
    });
    const AuthService authService(repository, hasher);

    const LoginResult success =
        authService.login(QStringLiteral("admin"), QStringLiteral("Admin123"));
    QVERIFY(success.ok);
    QCOMPARE(success.session.userId, 1);
    QVERIFY(success.session.role == UserRole::Admin);
    QVERIFY(success.session.isValid());

    const LoginResult wrongPassword =
        authService.login(QStringLiteral("admin"), QStringLiteral("wrong"));
    QVERIFY(!wrongPassword.ok);
    QVERIFY(wrongPassword.error == AccountError::InvalidCredentials);

    const LoginResult missingFields = authService.login({}, {});
    QVERIFY(!missingFields.ok);
    QVERIFY(missingFields.error == AccountError::InvalidInput);

    const LoginResult disabled =
        authService.login(QStringLiteral("disabled"), QStringLiteral("Reader123"));
    QVERIFY(!disabled.ok);
    QVERIFY(disabled.error == AccountError::AccountDisabled);
}

void AccountsTest::readerManagementPermissionsAndRules()
{
    const PasswordHasher hasher(2000);
    InMemoryAccountRepository repository({
        makeAccount(1, QStringLiteral("admin"), QStringLiteral("管理员"),
                    UserRole::Admin, true, hasher, QStringLiteral("Admin123")),
        makeAccount(2, QStringLiteral("reader"), QStringLiteral("读者一"),
                    UserRole::Reader, true, hasher, QStringLiteral("Reader123")),
    });

    bool hasActiveLoan = false;
    ReaderAccountService service(repository, hasher, [&hasActiveLoan](int readerId) {
        return hasActiveLoan && readerId == 2;
    });

    UserSession adminSession;
    adminSession.userId = 1;
    adminSession.username = QStringLiteral("admin");
    adminSession.displayName = QStringLiteral("管理员");
    adminSession.role = UserRole::Admin;

    const ReaderListResult initial = service.listReaders(adminSession);
    QVERIFY(initial.ok);
    QCOMPARE(initial.readers.size(), 1);

    const AccountOperationResult created =
        service.createReader(adminSession, QStringLiteral("reader_two"),
                             QStringLiteral("读者二"), QStringLiteral("Reader456"));
    QVERIFY(created.ok);

    const auto createdRecord =
        repository.findByUsername(QStringLiteral("reader_two"));
    QVERIFY(createdRecord.has_value());
    QCOMPARE(createdRecord->role, UserRole::Reader);
    QVERIFY(createdRecord->isActive);

    const AccountOperationResult duplicate =
        service.createReader(adminSession, QStringLiteral("reader_two"),
                             QStringLiteral("重复读者"), QStringLiteral("Reader456"));
    QVERIFY(!duplicate.ok);
    QVERIFY(duplicate.error == AccountError::UsernameTaken);

    ReaderUpdateInput update;
    update.id = createdRecord->id;
    update.username = QStringLiteral("reader_two");
    update.displayName = QStringLiteral("读者二号");
    QVERIFY(service.updateReader(adminSession, update).ok);
    QCOMPARE(repository.findById(createdRecord->id)->displayName,
             QStringLiteral("读者二号"));

    hasActiveLoan = true;
    const AccountOperationResult blocked =
        service.setReaderActive(adminSession, 2, false);
    QVERIFY(!blocked.ok);
    QVERIFY(blocked.error == AccountError::ActiveLoans);

    hasActiveLoan = false;
    QVERIFY(service.setReaderActive(adminSession, 2, false).ok);
    QVERIFY(!repository.findById(2)->isActive);
    QVERIFY(service.setReaderActive(adminSession, 2, true).ok);
    QVERIFY(repository.findById(2)->isActive);

    UserSession readerSession = adminSession;
    readerSession.userId = 2;
    readerSession.role = UserRole::Reader;
    const ReaderListResult unauthorized = service.listReaders(readerSession);
    QVERIFY(!unauthorized.ok);
    QVERIFY(unauthorized.error == AccountError::Unauthorized);
}

QTEST_GUILESS_MAIN(AccountsTest)

#include "tst_accounts.moc"
