#include "app/main_window.h"
#include "accounts/auth_service.h"
#include "accounts/in_memory_account_repository.h"
#include "accounts/login_dialog.h"
#include "accounts/password_hasher.h"
#include "accounts/reader_account_service.h"

#include <QApplication>
#include <QCoreApplication>
#include <QPointer>

namespace {
QList<AccountRecord> createDemoAccounts(const PasswordHasher &passwordHasher)
{
    return {
        {1,
         QStringLiteral("admin"),
         QStringLiteral("系统管理员"),
         passwordHasher.hashPassword(QStringLiteral("Admin123")),
         UserRole::Admin,
         true},
        {2,
         QStringLiteral("reader"),
         QStringLiteral("示例读者"),
         passwordHasher.hashPassword(QStringLiteral("Reader123")),
         UserRole::Reader,
         true},
        {3,
         QStringLiteral("disabled_reader"),
         QStringLiteral("已停用读者"),
         passwordHasher.hashPassword(QStringLiteral("Reader123")),
         UserRole::Reader,
         false},
        {4,
         QStringLiteral("loan_reader"),
         QStringLiteral("借阅中读者"),
         passwordHasher.hashPassword(QStringLiteral("Reader123")),
         UserRole::Reader,
         true},
    };
}

QString applicationStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            color: #22313a;
            font-family: "Microsoft YaHei UI";
            font-size: 14px;
        }
        QMainWindow, QDialog {
            background: #f3f6f6;
        }
        QFrame#LoginCard {
            background: #ffffff;
            border: 1px solid #d9e2e0;
            border-radius: 8px;
        }
        QFrame#AccentBar {
            background: #0f766e;
            border: none;
            border-radius: 2px;
        }
        QLabel#AppTitle {
            color: #173b3a;
            font-size: 25px;
            font-weight: 600;
        }
        QLabel#Subtitle {
            color: #68777d;
            font-size: 14px;
        }
        QLabel#PageTitle {
            color: #173b3a;
            font-size: 24px;
            font-weight: 600;
        }
        QLabel#DialogTitle {
            color: #173b3a;
            font-size: 20px;
            font-weight: 600;
        }
        QLabel#ErrorLabel {
            color: #b42318;
            background: #fff1f0;
            border: 1px solid #ffd1cc;
            border-radius: 5px;
            padding: 7px 9px;
        }
        QLabel#EmptyState {
            color: #7b898f;
            font-size: 15px;
        }
        QLineEdit {
            min-height: 38px;
            padding: 0 10px;
            background: #ffffff;
            border: 1px solid #cbd6d4;
            border-radius: 6px;
            selection-background-color: #a7d7d0;
        }
        QLineEdit:focus {
            border: 1px solid #0f766e;
        }
        QPushButton {
            min-height: 36px;
            padding: 0 16px;
            background: #ffffff;
            border: 1px solid #c8d3d1;
            border-radius: 6px;
        }
        QPushButton:hover {
            background: #f0f5f4;
            border-color: #aebdb9;
        }
        QPushButton:pressed {
            background: #e5eeec;
        }
        QPushButton:disabled {
            color: #9ba7aa;
            background: #edf1f1;
            border-color: #dde4e3;
        }
        QPushButton[role="primary"] {
            color: #ffffff;
            background: #0f766e;
            border: 1px solid #0f766e;
            font-weight: 600;
        }
        QPushButton[role="primary"]:hover {
            background: #0b625c;
            border-color: #0b625c;
        }
        QFrame#Sidebar {
            background: #eaf0ee;
            border-right: 1px solid #d7e0dd;
        }
        QLabel#Brand {
            color: #143d3b;
            font-size: 21px;
            font-weight: 600;
        }
        QLabel#CurrentUserName {
            color: #263f40;
            font-size: 15px;
            font-weight: 600;
        }
        QLabel#RoleBadge {
            color: #0d625b;
            background: #d5e9e5;
            border-radius: 5px;
            padding: 3px 8px;
        }
        QListWidget#Navigation {
            background: transparent;
            border: none;
            outline: none;
        }
        QListWidget#Navigation::item {
            min-height: 42px;
            padding-left: 12px;
            border-radius: 6px;
        }
        QListWidget#Navigation::item:hover {
            background: #dee8e5;
        }
        QListWidget#Navigation::item:selected {
            color: #0c5a54;
            background: #d1e7e2;
            font-weight: 600;
        }
        QPushButton#LogoutButton {
            text-align: left;
            background: transparent;
            border: 1px solid #bfd0cb;
        }
        QStackedWidget#PageStack {
            background: #f7f9f9;
        }
        QFrame#PageRule {
            color: #dfe6e4;
        }
        QTableView {
            background: #ffffff;
            alternate-background-color: #f7f9f9;
            border: 1px solid #d7dfdd;
            border-radius: 6px;
            gridline-color: #e5ebe9;
            selection-background-color: #d7ebe7;
            selection-color: #173b3a;
        }
        QHeaderView::section {
            min-height: 38px;
            padding: 0 10px;
            color: #53636a;
            background: #eef3f2;
            border: none;
            border-bottom: 1px solid #d7dfdd;
            font-weight: 600;
        }
        QMessageBox {
            background: #f7f9f9;
        }
    )");
}

class ApplicationController
{
public:
    ApplicationController(AuthService &authService, ReaderAccountService &readerService)
        : m_authService(authService)
        , m_readerService(readerService)
    {
    }

    void start()
    {
        showLogin();
    }

private:
    void showLogin()
    {
        auto *dialog = new LoginDialog(m_authService);
        m_loginDialog = dialog;
        dialog->setAttribute(Qt::WA_DeleteOnClose);

        QObject::connect(dialog, &QDialog::accepted, dialog, [this, dialog] {
            const UserSession session = dialog->session();
            showMainWindow(session);
        });
        QObject::connect(dialog, &QDialog::rejected, dialog, [] {
            QCoreApplication::quit();
        });
        dialog->show();
    }

    void showMainWindow(const UserSession &session)
    {
        auto *window = new MainWindow(session, m_readerService);
        m_mainWindow = window;
        window->setAttribute(Qt::WA_DeleteOnClose);

        QObject::connect(window, &MainWindow::logoutRequested, window, [this, window] {
            window->hide();
            m_mainWindow = nullptr;
            showLogin();
            window->deleteLater();
        });
        window->show();
    }

    AuthService &m_authService;
    ReaderAccountService &m_readerService;
    QPointer<QWidget> m_loginDialog;
    QPointer<QWidget> m_mainWindow;
};
} // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("QtLibraryManagement"));
    QApplication::setOrganizationName(QStringLiteral("SoftwareEngineeringTraining"));
    QApplication::setStyle(QStringLiteral("Fusion"));
    application.setStyleSheet(applicationStyleSheet());

    PasswordHasher passwordHasher;
    InMemoryAccountRepository accountRepository(createDemoAccounts(passwordHasher));

    // The active-loan check is replaced by the circulation module during integration.
    ReaderAccountService readerService(accountRepository, passwordHasher, [](int readerId) {
        return readerId == 4;
    });
    AuthService authService(accountRepository, passwordHasher);

    ApplicationController controller(authService, readerService);
    controller.start();
    return application.exec();
}
