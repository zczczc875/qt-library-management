#include "readerwindow.h"

#include "myloanspage.h"
#include "readerservice.h"
#include "searchbookpage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

ReaderWindow::ReaderWindow(ReaderService *service, const lib::UserSession &session,
                           QWidget *parent)
    : QMainWindow(parent)
    , m_service(service)
    , m_session(session)
{
    buildUi();
}

void ReaderWindow::buildUi()
{
    setWindowTitle(QStringLiteral("图书馆读者端"));
    resize(960, 640);

    auto *header = new QWidget(this);

    auto *titleLabel = new QLabel(QStringLiteral("图书检索与借阅"), header);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() + 3.0);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    const QString roleText = (m_session.role == lib::Role::Admin)
        ? QStringLiteral("管理员")
        : QStringLiteral("读者");

    auto *userLabel = new QLabel(
        QStringLiteral("当前%1：%2（%3）")
            .arg(roleText,
                 m_session.displayName.isEmpty() ? m_session.username
                                                 : m_session.displayName,
                 m_session.username),
        header);

    auto *logoutButton = new QPushButton(QStringLiteral("退出登录"), header);

    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(userLabel);
    headerLayout->addWidget(logoutButton);

    m_searchPage = new SearchBookPage(m_service, m_session, this);
    m_loansPage = new MyLoansPage(m_service, m_session, this);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(m_searchPage, QStringLiteral("查询图书"));
    m_tabs->addTab(m_loansPage, QStringLiteral("我的借阅"));

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->addWidget(header);
    layout->addWidget(m_tabs, 1);
    setCentralWidget(central);

    connect(logoutButton, &QPushButton::clicked, this, &ReaderWindow::logoutRequested);
    connect(m_searchPage, &SearchBookPage::libraryDataChanged,
            this, &ReaderWindow::refreshAll);
    connect(m_loansPage, &MyLoansPage::libraryDataChanged,
            this, &ReaderWindow::refreshAll);
}

void ReaderWindow::refreshAll()
{
    if (m_searchPage)
        m_searchPage->reload();
    if (m_loansPage)
        m_loansPage->reload();
}

void ReaderWindow::showLoansPage()
{
    if (m_tabs && m_loansPage)
        m_tabs->setCurrentWidget(m_loansPage);
}
