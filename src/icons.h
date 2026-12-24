#pragma once

#include "annotation.h"

#include <QIcon>

enum class Glyph {
    Select, Arrow, Line, Rect, Ellipse, Pen, Highlighter, Text, Number, Mosaic, Crop,
    Region, Screen, Open, Save, Copy, Undo, Redo
};

// Line icons drawn in the current palette, so they follow light and dark mode.
QIcon glyphIcon(Glyph glyph);
QIcon toolIcon(Tool tool);
QIcon colorIcon(const QColor &color);
QIcon appIcon();
