#ifndef READERWINDOW_H
#define READERWINDOW_H

// 读者端主窗口：顶栏（当前读者 + 退出登录）+ 两个页签
//
// 职责边界：
//   - 只管布局和页面之间的刷新联动；
//   - 不自己弹登录窗、不自己读会话来源，退出登录只发信号交给 4 号处理；
//   - 不直接调用任何业务接口，全部经由两个页面。

#include "common/librarytypes.h"

#include <QMainWindow>

class MyLoansPage;
class ReaderService;
class SearchBookPage;
class QTabWidget;

class ReaderWindow : public QMainWindow
{
    Q_OBJECT

public:
    ReaderWindow(ReaderService *service, const lib::UserSession &session,
                 QWidget *parent = nullptr);

signals:
    /// 请求退出登录，由 4 号决定回到登录窗还是关闭程序。
    void logoutRequested();

public slots:
    /// 刷新两个页面（查书页保留当前关键字）。
    void refreshAll();

    /// 跳到"我的借阅"页（供外部导航使用）。
    void showLoansPage();

public:
    /// 查书页对象，便于外部预设查询条件。
    SearchBookPage *searchPage() const { return m_searchPage; }

private:
    void buildUi();

    ReaderService *m_service = nullptr;
    lib::UserSession m_session;

    SearchBookPage *m_searchPage = nullptr;
    MyLoansPage *m_loansPage = nullptr;
    QTabWidget *m_tabs = nullptr;
};

#endif // READERWINDOW_H
