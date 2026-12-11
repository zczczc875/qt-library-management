#pragma once

#include "catalog/catalog_types.h"

#include <QDialog>

class QLineEdit;
class QSpinBox;

// 新增 / 编辑图书对话框。只负责收集并做界面级校验，业务规则由 CatalogService 判定。
class BookDialog : public QDialog {
    Q_OBJECT

public:
    enum class Mode { Add, Edit };

    BookDialog(Mode mode, const BookDraft &initial, QWidget *parent = nullptr);

    BookDraft draft() const;

private slots:
    void onAccept();

private:
    Mode m_mode;
    QLineEdit *m_code = nullptr;
    QLineEdit *m_title = nullptr;
    QLineEdit *m_author = nullptr;
    QSpinBox *m_total = nullptr;
};
