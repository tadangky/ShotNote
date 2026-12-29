#include "ui/icons.h"

#include "ui/theme.h"

#include <QGuiApplication>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>

namespace {

// All glyphs are drawn in a 24 x 24 box.
void drawGlyph(QPainter &p, Glyph glyph, const QColor &ink)
{
    p.setPen(QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    switch (glyph) {
    case Glyph::Select:
        p.drawLine(QPointF(12, 3), QPointF(12, 21));
        p.drawLine(QPointF(3, 12), QPointF(21, 12));
        p.drawPolyline(QPolygonF{{9, 6}, {12, 3}, {15, 6}});
        p.drawPolyline(QPolygonF{{9, 18}, {12, 21}, {15, 18}});
        p.drawPolyline(QPolygonF{{6, 9}, {3, 12}, {6, 15}});
        p.drawPolyline(QPolygonF{{18, 9}, {21, 12}, {18, 15}});
        break;
    case Glyph::Arrow:
        p.drawLine(QPointF(4, 20), QPointF(19, 5));
        p.drawPolyline(QPolygonF{{11, 5}, {19, 5}, {19, 13}});
        break;
    case Glyph::Line:
        p.drawLine(QPointF(4, 20), QPointF(20, 4));
        break;
    case Glyph::Rect:
        p.drawRect(QRectF(4, 6, 16, 12));
        break;
    case Glyph::Ellipse:
        p.drawEllipse(QRectF(3, 5, 18, 14));
        break;
    case Glyph::Pen:
        p.drawPolygon(QPolygonF{{4, 20}, {5, 15}, {16, 4}, {20, 8}, {9, 19}});
        p.drawLine(QPointF(13, 7), QPointF(17, 11));
        break;
    case Glyph::Highlighter:
        p.drawPolygon(QPolygonF{{8, 13}, {15, 4}, {20, 8}, {12, 16}});
        p.drawPolyline(QPolygonF{{8, 13}, {7, 17}, {12, 16}});
        p.setPen(QPen(ink, 3));
        p.drawLine(QPointF(4, 21), QPointF(18, 21));
        break;
    case Glyph::Text:
        p.drawPolyline(QPolygonF{{5, 7}, {5, 4}, {19, 4}, {19, 7}});
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        p.drawLine(QPointF(9, 20), QPointF(15, 20));
        break;
    case Glyph::Number:
        p.drawEllipse(QRectF(3, 3, 18, 18));
        p.drawPolyline(QPolygonF{{10.4, 9.4}, {12.8, 7.7}, {12.8, 16.3}});
        break;
    case Glyph::Mosaic:
        p.drawRect(QRectF(4, 4, 16, 16));
        for (int i = 0; i < 16; ++i) {
            if ((i / 4 + i) % 2 == 0)
                p.fillRect(QRectF(4 + i % 4 * 4, 4 + i / 4 * 4, 4, 4), ink);
        }
        break;
    case Glyph::Crop:
        p.drawPolyline(QPolygonF{{7, 2}, {7, 17}, {22, 17}});
        p.drawPolyline(QPolygonF{{2, 7}, {17, 7}, {17, 22}});
        break;
    case Glyph::Region:
        p.drawPolyline(QPolygonF{{3, 8}, {3, 4}, {7, 4}});
        p.drawPolyline(QPolygonF{{17, 4}, {21, 4}, {21, 8}});
        p.drawPolyline(QPolygonF{{21, 16}, {21, 20}, {17, 20}});
        p.drawPolyline(QPolygonF{{7, 20}, {3, 20}, {3, 16}});
        p.drawLine(QPointF(12, 9), QPointF(12, 15));
        p.drawLine(QPointF(9, 12), QPointF(15, 12));
        break;
    case Glyph::Screen:
        p.drawRect(QRectF(3, 4, 18, 12));
        p.drawLine(QPointF(12, 16), QPointF(12, 20));
        p.drawLine(QPointF(8, 20), QPointF(16, 20));
        break;
    case Glyph::Open:
        p.drawPolygon(QPolygonF{{3, 19}, {3, 5}, {9, 5}, {11, 8}, {21, 8}, {21, 19}});
        break;
    case Glyph::Save:
        p.drawPolyline(QPolygonF{{4, 15}, {4, 20}, {20, 20}, {20, 15}});
        p.drawLine(QPointF(12, 3), QPointF(12, 15));
        p.drawPolyline(QPolygonF{{8, 11}, {12, 15}, {16, 11}});
        break;
    case Glyph::Copy:
        p.drawRect(QRectF(8, 8, 12, 12));
        p.drawPolyline(QPolygonF{{5, 16}, {4, 16}, {4, 4}, {16, 4}, {16, 5}});
        break;
    case Glyph::Redo:
        p.translate(24, 0);
        p.scale(-1, 1);
        [[fallthrough]];
    case Glyph::Undo: {
        QPainterPath path(QPointF(4, 9));
        path.lineTo(14, 9);
        path.cubicTo(22, 9, 22, 19, 14, 19);
        path.lineTo(9, 19);
        p.drawPath(path);
        p.drawPolyline(QPolygonF{{8, 5}, {4, 9}, {8, 13}});
        break;
    }
    case Glyph::Window:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2, 2);
        p.drawLine(QPointF(3, 9), QPointF(21, 9));
        break;
    case Glyph::Close:
        p.drawLine(QPointF(6, 6), QPointF(18, 18));
        p.drawLine(QPointF(18, 6), QPointF(6, 18));
        break;
    case Glyph::MoreDown:
        p.translate(24, 0);
        p.rotate(90);
        [[fallthrough]];
    case Glyph::MoreRight:
        p.drawPolyline(QPolygonF{{6, 6}, {12, 12}, {6, 18}});
        p.drawPolyline(QPolygonF{{13, 6}, {19, 12}, {13, 18}});
        break;
    }
}

class GlyphEngine : public QIconEngine
{
public:
    GlyphEngine(Glyph glyph, const QColor &ink) : m_glyph(glyph), m_ink(ink) {}

    void paint(QPainter *p, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        const auto group = mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active;
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(rect.width(), rect.height());
        p->translate(QRectF(rect).center() - QPointF(side / 2, side / 2));
        p->scale(side / 24, side / 24);
        drawGlyph(*p, m_glyph, m_ink.isValid()
                      ? m_ink : QGuiApplication::palette().color(group, QPalette::WindowText));
        p->restore();
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap pixmap(size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        paint(&p, pixmap.rect(), mode, state);
        return pixmap;
    }

    QIconEngine *clone() const override { return new GlyphEngine(m_glyph, m_ink); }

private:
    Glyph m_glyph;
    QColor m_ink;
};

} // namespace

QIcon glyphIcon(Glyph glyph, const QColor &ink)
{
    return QIcon(new GlyphEngine(glyph, ink));
}

QIcon toolIcon(Tool tool)
{
    static_assert(int(Tool::Crop) == int(Glyph::Crop), "Glyph starts with the tools, in order");
    return glyphIcon(Glyph(int(tool)));
}

QIcon colorIcon(const QColor &color)
{
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(128, 128, 128), 3));
    p.setBrush(color);
    p.drawEllipse(8, 8, 48, 48);
    return QIcon(pixmap);
}

QIcon customColorIcon(const QColor &color)
{
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    QConicalGradient wheel(32, 32, 90);
    constexpr int steps = 6;
    for (int i = 0; i <= steps; ++i)
        wheel.setColorAt(qreal(i) / steps, QColor::fromHsv(i % steps * 360 / steps, 200, 235));
    p.setPen(QPen(wheel, 8));
    p.drawEllipse(8, 8, 48, 48);
    p.setPen(QPen(QColor(128, 128, 128), 2));
    p.setBrush(color);
    p.drawEllipse(18, 18, 28, 28);
    return QIcon(pixmap);
}

QImage appIconImage(int size)
{
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
#ifdef Q_OS_MACOS
    // Apple's grid: an 824 square in the middle of 1024.
    const qreal margin = size * 100.0 / 1024;
    p.translate(margin, margin);
    p.scale((size - 2 * margin) / 24.0, (size - 2 * margin) / 24.0);
#else
    p.scale(size / 24.0, size / 24.0);
#endif
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::accent);
    p.drawRoundedRect(QRectF(0, 0, 24, 24), 5, 5);
    p.translate(3, 3);
    p.scale(0.75, 0.75);
    drawGlyph(p, Glyph::Region, Theme::onAccent);
    p.end();
    return image;
}

QIcon appIcon()
{
    QIcon icon;
    for (int size : {16, 20, 24, 32, 40, 48, 64, 128, 256, 512, 1024})
        icon.addPixmap(QPixmap::fromImage(appIconImage(size)));
    return icon;
}
