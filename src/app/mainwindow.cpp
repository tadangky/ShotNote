#include "app/mainwindow.h"

#include "app/dock.h"
#include "app/hotkeys.h"
#include "app/language.h"
#include "app/permissions.h"
#include "app/settingsdialog.h"
#include "capture/capturepreview.h"
#include "capture/regionselector.h"
#include "editor/canvas.h"
#include "editor/document.h"
#include "editor/toolinfo.h"
#include "ui/icons.h"
#include "ui/theme.h"

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QKeyEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#endif

namespace {

constexpr int menuFadeMs = 250;
#ifdef Q_OS_WIN
constexpr int hideDelayMs = 50; // a few frames; the fade is switched off
#else
constexpr int hideDelayMs = 250; // time for the compositor to remove our window
#endif
constexpr int maxDelaySeconds = 30;
constexpr qreal zoomStep = 1.25;

void hideWithoutFade(QWidget *window)
{
#ifdef Q_OS_WIN
    const BOOL disabled = TRUE;
    DwmSetWindowAttribute(reinterpret_cast<HWND>(window->winId()),
                          DWMWA_TRANSITIONS_FORCEDISABLED, &disabled, sizeof(disabled));
#endif
    window->hide();
}

// Wayland lets an app neither choose a corner of the screen nor use the clipboard
// without a focused window.
bool canShowPreview()
{
    return !QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}

bool copyToClipboard(const QImage &image)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    clipboard->setImage(image);
    // Another program can block the clipboard on Windows. Not every platform can tell.
    return QGuiApplication::platformName() != QLatin1String("windows") || clipboard->ownsClipboard();
}

} // namespace

MainWindow::MainWindow(ScreenCapturer *capturer, Hotkeys *hotkeys, QWidget *parent)
    : QMainWindow(parent), m_capturer(capturer), m_hotkeys(hotkeys), m_doc(new Document(this)),
      m_canvas(new Canvas(m_doc)), m_scroll(new QScrollArea)
{
    setWindowTitle(QStringLiteral("ShotNote[*]"));
    m_scroll->setWidget(m_canvas);
    m_scroll->setAlignment(Qt::AlignCenter);
    m_scroll->setBackgroundRole(QPalette::Dark);
    m_scroll->setObjectName(QStringLiteral("canvasArea"));
    setCentralWidget(m_scroll);

    createActions();
    createStyleBar();
    styleToolBars();
    m_defaultLayout = saveState();
    m_info = new QLabel;
    statusBar()->setSizeGripEnabled(false);
    statusBar()->addPermanentWidget(m_info);

    connect(m_capturer, &ScreenCapturer::captured, this, &MainWindow::onCaptured);
    connect(m_capturer, &ScreenCapturer::chosen, this, [this](const QImage &image) {
        if (!m_capturing)
            return;
        m_capturing = false;
        openCapture(image);
    });
    connect(m_capturer, &ScreenCapturer::failed, this, [this](const QString &message) {
        endCapture({});
        if (!message.isEmpty()) {
            showWindow();
            if (!Permissions::screenRecordingAllowed()) {
                QMessageBox box(QMessageBox::Warning, tr("Capture failed"), message, QMessageBox::NoButton, this);
                QPushButton *open = box.addButton(tr("Open System Settings"), QMessageBox::AcceptRole);
                box.setEscapeButton(box.addButton(tr("Close"), QMessageBox::RejectRole));
                box.setDefaultButton(open);
                box.exec();
                if (box.clickedButton() == open)
                    Permissions::openScreenRecordingSettings();
            } else {
                QMessageBox::warning(this, tr("Capture failed"), message);
            }
        }
    });
    connect(m_canvas, &Canvas::toolChangeRequested, this, &MainWindow::selectTool);
    connect(m_canvas, &Canvas::selectionChanged, this, &MainWindow::updateStyleBar);
    connect(m_canvas, &Canvas::zoomChanged, this, &MainWindow::updateActions);
    connect(m_canvas, &Canvas::cropAreaChanged, this, &MainWindow::updateActions);
    connect(m_doc, &Document::changed, this, &MainWindow::updateActions);
    connect(m_doc->undoStack(), &QUndoStack::cleanChanged, this,
            [this](bool clean) { setWindowModified(!clean); });

    selectTool(Tool::Arrow);
    setColor(Theme::annotationColors().first());
    updateActions();
    resize(1000, 700);
}

MainWindow::~MainWindow()
{
    delete m_preview;
}

void MainWindow::styleToolBars()
{
    for (QToolBar *bar : findChildren<QToolBar *>()) {
        // Qt's own arrow for the hidden buttons is black, also on a dark bar.
        // Qt sets it again when the bar is moved to another side.
        if (auto *more = bar->findChild<QToolButton *>(QStringLiteral("qt_toolbar_ext_button"))) {
            const auto setArrow = [more](Qt::Orientation orientation) {
                more->setIcon(glyphIcon(orientation == Qt::Horizontal ? Glyph::MoreRight
                                                                      : Glyph::MoreDown));
            };
            connect(bar, &QToolBar::orientationChanged, more, setArrow);
            setArrow(bar->orientation());
        }
    }
}

// Builds the menus and bars again: their texts are set only when they are created.
void MainWindow::retranslate()
{
    m_canvas->commitText();
    const QByteArray layout = saveState();
    const Tool tool = m_canvas->tool();
    const QColor color = m_customColor->data().value<QColor>();
    const int stroke = m_stroke->value();
    const int fontSize = m_fontSize->value();
    const int delay = m_delay->value();

    setMenuBar(new QMenuBar); // deletes the old one
    qDeleteAll(findChildren<QToolBar *>());
    delete m_tools;
    delete m_colors;
    qDeleteAll(findChildren<QAction *>(Qt::FindDirectChildrenOnly));
    m_cropActions.clear();
    createActions();
    createStyleBar();
    styleToolBars();
    restoreState(layout);

    selectTool(tool); // also deselects, so the lines below change no annotation
    setColor(color);
    m_stroke->setValue(stroke);
    m_fontSize->setValue(fontSize);
    m_delay->setValue(delay);
    statusBar()->clearMessage();
    updateActions();
    m_canvas->update();
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslate();
    QMainWindow::changeEvent(event);
}

void MainWindow::showSettings()
{
    SettingsDialog dialog(m_hotkeys, this);
    const QString old = Language::saved();
    if (dialog.exec() == QDialog::Accepted && dialog.language() != old)
        Language::apply(dialog.language());
}

void MainWindow::createActions()
{
    const auto make = [this](const QString &text, Glyph glyph, const QKeySequence &key, auto slot) {
        auto *action = new QAction(glyphIcon(glyph), text, this);
        action->setShortcut(key);
        action->setToolTip(withShortcut(text, key));
        connect(action, &QAction::triggered, this, slot);
        return action;
    };
    QAction *region = make(tr("Capture area"), Glyph::Region, QKeySequence::New,
                           [this] { captureFromMenu(CaptureMode::Region); });
    QAction *screen = make(tr("Capture screen"), Glyph::Screen,
                           Qt::CTRL | Qt::SHIFT | Qt::Key_N, [this] { captureFromMenu(CaptureMode::Screen); });
    QAction *openAction = make(tr("Open image..."), Glyph::Open, QKeySequence::Open, [this] { open(); });
    QAction *saveAction = make(tr("Save as..."), Glyph::Save, QKeySequence::Save, [this] { save(); });
    QAction *copyAction = make(tr("Copy image"), Glyph::Copy, QKeySequence::Copy, [this] { copy(); });

    QUndoStack *stack = m_doc->undoStack();
    QAction *undo = make(tr("Undo"), Glyph::Undo, QKeySequence::Undo, [this, stack] {
        m_canvas->commitText();
        stack->undo();
    });
    QAction *redo = make(tr("Redo"), Glyph::Redo, QKeySequence::Redo, [this, stack] {
        m_canvas->commitText();
        stack->redo();
    });
    redo->setShortcuts({QKeySequence(QKeySequence::Redo), Qt::CTRL | Qt::SHIFT | Qt::Key_Z});
    undo->setEnabled(stack->canUndo());
    redo->setEnabled(stack->canRedo());
    connect(stack, &QUndoStack::canUndoChanged, undo, &QAction::setEnabled);
    connect(stack, &QUndoStack::canRedoChanged, redo, &QAction::setEnabled);
    const auto nameUndo = [undo](const QString &step) {
        undo->setText(step.isEmpty() ? tr("Undo") : tr("Undo: %1").arg(step));
    };
    const auto nameRedo = [redo](const QString &step) {
        redo->setText(step.isEmpty() ? tr("Redo") : tr("Redo: %1").arg(step));
    };
    connect(stack, &QUndoStack::undoTextChanged, undo, nameUndo);
    connect(stack, &QUndoStack::redoTextChanged, redo, nameRedo);
    nameUndo(stack->undoText()); // not empty when the language changes
    nameRedo(stack->redoText());

    auto *file = menuBar()->addMenu(tr("&File"));
    file->addActions({region, screen});
    file->addSeparator();
    file->addActions({openAction, saveAction});
    file->addSeparator();
    m_autostartAction = file->addAction(tr("Start with the computer"));
    m_autostartAction->setCheckable(true);
    connect(m_autostartAction, &QAction::triggered, this, &MainWindow::setAutostart);
    // Read every time: Task Manager or another copy of the app may change it.
    const auto refresh = [this] { m_autostartAction->setChecked(m_autostart.isEnabled()); };
    connect(file, &QMenu::aboutToShow, this, refresh);
    refresh();
    file->addAction(tr("Settings..."), QKeySequence(Qt::CTRL | Qt::Key_Comma), this, &MainWindow::showSettings)
        ->setMenuRole(QAction::PreferencesRole);
    file->addSeparator();
    QAction *quitAction = file->addAction(tr("Quit"), QKeySequence(Qt::CTRL | Qt::Key_Q),
                                          this, &MainWindow::quit);
    quitAction->setMenuRole(QAction::QuitRole);

    auto *edit = menuBar()->addMenu(tr("&Edit"));
    edit->addActions({undo, redo});
    edit->addSeparator();
    edit->addAction(copyAction);
    edit->addAction(tr("Paste image"), QKeySequence::Paste, this, &MainWindow::paste);
    m_delete = edit->addAction(tr("Delete annotation"), QKeySequence::Delete,
                               m_canvas, &Canvas::deleteSelected);
    edit->addSeparator();
    m_restore = edit->addAction(tr("Restore original image"), this, &MainWindow::restoreOriginal);

    auto *view = menuBar()->addMenu(tr("&View"));
    QAction *in = view->addAction(tr("Zoom in"), QKeySequence::ZoomIn, this,
                                  [this] { m_canvas->setZoom(m_canvas->zoom() * zoomStep); });
    QAction *out = view->addAction(tr("Zoom out"), QKeySequence::ZoomOut, this,
                                   [this] { m_canvas->setZoom(m_canvas->zoom() / zoomStep); });
    QAction *actual = view->addAction(tr("Actual size"), QKeySequence(Qt::CTRL | Qt::Key_0), this,
                                      [this] { m_canvas->setZoom(1 / devicePixelRatioF()); });
    QAction *fit = view->addAction(tr("Fit to window"), QKeySequence(Qt::CTRL | Qt::Key_9), this,
                                   &MainWindow::zoomToFit);
    m_imageActions = {saveAction, copyAction, in, out, actual, fit};
    view->addSeparator();
    view->addAction(tr("Reset toolbars"), this, &MainWindow::resetToolBars);

    auto *bar = addToolBar(tr("Capture"));
    bar->setObjectName(QStringLiteral("captureBar"));
    bar->setIconSize({Theme::iconSize, Theme::iconSize});
    bar->addActions({region, screen});
    m_delay = new QSpinBox;
    m_delay->setRange(0, maxDelaySeconds);
    m_delay->setSuffix(tr(" s"));
    m_delay->setSpecialValueText(tr("No delay"));
    m_delay->setToolTip(tr("Seconds to wait before capturing"));
    m_delay->setAccessibleName(m_delay->toolTip());
    // The size hint of some Windows styles cuts the first letter of "No delay".
    m_delay->setMinimumWidth(m_delay->sizeHint().width() + 2 * m_delay->fontMetrics().averageCharWidth());
    m_delay->installEventFilter(this);
    bar->addWidget(m_delay);
    bar->addSeparator();
    bar->addActions({openAction, saveAction, copyAction});
    bar->addSeparator();
    bar->addActions({undo, redo});

    auto *toolBar = new QToolBar(tr("Tools"));
    toolBar->setObjectName(QStringLiteral("toolBar"));
    toolBar->setIconSize({Theme::iconSize, Theme::iconSize});
    addToolBar(Qt::LeftToolBarArea, toolBar);
    auto *toolMenu = menuBar()->addMenu(tr("&Tools"));
    m_tools = new QActionGroup(this);
    for (const ToolInfo &t : toolInfos()) {
        auto *action = new QAction(toolIcon(t.tool), t.name, m_tools);
        action->setCheckable(true);
        action->setShortcut(t.key);
        action->setToolTip(withShortcut(t.name, t.key));
        action->setData(int(t.tool));
        toolBar->addAction(action);
        toolMenu->addAction(action);
    }
    connect(m_tools, &QActionGroup::triggered, this,
            [this](QAction *action) { selectTool(Tool(action->data().toInt())); });

    auto *help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("About ShotNote"), this, &MainWindow::showAbout)
        ->setMenuRole(QAction::AboutRole);
}

void MainWindow::createStyleBar()
{
    addToolBarBreak();
    auto *bar = addToolBar(tr("Style"));
    bar->setObjectName(QStringLiteral("styleBar"));
    bar->setIconSize({Theme::iconSize, Theme::iconSize});
    m_colors = new QActionGroup(this);
    m_colors->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
    const QStringList names = annotationColorNames();
    const auto colors = Theme::annotationColors();
    Q_ASSERT(names.size() == colors.size());
    for (int i = 0; i < colors.size(); ++i) {
        auto *action = new QAction(colorIcon(colors.at(i)), names.at(i), m_colors);
        action->setCheckable(true);
        action->setData(colors.at(i));
        bar->addAction(action);
    }
    connect(m_colors, &QActionGroup::triggered, this,
            [this](QAction *action) { setColor(action->data().value<QColor>()); });
    m_customColor = bar->addAction(tr("Other color..."), this, [this] {
        const QColor color = QColorDialog::getColor(m_customColor->data().value<QColor>(), this,
                                                    tr("Annotation color"));
        if (color.isValid())
            setColor(color);
    });
    bar->addSeparator();

    const auto spin = [this, bar](const QString &name, int min, int max, int value) {
        auto *box = new QSpinBox;
        box->setRange(min, max);
        box->setValue(value);
        box->setSuffix(QStringLiteral(" px"));
        box->setToolTip(name);
        box->setAccessibleName(name);
        box->installEventFilter(this);
        auto *label = new QLabel(name);
        label->setBuddy(box);
        label->setContentsMargins(6, 0, 4, 0);
        bar->addWidget(label);
        bar->addWidget(box);
        return box;
    };
    m_stroke = spin(tr("Thickness"), 1, Theme::maxStroke, Theme::defaultStroke);
    m_fontSize = spin(tr("Text size"), Theme::minFontSize, Theme::maxFontSize, Theme::defaultFontSize);
    connect(m_stroke, &QSpinBox::valueChanged, m_canvas, &Canvas::setStroke);
    connect(m_fontSize, &QSpinBox::valueChanged, m_canvas, &Canvas::setFontSize);

    m_cropActions.append(bar->addSeparator());
    auto *crop = new QToolButton;
    crop->setObjectName(QStringLiteral("applyCrop"));
    crop->setIcon(glyphIcon(Glyph::Crop, Theme::onAccent));
    crop->setText(tr("Crop"));
    crop->setToolTip(withShortcut(crop->text(), Qt::Key_Return));
    crop->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    crop->setStyleSheet(Theme::primaryButton());
    connect(crop, &QToolButton::clicked, m_canvas, &Canvas::applyCrop);
    m_cropActions.append(bar->addWidget(crop));
    auto *cancel = new QToolButton;
    cancel->setText(tr("Cancel"));
    cancel->setToolTip(withShortcut(cancel->text(), Qt::Key_Escape));
    connect(cancel, &QToolButton::clicked, m_canvas, &Canvas::cancelCrop);
    m_cropActions.append(bar->addWidget(cancel));
}

void MainWindow::selectTool(Tool tool)
{
    for (QAction *action : m_tools->actions()) {
        if (action->data().toInt() == int(tool))
            action->setChecked(true);
    }
    m_canvas->setTool(tool);
    if (tool == Tool::Crop)
        notify(tr("Drag over the area to keep, adjust it, then press Enter to crop."));
    updateStyleBar(nullptr);
}

void MainWindow::setColor(const QColor &color)
{
    m_canvas->setColor(color);
    for (QAction *action : m_colors->actions())
        action->setChecked(action->data().value<QColor>() == color);
    m_customColor->setIcon(customColorIcon(color));
    m_customColor->setData(color);
}

void MainWindow::updateStyleBar(const Annotation *selected)
{
    const Tool kind = selected ? selected->kind : m_canvas->tool();
    const bool isText = kind == Tool::Text || kind == Tool::Number;
    m_stroke->setEnabled(!isText);
    m_fontSize->setEnabled(isText || kind == Tool::Select);
    m_delete->setEnabled(selected);
}

void MainWindow::restoreOriginal()
{
    m_canvas->commitText(); // so that undo brings back an unfinished note too
    const bool cropped = m_doc->state().crop != m_doc->image().rect();
    m_doc->restoreOriginal(tr("Restore original image"));
    if (cropped)
        zoomToFit();
}

void MainWindow::resetToolBars()
{
    restoreState(m_defaultLayout);
    for (QToolBar *bar : findChildren<QToolBar *>())
        bar->show(); // the context menu of a bar can hide it
}

void MainWindow::updateActions()
{
    const bool loaded = !m_doc->isEmpty();
    for (QAction *action : std::as_const(m_imageActions))
        action->setEnabled(loaded);
    m_restore->setEnabled(loaded && !m_doc->isOriginal());
    const QRect cropArea = m_canvas->cropArea();
    for (QAction *action : std::as_const(m_cropActions))
        action->setVisible(!cropArea.isEmpty());
    const QSize size = cropArea.isEmpty() ? m_doc->state().crop.size() : cropArea.size();
    m_info->setText(loaded ? QStringLiteral("%1 × %2   %3%").arg(size.width()).arg(size.height())
                                 .arg(qRound(m_canvas->zoom() * devicePixelRatioF() * 100))
                           : QString());
}

void MainWindow::setAutostart(bool enabled)
{
    QString error;
    const bool ok = m_autostart.setEnabled(enabled, &error);
    m_autostartAction->setChecked(m_autostart.isEnabled());
    if (!ok)
        QMessageBox::warning(this, tr("Setting not saved"), error);
}

void MainWindow::showAbout()
{
    auto *box = new QMessageBox(this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowTitle(tr("About ShotNote"));
    box->setIconPixmap(appIcon().pixmap(64));
    box->setTextFormat(Qt::RichText);
    box->setText(QStringLiteral("<h3>ShotNote %1</h3><p>%2</p>")
                     .arg(QStringLiteral(APP_VERSION), tr("Take screenshots and annotate them.")));
    box->setInformativeText(
        QStringLiteral("<p>© 2026 tadangky. %1</p><p>%2</p>"
                       "<p><a href=\"https://github.com/tadangky/ShotNote\">%3</a></p>")
            .arg(tr("Released under the MIT License."),
                 tr("Uses Qt %1 under the LGPLv3.").arg(QLatin1String(qVersion())),
                 tr("Source code on GitHub")));
    box->addButton(tr("Close"), QMessageBox::RejectRole);
    box->open();
}

void MainWindow::notify(const QString &message, int timeoutMs)
{
    statusBar()->showMessage(message, timeoutMs);
}

void MainWindow::showWindow()
{
    if (m_capturing)
        return;
    Dock::setIconVisible(true); // before showing, so that the window can come to the front
    if (isMinimized())
        showNormal();
    else
        show();
    raise();
    activateWindow();
}

void MainWindow::captureFromMenu(CaptureMode mode)
{
    capture(mode, m_delay->value() * 1000 + menuFadeMs);
    m_openInWindow = true; // the user is already working here
}

void MainWindow::capture(CaptureMode mode, int delayMs)
{
    // A shortcut may arrive while a capture or a dialog is already open.
    if (m_capturing || QApplication::activeModalWidget())
        return;
    m_canvas->commitText();
    m_capturing = true;
    m_mode = mode;
    m_openInWindow = !canShowPreview();
    m_wasVisible = isVisible() && !isMinimized();
    m_wasActive = isActiveWindow();
    if (m_wasVisible)
        hideWithoutFade(this);
    if (m_preview) // or it would be in the next picture
        hideWithoutFade(m_preview);
    if (m_wasVisible || m_preview)
        delayMs = qMax(delayMs, hideDelayMs);
    delete m_preview;
    QTimer::singleShot(delayMs, m_capturer, &ScreenCapturer::capture);
}

void MainWindow::onCaptured(const QList<ScreenShot> &shots)
{
    if (!m_capturing)
        return;
    if (m_mode == CaptureMode::Screen) {
        endCapture(shotAtCursor(shots).image);
        return;
    }
    auto *selector = new RegionSelector(this);
    // Copied while the overlay is still open: Wayland needs a focused window for that.
    connect(selector, &RegionSelector::copyRequested, this,
            [selector](const QImage &image, RegionOverlay *overlay) {
                if (copyToClipboard(image))
                    selector->close();
                else
                    overlay->showMessage(tr("Not copied: another program is using the clipboard. Try again."));
            });
    connect(selector, &RegionSelector::saveRequested, this,
            [this, selector](const QImage &image, RegionOverlay *overlay) {
                if (!saveWithDialog(image, overlay).isEmpty())
                    selector->close();
            });
    connect(selector, &RegionSelector::editRequested, this,
            [this, selector](const QImage &image, const QList<Annotation> &items) {
                selector->close();
                openCapture(image, items);
            });
    connect(selector, &RegionSelector::closed, this, [this] { endCapture({}); });
    selector->start(shots);
}

void MainWindow::endCapture(const QImage &image)
{
    m_capturing = false;
    if (image.isNull()) {
        restoreWindow();
    } else if (!canShowPreview()) {
        openCapture(image);
    } else {
        const bool copied = copyToClipboard(image);
        if (m_openInWindow) {
            openCapture(image);
            if (copied)
                notify(tr("Image copied to the clipboard"));
        } else {
            restoreWindow();
            m_preview = new CapturePreview(image, copied ? tr("Copied. Click to edit.")
                                                         : tr("Not copied: another program is using the "
                                                              "clipboard. Click to open."));
            connect(m_preview, &CapturePreview::clicked, this,
                    [this](const QImage &picture) { openCapture(picture); });
            const QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
            m_preview->showOn(screen ? screen : QGuiApplication::primaryScreen());
        }
    }
    emit captureFinished();
}

void MainWindow::restoreWindow()
{
    if (!m_wasVisible)
        return;
    if (m_wasActive || m_openInWindow) {
        showWindow();
        return;
    }
    // Behind the program the user is working in, and without taking its focus.
    setAttribute(Qt::WA_ShowWithoutActivating);
    show();
    lower();
    setAttribute(Qt::WA_ShowWithoutActivating, false);
}

void MainWindow::openCapture(const QImage &image, const QList<Annotation> &items)
{
    showWindow();
    // Asked only now, so that a question never delays the capture itself.
    if (!confirmDiscard()) {
        Document unopened; // the overlay is gone, so keep what was drawn there
        unopened.setImage(image);
        for (const Annotation &item : items)
            unopened.add(item, {});
        if (copyToClipboard(unopened.render()))
            notify(tr("Image copied to the clipboard"));
        return;
    }
    setImage(image);
    for (const Annotation &item : items)
        m_doc->add(item, tr("Draw"));
}

void MainWindow::setImage(const QImage &image)
{
    m_doc->setImage(image);
    m_imageSaved = false;
    if (m_canvas->tool() == Tool::Crop || m_canvas->tool() == Tool::Select)
        selectTool(Tool::Arrow);
    zoomToFit();
    m_canvas->setFocus();
}

void MainWindow::zoomToFit()
{
    if (m_doc->isEmpty())
        return;
    const QSizeF room = m_scroll->maximumViewportSize();
    const QSizeF size = m_doc->state().crop.size();
    const qreal fit = qMin(room.width() / size.width(), room.height() / size.height());
    m_canvas->setZoom(qMin(fit, 1 / devicePixelRatioF()));
}

bool MainWindow::confirmDiscard()
{
    return m_doc->undoStack()->isClean()
        || askToSave(tr("Unsaved annotations"), tr("Save the annotated image first?"));
}

bool MainWindow::confirmClose()
{
    if (m_capturing || QApplication::activeModalWidget())
        return false;
    m_canvas->commitText();
    // Unlike a new capture, closing also asks about a picture without annotations.
    if (m_doc->isEmpty() || (m_imageSaved && m_doc->undoStack()->isClean()))
        return true;
    return askToSave(tr("Unsaved image"), tr("Save the image before closing?"));
}

bool MainWindow::askToSave(const QString &title, const QString &question)
{
    showWindow();
    QMessageBox box(QMessageBox::Question, title, question, QMessageBox::NoButton, this);
    QPushButton *saveButton = box.addButton(tr("Save"), QMessageBox::AcceptRole);
    QPushButton *discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
    box.setEscapeButton(box.addButton(tr("Cancel"), QMessageBox::RejectRole));
    box.setDefaultButton(saveButton);
    box.exec();
    if (box.clickedButton() == saveButton)
        return save();
    return box.clickedButton() == discard;
}

bool MainWindow::saveImage(const QImage &image, const QString &path, QString *error)
{
    QSaveFile file(path);
    const QByteArray format = QFileInfo(path).suffix().toLatin1();
    if (!file.open(QIODevice::WriteOnly)) {
        *error = file.errorString();
        return false;
    }
    if (!image.save(&file, format.constData(), format.toLower() == "png" ? -1 : 92)) {
        *error = tr("The image could not be written as \"%1\".").arg(QString::fromLatin1(format));
        return false;
    }
    if (!file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}

QString MainWindow::saveWithDialog(const QImage &image, QWidget *parent)
{
    QSettings settings;
    const QString dirKey = QStringLiteral("saveDir");
    QString dir = settings.value(dirKey).toString();
    if (dir.isEmpty() || !QDir(dir).exists())
        dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString name = QDateTime::currentDateTime().toString(
        QStringLiteral("'screenshot_'yyyyMMdd_HHmmss'.png'"));

    QFileDialog dialog(parent, tr("Save image"), dir, tr("PNG image (*.png);;JPEG image (*.jpg *.jpeg)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("png"));
    dialog.selectFile(name);
    connect(&dialog, &QFileDialog::filterSelected, &dialog, [&dialog](const QString &filter) {
        dialog.setDefaultSuffix(filter.contains(QLatin1String("*.jpg")) ? QStringLiteral("jpg")
                                                                        : QStringLiteral("png"));
    });
    if (dialog.exec() != QDialog::Accepted)
        return {};
    const QString path = dialog.selectedFiles().value(0);
    QString error;
    if (!saveImage(image, path, &error)) {
        QMessageBox::warning(parent, tr("Save failed"), error);
        return {};
    }
    settings.setValue(dirKey, QFileInfo(path).absolutePath());
    return path;
}

bool MainWindow::save()
{
    m_canvas->commitText();
    if (m_doc->isEmpty())
        return false;
    const QString path = saveWithDialog(m_doc->render(), this);
    if (path.isEmpty())
        return false;
    m_doc->undoStack()->setClean();
    m_imageSaved = true;
    notify(tr("Saved to %1").arg(QDir::toNativeSeparators(path)));
    return true;
}

void MainWindow::copy()
{
    m_canvas->commitText();
    if (m_doc->isEmpty())
        return;
    QApplication::clipboard()->setImage(m_doc->render());
    notify(tr("Image copied to the clipboard"));
}

void MainWindow::open()
{
    m_canvas->commitText();
    if (!confirmDiscard())
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open image"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        tr("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"));
    if (path.isEmpty())
        return;
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        QMessageBox::warning(this, tr("Open failed"), reader.errorString());
    } else {
        setImage(image);
        m_imageSaved = true;
    }
}

void MainWindow::paste()
{
    const QImage image = QApplication::clipboard()->image();
    if (image.isNull()) {
        notify(tr("The clipboard has no image"));
        return;
    }
    m_canvas->commitText();
    if (confirmDiscard())
        setImage(image);
}

void MainWindow::quit()
{
    if (confirmClose())
        QApplication::exit();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // A focused number field would keep undo and redo for its own text.
    if (event->type() == QEvent::ShortcutOverride && qobject_cast<QSpinBox *>(watched)) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->matches(QKeySequence::Undo) || key->matches(QKeySequence::Redo)) {
            event->ignore();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showEvent(QShowEvent *event)
{
    Dock::setIconVisible(true);
    QMainWindow::showEvent(event);
}

// Running in the background leaves no icon in the Dock. A capture hides the window
// only for a moment, so the icon stays then.
void MainWindow::hideEvent(QHideEvent *event)
{
    if (!m_capturing && !event->spontaneous())
        Dock::setIconVisible(false);
    QMainWindow::hideEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Only the window goes away: the app keeps running for the shortcuts.
    if (!confirmClose()) {
        event->ignore();
        return;
    }
    m_doc->setImage({});
    event->accept();
}
