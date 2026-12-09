#include "library_backdrop_widget.h"

#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>

namespace {
void drawAcademicHall(QPainter &painter,
                      const QRectF &area,
                      bool mirrored)
{
    painter.save();
    if (mirrored) {
        painter.translate(area.center());
        painter.scale(-1.0, 1.0);
        painter.translate(-area.center());
    }

    const QColor wall(QStringLiteral("#e6e0d1"));
    const QColor wallShadow(QStringLiteral("#d5cebe"));
    const QColor roof(QStringLiteral("#8f3932"));
    const QColor trim(QStringLiteral("#f8f4e9"));
    const QColor window(QStringLiteral("#356f70"));

    const qreal x = area.left();
    const qreal y = area.top();
    const qreal width = area.width();
    const qreal height = area.height();

    painter.setPen(Qt::NoPen);
    painter.setBrush(wallShadow);
    painter.drawRect(QRectF(x + width * 0.06,
                            y + height * 0.33,
                            width * 0.88,
                            height * 0.60));
    painter.setBrush(wall);
    painter.drawRect(QRectF(x + width * 0.12,
                            y + height * 0.25,
                            width * 0.76,
                            height * 0.61));

    QPainterPath roofPath;
    roofPath.moveTo(x - width * 0.03, y + height * 0.27);
    roofPath.lineTo(x + width * 0.16, y + height * 0.06);
    roofPath.lineTo(x + width * 0.84, y + height * 0.06);
    roofPath.lineTo(x + width * 1.03, y + height * 0.27);
    roofPath.lineTo(x + width * 0.92, y + height * 0.33);
    roofPath.lineTo(x + width * 0.08, y + height * 0.33);
    roofPath.closeSubpath();
    painter.setBrush(roof);
    painter.drawPath(roofPath);

    painter.setBrush(trim);
    painter.drawRect(QRectF(x + width * 0.04,
                            y + height * 0.31,
                            width * 0.92,
                            height * 0.035));

    painter.setBrush(QColor(QStringLiteral("#c9bfaa")));
    painter.drawRect(QRectF(x + width * 0.18,
                            y + height * 0.44,
                            width * 0.64,
                            height * 0.035));
    painter.drawRect(QRectF(x + width * 0.18,
                            y + height * 0.63,
                            width * 0.64,
                            height * 0.035));

    painter.setBrush(window);
    const qreal windowWidth = width * 0.075;
    const qreal windowHeight = height * 0.10;
    for (int row = 0; row < 2; ++row) {
        for (int column = 0; column < 5; ++column) {
            painter.drawRect(QRectF(x + width * (0.19 + column * 0.135),
                                    y + height * (0.50 + row * 0.19),
                                    windowWidth,
                                    windowHeight));
        }
    }

    painter.setBrush(trim);
    painter.drawRect(QRectF(x + width * 0.42,
                            y + height * 0.63,
                            width * 0.16,
                            height * 0.23));
    painter.restore();
}

void drawTree(QPainter &painter, const QPointF &base, qreal scale)
{
    painter.save();
    painter.setPen(Qt::NoPen);

    painter.setBrush(QColor(QStringLiteral("#5f4432")));
    painter.drawRoundedRect(QRectF(base.x() - 4 * scale,
                                   base.y() - 88 * scale,
                                   8 * scale,
                                   92 * scale),
                            3 * scale,
                            3 * scale);

    painter.setBrush(QColor(QStringLiteral("#27735b")));
    painter.drawEllipse(QPointF(base.x() - 22 * scale, base.y() - 100 * scale),
                        34 * scale,
                        31 * scale);
    painter.drawEllipse(QPointF(base.x() + 22 * scale, base.y() - 104 * scale),
                        36 * scale,
                        32 * scale);
    painter.setBrush(QColor(QStringLiteral("#3f8d6d")));
    painter.drawEllipse(QPointF(base.x(), base.y() - 126 * scale),
                        43 * scale,
                        35 * scale);
    painter.restore();
}

void drawBridge(QPainter &painter, const QRectF &area)
{
    painter.save();
    painter.setPen(QPen(QColor(QStringLiteral("#d6d0bf")), 7,
                       Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    QPainterPath bridge;
    bridge.moveTo(area.left(), area.bottom());
    bridge.cubicTo(area.left() + area.width() * 0.18,
                   area.top(),
                   area.left() + area.width() * 0.82,
                   area.top(),
                   area.right(),
                   area.bottom());
    painter.drawPath(bridge);

    painter.setPen(QPen(QColor(QStringLiteral("#b5ad9b")), 2));
    for (int index = 1; index < 5; ++index) {
        const qreal x = area.left() + area.width() * index / 5.0;
        painter.drawLine(QPointF(x, area.bottom() - 20),
                         QPointF(x, area.bottom() + 7));
    }
    painter.restore();
}

void drawFloatingPages(QPainter &painter,
                       const QPointF &center,
                       qreal scale,
                       qreal rotation,
                       int alpha)
{
    painter.save();
    painter.translate(center);
    painter.rotate(rotation);
    painter.scale(scale, scale);
    painter.setPen(QPen(QColor(78, 76, 67, alpha), 1));
    painter.setBrush(QColor(252, 247, 232, alpha));
    painter.drawRoundedRect(QRectF(-48, -31, 96, 62), 3, 3);
    painter.drawLine(QPointF(0, -27), QPointF(0, 27));
    painter.setPen(QPen(QColor(105, 103, 92, alpha / 2), 1));
    for (int index = 0; index < 5; ++index) {
        const qreal y = -18 + index * 9;
        painter.drawLine(QPointF(-37, y), QPointF(-8, y));
        painter.drawLine(QPointF(9, y), QPointF(38, y));
    }
    painter.restore();
}
} // namespace

LibraryBackdropWidget::LibraryBackdropWidget(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void LibraryBackdropWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(QStringLiteral("#77c6c1")));

    const qreal width = this->width();
    const qreal height = this->height();

    QPainterPath farMountains;
    farMountains.moveTo(0, height * 0.42);
    farMountains.cubicTo(width * 0.12,
                         height * 0.27,
                         width * 0.23,
                         height * 0.35,
                         width * 0.34,
                         height * 0.24);
    farMountains.cubicTo(width * 0.48,
                         height * 0.10,
                         width * 0.61,
                         height * 0.33,
                         width * 0.74,
                         height * 0.22);
    farMountains.cubicTo(width * 0.86,
                         height * 0.13,
                         width * 0.94,
                         height * 0.31,
                         width,
                         height * 0.26);
    farMountains.lineTo(width, height);
    farMountains.lineTo(0, height);
    farMountains.closeSubpath();
    painter.fillPath(farMountains, QColor(QStringLiteral("#5aa9a5")));

    QPainterPath middleMountains;
    middleMountains.moveTo(0, height * 0.57);
    middleMountains.cubicTo(width * 0.13,
                            height * 0.37,
                            width * 0.28,
                            height * 0.54,
                            width * 0.42,
                            height * 0.38);
    middleMountains.cubicTo(width * 0.56,
                            height * 0.23,
                            width * 0.70,
                            height * 0.50,
                            width * 0.84,
                            height * 0.35);
    middleMountains.cubicTo(width * 0.92,
                            height * 0.27,
                            width * 0.97,
                            height * 0.42,
                            width,
                            height * 0.39);
    middleMountains.lineTo(width, height);
    middleMountains.lineTo(0, height);
    middleMountains.closeSubpath();
    painter.fillPath(middleMountains, QColor(QStringLiteral("#398d87")));

    QPainterPath nearBank;
    nearBank.moveTo(0, height * 0.74);
    nearBank.cubicTo(width * 0.18,
                     height * 0.66,
                     width * 0.31,
                     height * 0.75,
                     width * 0.48,
                     height * 0.70);
    nearBank.cubicTo(width * 0.66,
                     height * 0.65,
                     width * 0.79,
                     height * 0.76,
                     width,
                     height * 0.67);
    nearBank.lineTo(width, height);
    nearBank.lineTo(0, height);
    nearBank.closeSubpath();
    painter.fillPath(nearBank, QColor(QStringLiteral("#277b73")));

    painter.setPen(QPen(QColor(224, 250, 244, 105), 2));
    for (int index = 0; index < 7; ++index) {
        const qreal y = height * (0.77 + index * 0.028);
        QPainterPath wave;
        wave.moveTo(width * 0.03, y);
        wave.cubicTo(width * 0.22,
                     y - 9,
                     width * 0.34,
                     y + 9,
                     width * 0.52,
                     y);
        wave.cubicTo(width * 0.69,
                     y - 8,
                     width * 0.82,
                     y + 8,
                     width * 0.97,
                     y);
        painter.drawPath(wave);
    }

    drawFloatingPages(painter,
                      QPointF(width * 0.88, height * 0.22),
                      1.15,
                      -9,
                      86);
    drawFloatingPages(painter,
                      QPointF(width * 0.80, height * 0.30),
                      0.72,
                      12,
                      58);

    drawAcademicHall(painter,
                     QRectF(width * 0.025,
                            height * 0.48,
                            qMin(width * 0.20, 250.0),
                            height * 0.27),
                     false);
    drawBridge(painter,
               QRectF(width * 0.76,
                      height * 0.67,
                      qMin(width * 0.19, 230.0),
                      height * 0.15));

    drawTree(painter, QPointF(width * 0.13, height * 0.92), 1.0);
    drawTree(painter, QPointF(width * 0.94, height * 0.94), 0.62);
}
