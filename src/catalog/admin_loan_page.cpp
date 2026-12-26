#include "catalog/admin_loan_page.h"

#include <QColor>
#include <QComboBox>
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
    // 列表显示月-日，完整时间放在 tooltip 里；避免窄列被截断。
    if (iso.size() >= 10)
        return iso.mid(5, 5);
    return iso;
}

enum LoanFilter { All = 0, Unreturned = 1, Overdue = 2, Returned = 3 };

bool matchesFilter(const LoanRecord &loan, int filter)
{
    switch (filter) {
    case Unreturned: return !loan.isReturned();
    case Overdue: return !loan.isReturned() && loan.isOverdue;
    case Returned: return loan.isReturned();
    default: return true;
    }
}

} // namespace

AdminLoanPage::AdminLoanPage(ILoanQuery *query, const UserSession &session, QWidget *parent)
    : QWidget(parent)
    , m_query(query)
    , m_session(session)
{
    setObjectName(QStringLiteral("adminLoanPage"));

    m_table = new QTableWidget(0, 8, this);
    m_table->setObjectName(QStringLiteral("loanTable"));
    m_table->setHorizontalHeaderLabels({QStringLiteral("记录号"),
                                        QStringLiteral("图书编号"),
                                        QStringLiteral("书名"),
                                        QStringLiteral("读者"),
                                        QStringLiteral("借出时间"),
                                        QStringLiteral("应还时间"),
                                        QStringLiteral("归还时间"),
                                        QStringLiteral("状态")});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    const QVector<QPair<int, int>> widths = {{0, 60}, {1, 110}, {3, 80}, {4, 85}, {5, 85},
                                             {6, 85}, {7, 90}};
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

    m_filterCombo = new QComboBox(this);
    m_filterCombo->setObjectName(QStringLiteral("loanFilterCombo"));
    m_filterCombo->addItem(QStringLiteral("全部记录"));
    m_filterCombo->addItem(QStringLiteral("仅未归还"));
    m_filterCombo->addItem(QStringLiteral("仅超期"));
    m_filterCombo->addItem(QStringLiteral("仅已归还"));
    connect(m_filterCombo, &QComboBox::currentIndexChanged, this, &AdminLoanPage::refresh);

    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("summaryLabel"));
    m_summary->setStyleSheet(QStringLiteral("color: #555;"));

    auto *toolbar = new QHBoxLayout;
    toolbar->addWidget(refreshButton);
    toolbar->addWidget(new QLabel(QStringLiteral("筛选"), this));
    toolbar->addWidget(m_filterCombo);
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

    const int filter = m_filterCombo->currentIndex();
    int openCount = 0;
    int overdueCount = 0;
    QVector<int> rows;
    for (int index = 0; index < result.loans.size(); ++index) {
        const LoanRecord &loan = result.loans.at(index);
        if (!loan.isReturned()) {
            ++openCount;
            if (loan.isOverdue)
                ++overdueCount;
        }
        if (matchesFilter(loan, filter))
            rows.append(index);
    }

    m_table->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        const LoanRecord &loan = result.loans.at(rows.at(row));

        auto addCell = [&](int column, const QString &text, int alignment, const QString &tooltip) {
            auto *item = readOnlyItem(text, alignment);
            item->setToolTip(tooltip.isEmpty() ? text : tooltip);
            m_table->setItem(row, column, item);
            return item;
        };

        addCell(0, QString::number(loan.id), Qt::AlignCenter, QStringLiteral("借阅记录号：%1").arg(loan.id));
        addCell(1, loan.bookCode, Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("图书编号：%1").arg(loan.bookCode));
        addCell(2, loan.bookTitle, Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("书名：%1").arg(loan.bookTitle));
        addCell(3, loan.readerName, Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("读者：%1").arg(loan.readerName));
        addCell(4, displayTime(loan.borrowedAt), Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("借出时间（本地时间）：%1").arg(loan.borrowedAt));
        addCell(5, displayTime(loan.dueAt), Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("应还时间（本地时间）：%1").arg(loan.dueAt));
        addCell(6, loan.isReturned() ? displayTime(loan.returnedAt) : QStringLiteral("—"),
                Qt::AlignLeft | Qt::AlignVCenter,
                loan.isReturned() ? QStringLiteral("归还时间（本地时间）：%1").arg(loan.returnedAt)
                                  : QStringLiteral("尚未归还"));

        if (loan.isReturned()) {
            auto *statusItem = readOnlyItem(QStringLiteral("已归还"), Qt::AlignCenter);
            statusItem->setForeground(QColor(QStringLiteral("#2e7d32")));
            statusItem->setToolTip(QStringLiteral("已归还"));
            m_table->setItem(row, 7, statusItem);
        } else if (loan.isOverdue) {
            auto *statusItem = readOnlyItem(
                QStringLiteral("超期 %1 天").arg(qMax(1, loan.overdueDays)), Qt::AlignCenter);
            statusItem->setForeground(QColor(QStringLiteral("#c62828")));
            statusItem->setToolTip(
                QStringLiteral("已超期 %1 天，请提醒读者归还").arg(qMax(1, loan.overdueDays)));
            m_table->setItem(row, 7, statusItem);
        } else {
            auto *statusItem = readOnlyItem(QStringLiteral("未归还"), Qt::AlignCenter);
            statusItem->setForeground(QColor(QStringLiteral("#ef6c00")));
            statusItem->setToolTip(QStringLiteral("尚未归还"));
            m_table->setItem(row, 7, statusItem);
        }
    }

    m_summary->setStyleSheet(QStringLiteral("color: #555;"));
    QString text = QStringLiteral("全馆共 %1 笔借阅，当前未还 %2 笔，超期 %3 笔")
                       .arg(result.loans.size())
                       .arg(openCount)
                       .arg(overdueCount);
    if (filter != All)
        text += QStringLiteral("（当前筛选显示 %1 笔）").arg(rows.size());
    m_summary->setText(text);
}
