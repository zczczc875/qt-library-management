#pragma once

#include "catalog/loan_query.h"
#include "common/session.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QTableWidget;

// 全馆借阅记录页：只读，数据来自 3 号提供的 ILoanQuery::listLoans。
class AdminLoanPage : public QWidget {
    Q_OBJECT

public:
    AdminLoanPage(ILoanQuery *query, const UserSession &session, QWidget *parent = nullptr);

    void refresh();

private:
    ILoanQuery *m_query = nullptr;
    UserSession m_session;
    QComboBox *m_filterCombo = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_summary = nullptr;
};
