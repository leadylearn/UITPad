#include "Icons.h"

#include <QFileInfo>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QtMath>

namespace {

QPainterPath documentPath(qreal x, qreal y, qreal w, qreal h, qreal fold)
{
    QPainterPath path;
    path.moveTo(x, y);
    path.lineTo(x + w - fold, y);
    path.lineTo(x + w, y + fold);
    path.lineTo(x + w, y + h);
    path.lineTo(x, y + h);
    path.closeSubpath();
    return path;
}

QPainterPath folderPath()
{
    QPainterPath path;
    path.moveTo(3, 6.5);
    path.lineTo(9.5, 6.5);
    path.lineTo(11.5, 8.5);
    path.lineTo(21, 8.5);
    path.lineTo(21, 18.5);
    path.lineTo(3, 18.5);
    path.closeSubpath();
    return path;
}

void arrowHead(QPainter &p, QPointF tip, qreal angleDegrees, qreal length = 3.5)
{
    const qreal a = qDegreesToRadians(angleDegrees);
    const QPointF left(tip.x() - length * qCos(a - M_PI / 5), tip.y() - length * qSin(a - M_PI / 5));
    const QPointF right(tip.x() - length * qCos(a + M_PI / 5), tip.y() - length * qSin(a + M_PI / 5));
    p.drawLine(tip, left);
    p.drawLine(tip, right);
}

void drawIcon(QPainter &p, IconKind kind)
{
    switch (kind) {
    case IconKind::Files:
        p.drawPath(documentPath(8, 3, 11, 14, 3.5));
        p.drawPolyline(QPolygonF({QPointF(5, 7), QPointF(5, 21), QPointF(15, 21)}));
        break;
    case IconKind::Search:
        p.drawEllipse(QPointF(10.5, 10.5), 6, 6);
        p.drawLine(QPointF(15, 15), QPointF(20.5, 20.5));
        break;
    case IconKind::Replace:
        p.drawLine(QPointF(4, 8), QPointF(18, 8));
        arrowHead(p, QPointF(19, 8), 0);
        p.drawLine(QPointF(20, 16), QPointF(6, 16));
        arrowHead(p, QPointF(5, 16), 180);
        break;
    case IconKind::NewFile:
        p.drawPath(documentPath(5, 3, 14, 18, 4));
        p.drawLine(QPointF(12, 10), QPointF(12, 17));
        p.drawLine(QPointF(8.5, 13.5), QPointF(15.5, 13.5));
        break;
    case IconKind::OpenFile:
        p.drawPath(documentPath(5, 3, 14, 18, 4));
        p.drawLine(QPointF(8.5, 11), QPointF(15.5, 11));
        p.drawLine(QPointF(8.5, 14.5), QPointF(15.5, 14.5));
        p.drawLine(QPointF(8.5, 18), QPointF(12.5, 18));
        break;
    case IconKind::OpenFolder:
        p.drawPath(folderPath());
        break;
    case IconKind::Save:
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 2.5, 2.5);
        p.drawRect(QRectF(8, 4, 8, 4.5));
        p.drawRect(QRectF(7.5, 13, 9, 7));
        break;
    case IconKind::Sun:
        p.drawEllipse(QPointF(12, 12), 4, 4);
        for (int i = 0; i < 8; ++i) {
            const qreal a = qDegreesToRadians(45.0 * i);
            p.drawLine(QPointF(12 + 6.8 * qCos(a), 12 + 6.8 * qSin(a)),
                       QPointF(12 + 9 * qCos(a), 12 + 9 * qSin(a)));
        }
        break;
    case IconKind::Moon: {
        QPainterPath full;
        full.addEllipse(QPointF(12, 12), 8, 8);
        QPainterPath cut;
        cut.addEllipse(QPointF(16.5, 8.5), 7, 7);
        p.drawPath(full.subtracted(cut));
        break;
    }
    case IconKind::Undo: {
        QPainterPath path;
        path.moveTo(6, 10);
        path.lineTo(14, 10);
        path.cubicTo(17.5, 10, 19.5, 12.5, 19.5, 15);
        path.cubicTo(19.5, 17.5, 17.5, 19.5, 14, 19.5);
        path.lineTo(10, 19.5);
        p.drawPath(path);
        arrowHead(p, QPointF(5.5, 10), 180, 4);
        break;
    }
    case IconKind::Redo: {
        QPainterPath path;
        path.moveTo(18, 10);
        path.lineTo(10, 10);
        path.cubicTo(6.5, 10, 4.5, 12.5, 4.5, 15);
        path.cubicTo(4.5, 17.5, 6.5, 19.5, 10, 19.5);
        path.lineTo(14, 19.5);
        p.drawPath(path);
        arrowHead(p, QPointF(18.5, 10), 0, 4);
        break;
    }
    case IconKind::Close:
        p.drawLine(QPointF(7, 7), QPointF(17, 17));
        p.drawLine(QPointF(17, 7), QPointF(7, 17));
        break;
    case IconKind::Plus:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case IconKind::Keyboard:
        p.drawRoundedRect(QRectF(3, 6.5, 18, 11), 2, 2);
        for (int i = 0; i < 4; ++i)
            p.drawPoint(QPointF(7 + 3.3 * i, 10));
        p.drawLine(QPointF(8, 14), QPointF(16, 14));
        break;
    case IconKind::Clock:
        p.drawEllipse(QPointF(12, 12), 8, 8);
        p.drawPolyline(QPolygonF({QPointF(12, 7.5), QPointF(12, 12), QPointF(15, 14)}));
        break;
    }
}

}

QIcon makeIcon(IconKind kind, const QColor &color, int size)
{
    QIcon icon;
    for (const qreal ratio : {1.0, 2.0}) {
        QPixmap pixmap(qRound(size * ratio), qRound(size * ratio));
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(size / 24.0, size / 24.0);
        QPen pen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        drawIcon(painter, kind);
        painter.end();

        icon.addPixmap(pixmap);
    }
    return icon;
}

QColor fileTypeColor(const QString &fileName)
{
    const QString suffix = QFileInfo(fileName).suffix().toLower();
    if (suffix == QStringLiteral("cpp") || suffix == QStringLiteral("cc") || suffix == QStringLiteral("cxx"))
        return QColor("#5B9BF0");
    if (suffix == QStringLiteral("h") || suffix == QStringLiteral("hpp"))
        return QColor("#B48EF5");
    if (suffix == QStringLiteral("txt") || suffix == QStringLiteral("md"))
        return QColor("#8B93A3");
    return QColor("#F0A04B");
}

QIcon fileTypeIcon(const QString &fileName)
{
    QIcon icon;
    for (const qreal ratio : {1.0, 2.0}) {
        QPixmap pixmap(qRound(16 * ratio), qRound(16 * ratio));
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fileTypeColor(fileName));
        painter.drawRoundedRect(QRectF(3, 3, 10, 10), 3, 3);
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}
