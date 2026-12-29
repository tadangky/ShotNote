#pragma once

#include <QColor>
#include <QList>
#include <QSize>
#include <QString>

// Shared colors and sizes. The light and dark window colors are in theme.cpp.
namespace Theme {

inline QList<QColor> annotationColors()
{
    return {QColor(0xE5, 0x39, 0x35), QColor(0xFB, 0x8C, 0x00), QColor(0xFD, 0xD8, 0x35),
            QColor(0x43, 0xA0, 0x47), QColor(0x1E, 0x88, 0xE5), QColor(0x00, 0x00, 0x00),
            QColor(0xFF, 0xFF, 0xFF)};
}

inline constexpr QColor accent{0x1E, 0x88, 0xE5};
inline constexpr QColor primary{0x19, 0x76, 0xD2}; // darker than accent: readable under white text
inline constexpr QColor onAccent{0xFF, 0xFF, 0xFF};
inline constexpr QColor overlayDim{0, 0, 0, 110};

inline constexpr int iconSize = 22;
inline constexpr int handleSize = 9; // logical pixels, independent of zoom
inline constexpr int hitTolerance = 5;
inline constexpr int barGap = 10; // between a selected area and its tools
inline constexpr QSize previewSize{240, 160}; // largest picture of a new capture
inline constexpr int previewMargin = 16; // to the edges of the screen

inline constexpr int defaultStroke = 4;
inline constexpr int maxStroke = 40;
inline constexpr int defaultFontSize = 24;
inline constexpr int minFontSize = 8;
inline constexpr int maxFontSize = 200;

void install(); // flat look that follows the light or dark setting of the system
void apply(bool useDark);
QString primaryButton(); // style sheet for the main action

} // namespace Theme
