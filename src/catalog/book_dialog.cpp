#include "catalog/book_dialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

BookDialog::BookDialog(Mode mode, const BookDraft &initial, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setWindowTitle(mode == Mode::Add ? QStringLiteral("新增图书") : QStringLiteral("编辑图书"));
    setModal(true);
    resize(460, 260);

    m_code = new QLineEdit(initial.code, this);
    m_code->setPlaceholderText(QStringLiteral("例如 B-1001，全馆唯一"));
    m_code->setMaxLength(32);

    m_title = new QLineEdit(initial.title, this);
    m_title->setPlaceholderText(QStringLiteral("书名"));
    m_title->setMaxLength(200);

    m_author = new QLineEdit(initial.author, this);
    m_author->setPlaceholderText(QStringLiteral("作者"));
    m_author->setMaxLength(100);

    m_total = new QSpinBox(this);
    m_total->setRange(mode == Mode::Add ? 1 : 0, 100000);
    m_total->setValue(initial.totalCount > 0 ? initial.totalCount : 1);
    m_total->setSuffix(QStringLiteral(" 册"));

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("图书编号"), m_code);
    form->addRow(QStringLiteral("书名"), m_title);
    form->addRow(QStringLiteral("作者"), m_author);
    form->addRow(QStringLiteral("馆藏总量"), m_total);

    auto *hint = new QLabel(QStringLiteral("库存说明：调整馆藏总量时已借出的册数保持不变，"
                                           "新总量不能低于当前已借出数量。"),
                            this);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color: #666;"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &BookDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addStretch();
    layout->addWidget(buttons);
}

BookDraft BookDialog::draft() const
{
    BookDraft draft;
    draft.code = m_code->text().trimmed();
    draft.title = m_title->text().trimmed();
    draft.author = m_author->text().trimmed();
    draft.totalCount = m_total->value();
    return draft;
}

void BookDialog::onAccept()
{
    if (m_code->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("无法保存"), QStringLiteral("请填写图书编号。"));
        m_code->setFocus();
        return;
    }
    if (m_title->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("无法保存"), QStringLiteral("请填写书名。"));
        m_title->setFocus();
        return;
    }
    if (m_author->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("无法保存"), QStringLiteral("请填写作者。"));
        m_author->setFocus();
        return;
    }
    if (m_mode == Mode::Add && m_total->value() <= 0) {
        QMessageBox::warning(this, QStringLiteral("无法保存"),
                             QStringLiteral("新增图书的馆藏总量至少为 1 册。"));
        m_total->setFocus();
        return;
    }
    accept();
}
