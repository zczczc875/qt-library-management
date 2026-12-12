#include "loantablemodel.h"

#include <QBrush>
#include <QColor>
#include <QLocale>

namespace {

constexpr const char *kDateTimeFormat = "yyyy-MM-dd HH:mm";

} // namespace

LoanTableModel::LoanTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void LoanTableModel::setLoans(const QList<lib::LoanInfo> &loans)
{
    beginResetModel();
    m_loans = loans;
    endResetModel();
}

int LoanTableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return int(m_loans.size());
}

int LoanTableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return ColumnCount;
}

QVariant LoanTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_loans.size())
        return QVariant();

    const lib::LoanInfo &loan = m_loans.at(index.row());
    const int column = index.column();

    switch (role) {
    case Qt::DisplayRole:
        switch (column) {
        case ColCode: return loan.bookCode;
        case ColTitle: return loan.bookTitle;
        case ColBorrowedAt:
            return loan.borrowedAt.isValid()
                ? loan.borrowedAt.toString(QString::fromLatin1(kDateTimeFormat))
                : QStringLiteral("-");
        case ColStatus:
            return loan.isReturned()
                ? QStringLiteral("已归还 %1").arg(
                      loan.returnedAt.toString(QString::fromLatin1(kDateTimeFormat)))
                : QStringLiteral("未归还");
        default: break;
        }
        break;

    case Qt::EditRole:
        // 供排序使用：时间列给 QDateTime，状态列按"未归还优先"给数字
        if (column == ColBorrowedAt)
            return loan.borrowedAt;
        if (column == ColStatus)
            return loan.isReturned() ? 1 : 0;
        return data(index, Qt::DisplayRole);

    case Qt::TextAlignmentRole:
        if (column == ColBorrowedAt || column == ColStatus)
            return int(Qt::AlignLeft | Qt::AlignVCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);

    case Qt::ForegroundRole:
        if (loan.isReturned())
            return QBrush(QColor(0x9A, 0x9A, 0x9A)); // 已归还的历史记录变灰
        return QVariant();

    case Qt::ToolTipRole:
        return loan.isReturned()
            ? QStringLiteral("已归还，无需再次归还")
            : QStringLiteral("尚未归还，可点击下方按钮归还");

    case Qt::UserRole:
        return loan.id; // 隐藏的借阅记录 ID，还书时用

    default:
        break;
    }

    return QVariant();
}

QVariant LoanTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation == Qt::Horizontal) {
        switch (section) {
        case ColCode: return QStringLiteral("图书编号");
        case ColTitle: return QStringLiteral("书名");
        case ColBorrowedAt: return QStringLiteral("借出时间");
        case ColStatus: return QStringLiteral("归还状态");
        default: break;
        }
        return QVariant();
    }

    return section + 1;
}

int LoanTableModel::loanIdAt(int row) const
{
    if (row < 0 || row >= m_loans.size())
        return 0;
    return m_loans.at(row).id;
}

const lib::LoanInfo *LoanTableModel::loanAt(int row) const
{
    if (row < 0 || row >= m_loans.size())
        return nullptr;
    return &m_loans.at(row);
}
