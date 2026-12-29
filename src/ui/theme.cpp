#include "ui/theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleHints>

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif

namespace {

struct Scheme
{
    QColor surface;  // bars, menus and dialogs
    QColor field;    // text and number fields
    QColor backdrop; // behind the image
    QColor border;
    QColor outline;  // around the chosen tool or color
    QColor hover;
    QColor checked;
    QColor text;
    QColor muted;
    QColor disabled;
    QColor link;
};

const Scheme light{QColor(0xFFFFFF), QColor(0xFFFFFF), QColor(0xE9ECEF), QColor(0xDDE1E6), QColor(0x1976D2), QColor(0xEEF1F4),
                   QColor(0xDCEBFB), QColor(0x1F2328), QColor(0x5B626B), QColor(0xA9AFB7), QColor(0x1565C0)};
const Scheme dark{QColor(0x26282C), QColor(0x1D1F22), QColor(0x17181A), QColor(0x3E4248), QColor(0x64B5F6), QColor(0x34373C),
                  QColor(0x1E3A57), QColor(0xE8EAED), QColor(0xA3A9B2), QColor(0x6B7078), QColor(0x64B5F6)};

QPalette paletteFor(const Scheme &s)
{
    QPalette p(s.surface, s.surface); // also derives the shades Fusion uses for frames
    p.setColor(QPalette::Dark, s.backdrop); // the role the canvas area uses
    p.setColor(QPalette::Base, s.field);
    p.setColor(QPalette::AlternateBase, s.hover);
    p.setColor(QPalette::ToolTipBase, s.surface);
    p.setColor(QPalette::ToolTipText, s.text);
    p.setColor(QPalette::PlaceholderText, s.muted);
    p.setColor(QPalette::Highlight, Theme::primary);
    p.setColor(QPalette::HighlightedText, Theme::onAccent);
    p.setColor(QPalette::Link, s.link);
    p.setColor(QPalette::LinkVisited, s.link);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(role, s.text);
        p.setColor(QPalette::Disabled, role, s.disabled);
    }
    return p;
}

QString styleSheetFor(const Scheme &s)
{
    // button-layout 0 is the Windows order. Linux desktops would each use their own.
    return QStringLiteral(R"(
QToolBar { background: %surface; border: none; border-bottom: 1px solid %border; padding: 4px 6px; spacing: 2px; }
QToolBar:left { border-bottom: none; border-right: 1px solid %border; }
QToolBar:right { border-bottom: none; border-left: 1px solid %border; }
QToolBar:bottom { border-bottom: none; border-top: 1px solid %border; }
QToolBar::separator:horizontal { background: %border; width: 1px; margin: 6px 6px; }
QToolBar::separator:vertical { background: %border; height: 1px; margin: 6px 6px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: 6px; padding: 4px; }
QToolBar QToolButton:hover, QToolBar QToolButton:pressed { background: %hover; }
QToolBar QToolButton:checked { background: %checked; border-color: %outline; }
QToolBar QToolButton:focus { border-color: %outline; }
QToolBar QToolButton#qt_toolbar_ext_button { border: none; padding: 0; }
QMenuBar { background: %surface; border: none; padding: 2px 4px; }
QMenuBar::item { background: transparent; border-radius: 4px; padding: 4px 8px; }
QMenuBar::item:selected { background: %hover; }
QMessageBox, QDialogButtonBox { button-layout: 0; }
QStatusBar { background: %surface; border-top: 1px solid %border; }
QStatusBar::item { border: none; }
QStatusBar QLabel { color: %muted; padding: 2px 8px; }
QToolBar#regionBar { border: 1px solid %border; border-radius: 8px; }
QFrame#capturePreview { background: %surface; border: 1px solid %border; }
QScrollArea#canvasArea { border: none; }
QScrollArea#canvasArea QScrollBar { background: %backdrop; border: none; }
QScrollArea#canvasArea QScrollBar:vertical { width: 12px; }
QScrollArea#canvasArea QScrollBar:horizontal { height: 12px; }
QScrollArea#canvasArea QScrollBar::handle { background: %muted; border-radius: 3px; margin: 3px; }
QScrollArea#canvasArea QScrollBar::handle:vertical { min-height: 30px; }
QScrollArea#canvasArea QScrollBar::handle:horizontal { min-width: 30px; }
QScrollArea#canvasArea QScrollBar::add-line, QScrollArea#canvasArea QScrollBar::sub-line { width: 0; height: 0; }
QScrollArea#canvasArea QScrollBar::add-page, QScrollArea#canvasArea QScrollBar::sub-page { background: none; }
)")
        .replace(QLatin1String("%surface"), s.surface.name())
        .replace(QLatin1String("%backdrop"), s.backdrop.name())
        .replace(QLatin1String("%border"), s.border.name())
        .replace(QLatin1String("%outline"), s.outline.name())
        .replace(QLatin1String("%hover"), s.hover.name())
        .replace(QLatin1String("%checked"), s.checked.name())
        .replace(QLatin1String("%muted"), s.muted.name());
}

} // namespace

void Theme::apply(bool useDark)
{
    const Scheme &scheme = useDark ? dark : light;
    QApplication::setPalette(paletteFor(scheme));
    qApp->setStyleSheet(styleSheetFor(scheme));
}

void Theme::install()
{
#ifndef Q_OS_MACOS // the native look fits in better there
    const QStyleHints *hints = QGuiApplication::styleHints();
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    // Our colors would hide the ones a high contrast user has chosen.
    if (hints->accessibility()->contrastPreference() == Qt::ContrastPreference::HighContrast)
        return;
#endif
    // Desktops that do not report a scheme still give a dark or light palette.
    const bool darkPalette = QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
    const auto update = [darkPalette](Qt::ColorScheme scheme) {
        apply(scheme == Qt::ColorScheme::Unknown ? darkPalette : scheme == Qt::ColorScheme::Dark);
    };
    QApplication::setStyle(QStringLiteral("Fusion"));
    update(hints->colorScheme());
    QObject::connect(hints, &QStyleHints::colorSchemeChanged, qApp, update);
#endif
}

QString Theme::primaryButton()
{
    return QStringLiteral(
               "QToolButton { background: %1; color: %2; border: 1px solid %1; border-radius: 6px;"
               " padding: 4px 12px 4px 8px; font-weight: 600; }"
               "QToolButton:hover { background: %3; }"
               "QToolButton:pressed { background: %4; }"
               "QToolButton:focus { border-color: %2; }")
        .arg(primary.name(), onAccent.name(), primary.darker(112).name(), primary.darker(125).name());
}
