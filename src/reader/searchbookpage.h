#ifndef SEARCHBOOKPAGE_H
#define SEARCHBOOKPAGE_H

// 查书页：按关键字查书 + 借阅选中图书
//
// 界面只做三件事：
//   1) 收集关键字，调 ReaderService::searchBooks；
//   2) 把结果交给 BookTableModel 显示；
//   3) 借书调 ReaderService::borrowBook，按返回的错误类型给提示。
// 库存数字一律以服务层返回值为准，界面不自己加减。

#include "common/librarytypes.h"
#include "booktablemodel.h"

#include <QWidget>

class ReaderService;

class QLabel;
class QLineEdit;
class QPushButton;
class QSortFilterProxyModel;
class QTableView;

class SearchBookPage : public QWidget
{
    Q_OBJECT

public:
    SearchBookPage(ReaderService *service, const lib::UserSession &session,
                   QWidget *parent = nullptr);

    /// 重新执行当前关键字的查询（保留输入框内容）。
    void reload();

public slots:
    /// 用指定关键字查询（供外部跳转"查这本书"或截图脚本使用）。
    void search(const QString &keyword);

signals:
    /// 库存或借阅状态可能已变化，通知外层刷新所有页面。
    void libraryDataChanged();

private slots:
    void onSearch();
    void onReset();
    void onBorrow();
    void updateActionState();

private:
    void buildUi();
    void showStatus(const QString &text);

    ReaderService *m_service = nullptr;
    lib::UserSession m_session;

    QLineEdit *m_keywordEdit = nullptr;
    QPushButton *m_searchButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_borrowButton = nullptr;
    QTableView *m_table = nullptr;
    QLabel *m_status = nullptr;

    BookTableModel m_model;
    QSortFilterProxyModel *m_proxy = nullptr;
};

#endif // SEARCHBOOKPAGE_H
