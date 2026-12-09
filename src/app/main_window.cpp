#include "main_window.h"

#include "accounts/reader_account_service.h"
#include "accounts/reader_management_page.h"
#include "library_brand_widget.h"
#include "image_backdrop_widget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

namespace {
QWidget *makePendingPage(const QString &title, QWidget *parent)
{
    auto *page = new QWidget(parent);
    page->setObjectName(QStringLiteral("ContentPage"));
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

QWidget *makeHeaderUserArea(const UserSession &session, QWidget *parent)
{
    auto *area = new QWidget(parent);
    auto *layout = new QHBoxLayout(area);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *identityLayout = new QVBoxLayout;
    identityLayout->setContentsMargins(0, 0, 0, 0);
    identityLayout->setSpacing(2);
    auto *name = new QLabel(session.displayName, area);
    name->setObjectName(QStringLiteral("CurrentUserName"));
    name->setAlignment(Qt::AlignRight);
    auto *role = new QLabel(roleDisplayName(session.role), area);
    role->setObjectName(QStringLiteral("RoleBadge"));
    role->setAlignment(Qt::AlignCenter);

    identityLayout->addWidget(name);
    identityLayout->addWidget(role, 0, Qt::AlignRight);
    layout->addLayout(identityLayout);

    auto *logoutButton = new QPushButton(QStringLiteral("退出"), area);
    logoutButton->setObjectName(QStringLiteral("HeaderLogoutButton"));
    layout->addWidget(logoutButton);
    return area;
}
} // namespace

MainWindow::MainWindow(const UserSession &session,
                       ReaderAccountService &readerAccountService,
                       QWidget *parent)
    : QMainWindow(parent)
    , m_session(session)
{
    setWindowTitle(QStringLiteral("图书管理系统 - %1")
                       .arg(session.isAdmin() ? QStringLiteral("馆员工作台")
                                              : QStringLiteral("读者服务")));
    setMinimumSize(1120, 720);
    resize(1380, 840);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *header = new QFrame(central);
    header->setObjectName(QStringLiteral("TopBanner"));
    header->setFixedHeight(92);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(34, 14, 34, 14);
    headerLayout->setSpacing(24);

    auto *brand = new LibraryBrandWidget(header);
    brand->setMinimumWidth(420);
    headerLayout->addWidget(brand);
    headerLayout->addStretch();

    auto *openingHours =
        new QLabel(QStringLiteral("开放时间  周一至周日  7:30 - 22:30"), header);
    openingHours->setObjectName(QStringLiteral("OpeningHours"));
    headerLayout->addWidget(openingHours);
    headerLayout->addWidget(makeHeaderUserArea(session, header));

    auto *backdrop =
        new ImageBackdropWidget(QStringLiteral(":/images/login-background.png"), central);
    auto *backdropLayout = new QVBoxLayout(backdrop);
    backdropLayout->setContentsMargins(34, 22, 34, 28);
    backdropLayout->setSpacing(0);

    auto *centerRow = new QHBoxLayout;
    centerRow->setContentsMargins(0, 0, 0, 0);
    centerRow->setSpacing(0);
    centerRow->addStretch(1);

    auto *workspace = new QWidget(backdrop);
    workspace->setObjectName(QStringLiteral("Workspace"));
    workspace->setMaximumWidth(1120);
    workspace->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(0);

    auto *navigationPanel = new QFrame(workspace);
    navigationPanel->setObjectName(QStringLiteral("NavigationPanel"));
    navigationPanel->setFixedHeight(58);
    auto *navigationLayout = new QHBoxLayout(navigationPanel);
    navigationLayout->setContentsMargins(0, 0, 18, 0);
    navigationLayout->setSpacing(0);

    auto *navigationTitle = new QLabel(QStringLiteral("馆藏服务"), navigationPanel);
    navigationTitle->setObjectName(QStringLiteral("NavigationTitle"));
    navigationTitle->setAlignment(Qt::AlignCenter);
    navigationTitle->setFixedWidth(142);

    m_navigation = new QTabBar(navigationPanel);
    m_navigation->setObjectName(QStringLiteral("ServiceTabs"));
    m_navigation->setDrawBase(false);
    m_navigation->setExpanding(false);
    m_navigation->setElideMode(Qt::ElideNone);

    navigationLayout->addWidget(navigationTitle);
    navigationLayout->addWidget(m_navigation, 1);

    auto *contentShell = new QFrame(workspace);
    contentShell->setObjectName(QStringLiteral("ContentShell"));
    auto *contentLayout = new QVBoxLayout(contentShell);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    m_pages = new QStackedWidget(contentShell);
    m_pages->setObjectName(QStringLiteral("PageStack"));
    contentLayout->addWidget(m_pages);

    workspaceLayout->addWidget(navigationPanel);
    workspaceLayout->addWidget(contentShell, 1);

    centerRow->addWidget(workspace, 20);
    centerRow->addStretch(1);
    backdropLayout->addLayout(centerRow, 1);

    rootLayout->addWidget(header);
    rootLayout->addWidget(backdrop, 1);
    setCentralWidget(central);

    if (session.isAdmin()) {
        m_navigation->addTab(QStringLiteral("读者管理"));
        m_pages->addWidget(new ReaderManagementPage(readerAccountService, session, m_pages));
        m_navigation->addTab(QStringLiteral("图书管理"));
        m_pages->addWidget(makePendingPage(QStringLiteral("图书管理"), m_pages));
        m_navigation->addTab(QStringLiteral("借阅记录"));
        m_pages->addWidget(makePendingPage(QStringLiteral("借阅记录"), m_pages));
    } else {
        m_navigation->addTab(QStringLiteral("图书查询"));
        m_pages->addWidget(makePendingPage(QStringLiteral("图书查询"), m_pages));
        m_navigation->addTab(QStringLiteral("我的借阅"));
        m_pages->addWidget(makePendingPage(QStringLiteral("我的借阅"), m_pages));
    }

    m_navigation->setCurrentIndex(0);
    m_pages->setCurrentIndex(0);

    auto *logoutButton =
        header->findChild<QPushButton *>(QStringLiteral("HeaderLogoutButton"));
    connect(m_navigation, &QTabBar::currentChanged, m_pages,
            &QStackedWidget::setCurrentIndex);
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logoutRequested);
}
