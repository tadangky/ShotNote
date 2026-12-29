#pragma once

#include <QColor>
#include <QFont>
#include <QImage>
#include <QPolygonF>
#include <QString>

class QPainter;

enum class Tool {
    Select, Arrow, Line, Rect, Ellipse, Pen, Highlighter, Text, Number, Mosaic, Crop
};

// One drawn object. Coordinates are pixels of the original image.
struct Annotation
{
    int id = 0;
    Tool kind = Tool::Arrow;
    QPolygonF points; // two corners/ends, a freehand path, or one anchor (Text, Number)
    QColor color;
    int width = 0;
    int fontSize = 0;
    QString text;
    int number = 0;

    bool operator==(const Annotation &o) const
    {
        return id == o.id && kind == o.kind && points == o.points && color == o.color
            && width == o.width && fontSize == o.fontSize && text == o.text && number == o.number;
    }

    bool isLine() const { return kind == Tool::Arrow || kind == Tool::Line; }
    bool isBox() const
    {
        return kind == Tool::Rect || kind == Tool::Ellipse || kind == Tool::Mosaic;
    }
    bool isFreehand() const { return kind == Tool::Pen || kind == Tool::Highlighter; }

    QFont font() const;
    QRectF bounds() const;
    bool hitTest(QPointF pos, qreal tolerance) const;

    QPolygonF handles() const;
    void moveHandle(int index, QPointF pos, bool constrain);

    void paint(QPainter &painter, const QImage &base) const;
};

// End point adjusted so lines snap to 45 degrees and boxes become squares.
QPointF constrainedPoint(QPointF start, QPointF end, bool line);
