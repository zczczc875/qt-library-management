#include "login_dialog.h"

#include "auth_service.h"

#include <QApplication>
#include <QFrame>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QShowEvent>
#include <QVBoxLayout>

LoginDialog::LoginDialog(AuthService &authService, QWidget *parent)
    : QDialog(parent)
    , m_authService(authService)
{
    setWindowTitle(QStringLiteral("登录 - 图书馆管理系统"));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setMinimumSize(520, 590);
    resize(520, 590);

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(48, 44, 48, 44);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("LoginCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(34, 30, 34, 30);
    cardLayout->setSpacing(12);

    auto *accent = new QFrame(card);
    accent->setObjectName(QStringLiteral("AccentBar"));
    accent->setFixedSize(42, 4);

    auto *title = new QLabel(QStringLiteral("图书馆管理系统"), card);
    title->setObjectName(QStringLiteral("AppTitle"));
    auto *subtitle = new QLabel(QStringLiteral("使用账号进入系统"), card);
    subtitle->setObjectName(QStringLiteral("Subtitle"));

    auto *usernameLabel = new QLabel(QStringLiteral("用户名"), card);
    m_usernameEdit = new QLineEdit(card);
    m_usernameEdit->setObjectName(QStringLiteral("UsernameEdit"));
    m_usernameEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_usernameEdit->setClearButtonEnabled(true);

    auto *passwordLabel = new QLabel(QStringLiteral("密码"), card);
    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setObjectName(QStringLiteral("PasswordEdit"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    m_errorLabel = new QLabel(card);
    m_errorLabel->setObjectName(QStringLiteral("ErrorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();

    m_loginButton = new QPushButton(QStringLiteral("登录"), card);
    m_loginButton->setProperty("role", QStringLiteral("primary"));
    m_loginButton->setDefault(true);

    auto *exitButton = new QPushButton(QStringLiteral("退出"), card);

    cardLayout->addWidget(accent);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(title);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(20);
    cardLayout->addWidget(usernameLabel);
    cardLayout->addWidget(m_usernameEdit);
    cardLayout->addSpacing(4);
    cardLayout->addWidget(passwordLabel);
    cardLayout->addWidget(m_passwordEdit);
    cardLayout->addWidget(m_errorLabel);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(m_loginButton);
    cardLayout->addWidget(exitButton);
    outerLayout->addWidget(card);

    connect(m_loginButton, &QPushButton::clicked, this, [this] { submit(); });
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, [this] { submit(); });
    connect(exitButton, &QPushButton::clicked, this, &QDialog::reject);
}

UserSession LoginDialog::session() const
{
    return m_session;
}

void LoginDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);

    if (auto *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - rect().center());
    }
    m_usernameEdit->setFocus();
}

void LoginDialog::submit()
{
    m_errorLabel->hide();
    m_loginButton->setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);

    const LoginResult result =
        m_authService.login(m_usernameEdit->text(), m_passwordEdit->text());

    QApplication::restoreOverrideCursor();
    m_loginButton->setEnabled(true);

    if (!result.ok) {
        showError(result.message);
        m_passwordEdit->selectAll();
        m_passwordEdit->setFocus();
        return;
    }

    m_session = result.session;
    accept();
}

void LoginDialog::showError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
}
