#include "main_window.h"

#include "accounts/reader_account_service.h"
#include "accounts/reader_management_page.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
QWidget *makePendingPage(const QString &title, QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(18);

    auto *titleLabel = new QLabel(title, page);
    titleLabel->setObjectName(QStringLiteral("PageTitle"));

    auto *rule = new QFrame(page);
    rule->setObjectName(QStringLiteral("PageRule"));
    rule->setFrameShape(QFrame::HLine);

    auto *emptyLabel = new QLabel(QStringLiteral("内容待接入"), page);
    emptyLabel->setObjectName(QStringLiteral("EmptyState"));
    emptyLabel->setAlignment(Qt::AlignCenter);

    layout->addWidget(titleLabel);
    layout->addWidget(rule);
    layout->addWidget(emptyLabel, 1);
    return page;
}
} // namespace

MainWindow::MainWindow(const UserSession &session,
                       ReaderAccountService &readerAccountService,
                       QWidget *parent)
    : QMainWindow(parent)
    , m_session(session)
{
    setWindowTitle(QStringLiteral("图书馆管理系统"));
    setMinimumSize(980, 680);
    resize(1180, 760);

    auto *central = new QWidget(this);
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sidebar = new QFrame(central);
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(224);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(20, 24, 20, 22);
    sidebarLayout->setSpacing(10);

    auto *brand = new QLabel(QStringLiteral("馆藏管理"), sidebar);
    brand->setObjectName(QStringLiteral("Brand"));
    auto *userName = new QLabel(session.displayName, sidebar);
    userName->setObjectName(QStringLiteral("CurrentUserName"));
    auto *roleName = new QLabel(roleDisplayName(session.role), sidebar);
    roleName->setObjectName(QStringLiteral("RoleBadge"));

    m_navigation = new QListWidget(sidebar);
    m_navigation->setObjectName(QStringLiteral("Navigation"));
    m_navigation->setFrameShape(QFrame::NoFrame);
    m_navigation->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *logoutButton = new QPushButton(QStringLiteral("退出登录"), sidebar);
    logoutButton->setObjectName(QStringLiteral("LogoutButton"));

    sidebarLayout->addWidget(brand);
    sidebarLayout->addSpacing(18);
    sidebarLayout->addWidget(userName);
    sidebarLayout->addWidget(roleName, 0, Qt::AlignLeft);
    sidebarLayout->addSpacing(16);
    sidebarLayout->addWidget(m_navigation, 1);
    sidebarLayout->addWidget(logoutButton);

    m_pages = new QStackedWidget(central);
    m_pages->setObjectName(QStringLiteral("PageStack"));

    if (session.isAdmin()) {
        m_navigation->addItem(QStringLiteral("读者管理"));
        m_pages->addWidget(new ReaderManagementPage(readerAccountService, session, m_pages));
        m_navigation->addItem(QStringLiteral("图书管理"));
        m_pages->addWidget(makePendingPage(QStringLiteral("图书管理"), m_pages));
        m_navigation->addItem(QStringLiteral("借阅记录"));
        m_pages->addWidget(makePendingPage(QStringLiteral("借阅记录"), m_pages));
    } else {
        m_navigation->addItem(QStringLiteral("图书查询"));
        m_pages->addWidget(makePendingPage(QStringLiteral("图书查询"), m_pages));
        m_navigation->addItem(QStringLiteral("我的借阅"));
        m_pages->addWidget(makePendingPage(QStringLiteral("我的借阅"), m_pages));
    }

    m_navigation->setCurrentRow(0);
    m_pages->setCurrentIndex(0);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(m_pages, 1);
    setCentralWidget(central);

    connect(m_navigation, &QListWidget::currentRowChanged, m_pages,
            &QStackedWidget::setCurrentIndex);
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logoutRequested);
}
