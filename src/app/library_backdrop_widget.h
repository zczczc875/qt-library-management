#pragma once

#include <QWidget>

class LibraryBackdropWidget : public QWidget
{
public:
    explicit LibraryBackdropWidget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
