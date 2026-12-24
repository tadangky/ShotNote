#pragma once

#include <QColor>
#include <QList>

// Shared colours and sizes. Everything else comes from the system palette.
namespace Theme {

inline QList<QColor> annotationColors()
{
    return {QColor(0xE5, 0x39, 0x35), QColor(0xFB, 0x8C, 0x00), QColor(0xFD, 0xD8, 0x35),
            QColor(0x43, 0xA0, 0x47), QColor(0x1E, 0x88, 0xE5), QColor(0x00, 0x00, 0x00),
            QColor(0xFF, 0xFF, 0xFF)};
}

inline constexpr QColor accent{0x1E, 0x88, 0xE5};
inline constexpr QColor onAccent{0xFF, 0xFF, 0xFF};
inline constexpr QColor overlayDim{0, 0, 0, 110};

inline constexpr int iconSize = 24;
inline constexpr int handleSize = 9; // logical pixels, independent of zoom
inline constexpr int hitTolerance = 5;

inline constexpr int defaultStroke = 4;
inline constexpr int maxStroke = 40;
inline constexpr int defaultFontSize = 24;
inline constexpr int minFontSize = 8;
inline constexpr int maxFontSize = 200;

} // namespace Theme
