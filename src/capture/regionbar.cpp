#include "capture/regionbar.h"

#include "editor/canvas.h"
#include "editor/document.h"
#include "editor/toolinfo.h"
#include "ui/icons.h"
#include "ui/theme.h"

#include <QActionGroup>
#include <QApplication>
#include <QKeyEvent>
#include <QMenu>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>

namespace {

// Kept for the next capture, until the app quits.
struct Style
{
    QColor color = Theme::annotationColors().first();
    int stroke = Theme::defaultStroke;
    int fontSize = Theme::defaultFontSize;
} lastStyle;

} // namespace

RegionBar::RegionBar(Document *doc, Canvas *canvas, QWidget *parent)
    : QToolBar(parent), m_canvas(canvas), m_tools(new QActionGroup(this)),
      m_color(new QToolButton), m_size(new QSpinBox)
{
    setObjectName(QStringLiteral("regionBar"));
    setIconSize({Theme::iconSize, Theme::iconSize});
    setCursor(Qt::ArrowCursor);
    setAttribute(Qt::WA_NoMousePropagation); // a click between the buttons selects no new area
    setAutoFillBackground(qApp->styleSheet().isEmpty());

    for (const ToolInfo &info : toolInfos()) {
        if (info.tool == Tool::Crop)
            continue; // the area itself can be changed instead
        auto *action = new QAction(toolIcon(info.tool), info.name, m_tools);
        action->setCheckable(true);
        action->setShortcut(info.key);
        action->setToolTip(withShortcut(info.name, info.key));
        action->setData(int(info.tool));
        addAction(action);
    }
    connect(m_tools, &QActionGroup::triggered, this,
            [this](QAction *action) { selectTool(Tool(action->data().toInt())); });
    addSeparator();

    auto *colors = new QMenu(m_color);
    const auto values = Theme::annotationColors();
    const QStringList names = annotationColorNames();
    Q_ASSERT(names.size() == values.size());
    for (int i = 0; i < values.size(); ++i) {
        const QColor color = values.at(i);
        colors->addAction(colorIcon(color), names.at(i), this, [this, color] { setColor(color); });
    }
    m_color->setMenu(colors);
    m_color->setPopupMode(QToolButton::InstantPopup);
    m_color->setFocusPolicy(Qt::NoFocus);
    m_color->setToolTip(tr("Color"));
    m_color->setAccessibleName(m_color->toolTip());
    addWidget(m_color);
    m_size->setFocusPolicy(Qt::ClickFocus);
    m_size->setSuffix(QStringLiteral(" px"));
    m_size->installEventFilter(this);
    addWidget(m_size);
    addSeparator();

    QUndoStack *stack = doc->undoStack();
    const auto add = [this](const QString &text, Glyph glyph, const QList<QKeySequence> &keys, auto slot) {
        QAction *action = addAction(glyphIcon(glyph), text);
        action->setShortcuts(keys);
        action->setToolTip(withShortcut(text, keys.value(0)));
        connect(action, &QAction::triggered, this, slot);
        return action;
    };
    QAction *undo = add(tr("Undo"), Glyph::Undo, {QKeySequence(QKeySequence::Undo)}, [this, stack] {
        m_canvas->commitText();
        stack->undo();
    });
    QAction *redo = add(tr("Redo"), Glyph::Redo,
                        {QKeySequence(QKeySequence::Redo), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z)},
                        [this, stack] {
                            m_canvas->commitText();
                            stack->redo();
                        });
    undo->setEnabled(false);
    redo->setEnabled(false);
    connect(stack, &QUndoStack::canUndoChanged, undo, &QAction::setEnabled);
    connect(stack, &QUndoStack::canRedoChanged, redo, &QAction::setEnabled);
    addSeparator();

    add(tr("Open in ShotNote"), Glyph::Window, {QKeySequence(QKeySequence::Open)}, &RegionBar::editRequested);
    add(tr("Save as..."), Glyph::Save, {QKeySequence(QKeySequence::Save)}, &RegionBar::saveRequested);
    // Esc goes through the canvas first, which may have a drag or selection to drop.
    add(tr("Cancel"), Glyph::Close, {}, &RegionBar::cancelRequested)
        ->setToolTip(withShortcut(tr("Cancel"), Qt::Key_Escape));
    auto *copy = new QAction(glyphIcon(Glyph::Copy, Theme::onAccent), tr("Copy"), this);
    copy->setShortcut(QKeySequence::Copy);
    copy->setToolTip(withShortcut(tr("Copy and close"), Qt::Key_Return));
    connect(copy, &QAction::triggered, this, &RegionBar::copyRequested);
    addAction(copy);
    auto *button = qobject_cast<QToolButton *>(widgetForAction(copy));
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setStyleSheet(Theme::primaryButton());

    connect(m_canvas, &Canvas::selectionChanged, this, &RegionBar::showSize);
    connect(m_size, &QSpinBox::valueChanged, this, [this](int value) {
        (m_sizeIsText ? lastStyle.fontSize : lastStyle.stroke) = value;
        if (m_sizeIsText)
            m_canvas->setFontSize(value);
        else
            m_canvas->setStroke(value);
    });
    m_canvas->setStroke(lastStyle.stroke);
    m_canvas->setFontSize(lastStyle.fontSize);
    setColor(lastStyle.color);
    selectTool(Tool::Select);
}

void RegionBar::selectTool(Tool tool)
{
    for (QAction *action : m_tools->actions()) {
        if (action->data().toInt() == int(tool))
            action->setChecked(true);
    }
    m_canvas->setTool(tool);
    m_canvas->setFocus();
    showSize(nullptr);
}

void RegionBar::setColor(const QColor &color)
{
    lastStyle.color = color;
    m_canvas->setColor(color);
    m_color->setIcon(colorIcon(color));
}

void RegionBar::showSize(const Annotation *selected)
{
    const Tool kind = selected ? selected->kind : m_canvas->tool();
    m_sizeIsText = kind == Tool::Text || kind == Tool::Number;
    const QSignalBlocker blocker(m_size); // only shows the value
    m_size->setRange(m_sizeIsText ? Theme::minFontSize : 1, m_sizeIsText ? Theme::maxFontSize : Theme::maxStroke);
    if (selected)
        m_size->setValue(m_sizeIsText ? selected->fontSize : selected->width);
    else
        m_size->setValue(m_sizeIsText ? lastStyle.fontSize : lastStyle.stroke);
    m_size->setToolTip(m_sizeIsText ? tr("Text size") : tr("Thickness"));
    m_size->setAccessibleName(m_size->toolTip());
}

void RegionBar::changeSize(int steps)
{
    m_size->setValue(m_size->value() + steps);
}

bool RegionBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_size && (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
        const auto *key = static_cast<QKeyEvent *>(event);
        // The field would keep undo and redo for its own text.
        if (event->type() == QEvent::ShortcutOverride
            && (key->matches(QKeySequence::Undo) || key->matches(QKeySequence::Redo))) {
            event->ignore();
            return true;
        }
        // These finish typing a number, not the whole capture.
        if (event->type() == QEvent::KeyPress
            && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_Escape)) {
            m_canvas->setFocus();
            return true;
        }
    }
    return QToolBar::eventFilter(watched, event);
}
