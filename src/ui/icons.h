#pragma once

#include "editor/annotation.h"

#include <QIcon>

enum class Glyph {
    Select, Arrow, Line, Rect, Ellipse, Pen, Highlighter, Text, Number, Mosaic, Crop,
    Region, Screen, Open, Save, Copy, Undo, Redo, MoreRight, MoreDown, Close, Window
};

// Line icons drawn in the current palette, so they follow light and dark mode.
QIcon glyphIcon(Glyph glyph, const QColor &ink = {}); // or always in the given color
QIcon toolIcon(Tool tool);
QIcon colorIcon(const QColor &color);
QIcon customColorIcon(const QColor &color); // inside a ring of all colors
QIcon appIcon();
// The app icon at one size. On macOS it keeps the margin of the system's icon grid,
// so that it lines up with the other icons in the Dock.
QImage appIconImage(int size);
