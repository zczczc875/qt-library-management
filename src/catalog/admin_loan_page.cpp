#include "catalog/admin_loan_page.h"

#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

QTableWidgetItem *readOnlyItem(const QString &text, int alignment = Qt::AlignLeft | Qt::AlignVCenter)
{
    auto *item = new QTableWidgetItem(text);
    item->setTextAlignment(alignment);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    return item;
}

// 库内按 ISO 8601 存储，列表里显示到分钟即可。
QString displayTime(const QString &iso)
{
    if (iso.size() >= 16)
        return iso.left(10) + QLatin1Char(' ') + iso.mid(11, 5);
    return iso;
}

} // namespace

AdminLoanPage::AdminLoanPage(ILoanQuery *query, const UserSession &session, QWidget *parent)
    : QWidget(parent)
    , m_query(query)
    , m_session(session)
{
    setObjectName(QStringLiteral("adminLoanPage"));

    m_table = new QTableWidget(0, 7, this);
    m_table->setObjectName(QStringLiteral("loanTable"));
    m_table->setHorizontalHeaderLabels({QStringLiteral("记录号"),
                                        QStringLiteral("图书编号"),
                                        QStringLiteral("书名"),
                                        QStringLiteral("读者"),
                                        QStringLiteral("借出时间"),
                                        QStringLiteral("归还时间"),
                                        QStringLiteral("状态")});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    const QVector<QPair<int, int>> widths = {{0, 80}, {1, 100}, {3, 80}, {4, 150}, {5, 150}, {6, 80}};
    for (const auto &entry : widths) {
        m_table->horizontalHeader()->setSectionResizeMode(entry.first, QHeaderView::Interactive);
        m_table->setColumnWidth(entry.first, entry.second);
    }
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);

    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    refreshButton->setObjectName(QStringLiteral("refreshButton"));
    connect(refreshButton, &QPushButton::clicked, this, &AdminLoanPage::refresh);

    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("summaryLabel"));
    m_summary->setStyleSheet(QStringLiteral("color: #555;"));

    auto *toolbar = new QHBoxLayout;
    toolbar->addWidget(refreshButton);
    toolbar->addStretch();
    toolbar->addWidget(m_summary);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(toolbar);
    layout->addWidget(m_table, 1);

    refresh();
}

void AdminLoanPage::refresh()
{
    if (!m_query)
        return;

    const LoanListResult result = m_query->listLoans(m_session);
    if (!result.ok()) {
        m_table->setRowCount(0);
        m_summary->setStyleSheet(QStringLiteral("color: #c62828;"));
        m_summary->setText(result.message);
        return;
    }

    m_table->setRowCount(result.loans.size());
    int openCount = 0;

    for (int row = 0; row < result.loans.size(); ++row) {
        const LoanRecord &loan = result.loans.at(row);

        m_table->setItem(row, 0, readOnlyItem(QString::number(loan.id), Qt::AlignCenter));
        m_table->setItem(row, 1, readOnlyItem(loan.bookCode));
        m_table->setItem(row, 2, readOnlyItem(loan.bookTitle));
        m_table->setItem(row, 3, readOnlyItem(loan.readerName));
        m_table->setItem(row, 4, readOnlyItem(displayTime(loan.borrowedAt)));
        m_table->setItem(row, 5, readOnlyItem(loan.isReturned() ? displayTime(loan.returnedAt)
                                                               : QStringLiteral("—")));

        auto *statusItem = readOnlyItem(loan.isReturned() ? QStringLiteral("已归还")
                                                          : QStringLiteral("未归还"),
                                        Qt::AlignCenter);
        statusItem->setForeground(loan.isReturned() ? QColor(QStringLiteral("#2e7d32"))
                                                    : QColor(QStringLiteral("#ef6c00")));
        m_table->setItem(row, 6, statusItem);

        if (!loan.isReturned())
            ++openCount;
    }

    m_summary->setStyleSheet(QStringLiteral("color: #555;"));
    m_summary->setText(QStringLiteral("全馆共 %1 笔借阅，其中未归还 %2 笔。")
                           .arg(result.loans.size())
                           .arg(openCount));
}
