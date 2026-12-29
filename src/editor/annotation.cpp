#include "editor/annotation.h"

#include <QFontMetricsF>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QtMath>

namespace {

constexpr int highlighterScale = 5;
constexpr qreal highlighterOpacity = 0.45;
constexpr int textFlags = Qt::AlignLeft | Qt::AlignTop;

qreal strokeWidth(const Annotation &a)
{
    return a.kind == Tool::Highlighter ? a.width * highlighterScale : a.width;
}

qreal arrowHeadLength(const Annotation &a)
{
    return qMax<qreal>(14, a.width * 4);
}

qreal numberRadius(const Annotation &a)
{
    return a.fontSize * 0.8;
}

QPainterPath outline(const Annotation &a)
{
    QPainterPath path;
    if (a.points.isEmpty())
        return path;
    if (a.kind == Tool::Rect) {
        path.addRect(QRectF(a.points.first(), a.points.last()).normalized());
    } else if (a.kind == Tool::Ellipse) {
        path.addEllipse(QRectF(a.points.first(), a.points.last()).normalized());
    } else {
        path.moveTo(a.points.first());
        for (int i = 1; i < a.points.size(); ++i)
            path.lineTo(a.points.at(i));
        // A click without a drag still leaves a visible dot.
        if (a.points.size() == 1)
            path.lineTo(a.points.first() + QPointF(0.01, 0));
    }
    return path;
}

QColor readableOn(const QColor &background)
{
    return qGray(background.rgb()) > 150 ? QColor(Qt::black) : QColor(Qt::white);
}

void paintArrow(QPainter &p, const Annotation &a)
{
    const QPointF tip = a.points.last();
    const QLineF line(tip, a.points.first());
    if (line.length() < 1)
        return;
    const qreal head = qMin(arrowHeadLength(a), line.length());
    const QPointF back = (line.p2() - tip) / line.length();
    const QPointF side(-back.y(), back.x());
    const QPointF neck = tip + back * head;

    p.setPen(QPen(a.color, a.width, Qt::SolidLine, Qt::RoundCap));
    if (line.length() > head)
        p.drawLine(a.points.first(), neck);
    p.setPen(QPen(a.color, 1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(a.color);
    p.drawPolygon(QPolygonF{tip, neck + side * head * 0.5, neck - side * head * 0.5});
}

void paintMosaic(QPainter &p, const Annotation &a, const QImage &base)
{
    const QRect area = QRectF(a.points.first(), a.points.last()).normalized().toAlignedRect()
                           .intersected(base.rect());
    if (area.isEmpty())
        return;
    // Average whole blocks, so the original pixels are not in the exported image.
    const int block = qMax(12, a.width * 3);
    const QSize small(qMax(1, area.width() / block), qMax(1, area.height() / block));
    const QImage blocks = base.copy(area).scaled(small, Qt::IgnoreAspectRatio,
                                                 Qt::SmoothTransformation);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.drawImage(area, blocks);
}

} // namespace

QPointF constrainedPoint(QPointF start, QPointF end, bool line)
{
    const QPointF d = end - start;
    if (line) {
        const qreal length = std::hypot(d.x(), d.y());
        const qreal angle = qRound(std::atan2(d.y(), d.x()) / M_PI_4) * M_PI_4;
        return start + QPointF(std::cos(angle), std::sin(angle)) * length;
    }
    const qreal side = qMax(qAbs(d.x()), qAbs(d.y()));
    return start + QPointF(d.x() < 0 ? -side : side, d.y() < 0 ? -side : side);
}

QFont Annotation::font() const
{
    QFont f;
    f.setPixelSize(qMax(1, fontSize));
    f.setBold(kind == Tool::Number);
    return f;
}

QRectF Annotation::bounds() const
{
    if (points.isEmpty())
        return {};
    if (kind == Tool::Text) {
        const QRectF r = QFontMetricsF(font()).boundingRect(QRectF(0, 0, 1e5, 1e5), textFlags, text);
        return r.translated(points.first());
    }
    if (kind == Tool::Number) {
        const qreal r = numberRadius(*this);
        return QRectF(points.first() - QPointF(r, r), QSizeF(2 * r, 2 * r));
    }
    const QRectF r = points.boundingRect();
    if (kind == Tool::Mosaic)
        return r;
    const qreal m = (kind == Tool::Arrow ? arrowHeadLength(*this) : strokeWidth(*this)) / 2;
    return r.adjusted(-m, -m, m, m);
}

bool Annotation::hitTest(QPointF pos, qreal tolerance) const
{
    if (!bounds().adjusted(-tolerance, -tolerance, tolerance, tolerance).contains(pos))
        return false;
    if (kind == Tool::Text || kind == Tool::Number || kind == Tool::Mosaic)
        return true;
    QPainterPathStroker stroker;
    stroker.setWidth(strokeWidth(*this) + 2 * tolerance);
    stroker.setCapStyle(Qt::RoundCap);
    return stroker.createStroke(outline(*this)).contains(pos);
}

QPolygonF Annotation::handles() const
{
    if (points.size() < 2)
        return {};
    const QPointF a = points.first();
    const QPointF b = points.last();
    if (isLine())
        return {a, b};
    if (isBox()) // the opposite corner of handle i is handle (i + 2) % 4
        return {a, QPointF(b.x(), a.y()), b, QPointF(a.x(), b.y())};
    return {};
}

void Annotation::moveHandle(int index, QPointF pos, bool constrain)
{
    const QPolygonF h = handles();
    if (index < 0 || index >= h.size())
        return;
    const QPointF fixed = isLine() ? h.at(1 - index) : h.at((index + 2) % 4);
    if (constrain)
        pos = constrainedPoint(fixed, pos, isLine());
    if (isLine() && index == 0)
        points = {pos, fixed};
    else
        points = {fixed, pos};
}

void Annotation::paint(QPainter &p, const QImage &base) const
{
    if (points.isEmpty())
        return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(Qt::NoBrush);
    switch (kind) {
    case Tool::Arrow:
        paintArrow(p, *this);
        break;
    case Tool::Mosaic:
        paintMosaic(p, *this, base);
        break;
    case Tool::Highlighter:
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.setOpacity(highlighterOpacity);
        [[fallthrough]];
    case Tool::Line:
    case Tool::Rect:
    case Tool::Ellipse:
    case Tool::Pen:
        p.setPen(QPen(color, strokeWidth(*this), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(outline(*this));
        break;
    case Tool::Text:
        p.setFont(font());
        p.setPen(color);
        p.drawText(bounds().adjusted(0, 0, 1, 1), textFlags | Qt::TextDontClip, text);
        break;
    case Tool::Number: {
        const QColor ink = readableOn(color);
        p.setPen(QPen(ink, qMax(1.0, fontSize / 14.0)));
        p.setBrush(color);
        p.drawEllipse(bounds());
        // Centered by its shape: fonts leave uneven space around a digit, most of all "1".
        QPainterPath digits;
        digits.addText(0, 0, font(), QString::number(number));
        digits.translate(points.first() - digits.boundingRect().center());
        p.fillPath(digits, ink);
        break;
    }
    case Tool::Select:
    case Tool::Crop:
        break;
    }
    p.restore();
}
