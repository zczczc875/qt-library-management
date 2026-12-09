#include "library_brand_widget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

LibraryBrandWidget::LibraryBrandWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *seal = new QLabel(QStringLiteral("圖"), this);
    seal->setObjectName(QStringLiteral("BrandSeal"));
    seal->setAlignment(Qt::AlignCenter);
    seal->setFixedSize(52, 52);

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(1);

    auto *title = new QLabel(QStringLiteral("中山大学图书馆"), this);
    title->setObjectName(QStringLiteral("LibraryTitle"));
    auto *subtitle =
        new QLabel(QStringLiteral("SUN YAT-SEN UNIVERSITY LIBRARY"), this);
    subtitle->setObjectName(QStringLiteral("LibrarySubtitle"));

    textLayout->addWidget(title);
    textLayout->addWidget(subtitle);

    layout->addWidget(seal);
    layout->addLayout(textLayout);
}
