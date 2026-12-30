#include "app/autostart.h"
#include "app/hotkeys.h"
#include "app/inputmethod.h"
#include "app/language.h"
#include "app/mainwindow.h"
#include "app/settingsdialog.h"
#include "capture/capturepreview.h"
#include "capture/regionselector.h"
#include "editor/canvas.h"
#include "editor/document.h"
#include "ui/theme.h"

#include <QAbstractButton>
#include <QAction>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QInputMethodEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProxyStyle>
#include <QPushButton>
#include <QScopeGuard>
#include <QSettings>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStyle>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTranslator>
#include <QWindow>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#ifdef HAS_PORTAL
#include "capture/portalcapture.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusObjectPath>
#endif

namespace {

QImage whiteImage(int w = 400, int h = 300)
{
    QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    return image;
}

void drag(QWidget *w, QPoint from, QPoint to)
{
    QTest::mousePress(w, Qt::LeftButton, {}, from);
    QTest::mouseMove(w, (from + to) / 2);
    QTest::mouseMove(w, to);
    QTest::mouseRelease(w, Qt::LeftButton, {}, to);
}

QAction *action(const QWidget &window, const char *text)
{
    for (QAction *a : window.findChildren<QAction *>()) {
        if (a->text() == QLatin1String(text))
            return a;
    }
    qFatal("no action named %s", text);
}

// Orders dialog buttons the way GNOME does, on any system.
class GnomeButtonStyle : public QProxyStyle
{
public:
    GnomeButtonStyle() : QProxyStyle(QStringLiteral("Fusion")) {}

    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
                  QStyleHintReturn *data) const override
    {
        return hint == SH_DialogButtonLayout ? int(QDialogButtonBox::GnomeLayout)
                                             : QProxyStyle::styleHint(hint, option, widget, data);
    }
};

class FakeCapturer : public ScreenCapturer
{
public:
    void capture() override
    {
        ++calls;
        if (!chosenImage.isNull())
            emit chosen(chosenImage);
        else if (image.isNull())
            emit failed(QString());
        else
            emit captured({{QGuiApplication::primaryScreen(), image}});
    }
    QImage image = whiteImage();
    QImage chosenImage; // as if picked in the desktop's own tool
    int calls = 0;
};

// Keeps the real shortcuts untouched.
class FakeHotkeys : public Hotkeys
{
public:
    bool isSupported() const override { return true; }
    Keys active = Keys(SlotCount);
    Keys heldByOthers;

protected:
    bool registerKey(int slot, const QKeySequence &key) override
    {
        if (heldByOthers.contains(key))
            return false;
        active[slot] = key;
        return true;
    }
    void unregisterKey(int slot) override { active[slot] = {}; }
};

#ifdef HAS_PORTAL
// Answers screenshot requests with the given codes, one after the other.
class FakePortal : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Screenshot")

public:
    QList<uint> codes;
    QString file;
    QList<bool> interactive; // what each request asked for

public slots:
    QDBusObjectPath Screenshot(const QString &, const QVariantMap &options)
    {
        interactive.append(options.value(QStringLiteral("interactive")).toBool());
        const QString sender = message().service().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
        const QString path = QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2")
                                 .arg(sender, options.value(QStringLiteral("handle_token")).toString());
        const uint code = codes.isEmpty() ? 2 : codes.takeFirst();
        QVariantMap results;
        if (code == 0)
            results.insert(QStringLiteral("uri"), QUrl::fromLocalFile(file).toString());
        QDBusMessage response = QDBusMessage::createSignal(
            path, QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"));
        response << code << results;
        connection().send(response);
        return QDBusObjectPath(path);
    }
};
#endif

CapturePreview *findPreview()
{
    for (QWidget *w : QApplication::topLevelWidgets()) {
        auto *preview = qobject_cast<CapturePreview *>(w);
        if (preview && preview->isVisible())
            return preview;
    }
    return nullptr;
}

QList<RegionOverlay *> visibleOverlays()
{
    QList<RegionOverlay *> found;
    for (QWidget *w : QApplication::topLevelWidgets()) {
        auto *overlay = qobject_cast<RegionOverlay *>(w);
        if (overlay && overlay->isVisible())
            found.append(overlay);
    }
    return found;
}

QString vietnameseFolder()
{
    return QFileInfo(QStringLiteral(VI_QM)).path();
}

} // namespace

class TestShotNote : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs); // tests must reach their buttons
        QApplication::setOrganizationName(QStringLiteral("shotnote-test"));
        QApplication::setApplicationName(QStringLiteral("shotnote-test"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
    }

    void drawsAndUndoes_data()
    {
        QTest::addColumn<Tool>("tool");
        QTest::newRow("arrow") << Tool::Arrow;
        QTest::newRow("line") << Tool::Line;
        QTest::newRow("rect") << Tool::Rect;
        QTest::newRow("ellipse") << Tool::Ellipse;
        QTest::newRow("pen") << Tool::Pen;
        QTest::newRow("highlighter") << Tool::Highlighter;
    }

    void drawsAndUndoes()
    {
        QFETCH(Tool, tool);
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        const QImage before = doc.render();
        canvas.setTool(tool);
        drag(&canvas, {50, 50}, {200, 150});
        QCOMPARE(doc.state().items.size(), 1);
        const QImage after = doc.render();
        QVERIFY(after != before);
        doc.undoStack()->undo();
        QCOMPARE(doc.render(), before);
        doc.undoStack()->redo();
        QCOMPARE(doc.render(), after);
    }

    void clickWithoutDragDrawsNothing()
    {
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Arrow);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {50, 50});
        QVERIFY(doc.state().items.isEmpty());
        QVERIFY(!doc.undoStack()->canUndo());
    }

    void writesAndEditsNote()
    {
        Document doc;
        Canvas canvas(&doc);
        canvas.show();
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Text);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {40, 40});
        auto *editor = canvas.findChild<QPlainTextEdit *>();
        QVERIFY(editor);
        editor->setPlainText(QStringLiteral("Ghi chú tiếng Việt"));
        QTest::keyClick(editor, Qt::Key_Return, Qt::ControlModifier);
        QVERIFY(!canvas.isEditingText());
        QCOMPARE(doc.state().items.size(), 1);
        QCOMPARE(doc.state().items.first().text, QStringLiteral("Ghi chú tiếng Việt"));
        QVERIFY(doc.render() != whiteImage());
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {45, 48});
        editor = canvas.findChild<QPlainTextEdit *>();
        QVERIFY(editor);
        QCOMPARE(editor->toPlainText(), QStringLiteral("Ghi chú tiếng Việt"));
        editor->clear();
        canvas.commitText();
        QVERIFY(doc.state().items.isEmpty()); // an emptied note is removed
        doc.undoStack()->undo();
        QCOMPARE(doc.state().items.size(), 1);
    }

    // IBus, Fcitx and the Windows and macOS input methods keep the current word
    // outside the document until it is finished.
    void keepsWordBeingComposed()
    {
        Document doc;
        Canvas canvas(&doc);
        canvas.show();
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Text);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {40, 40});
        auto *editor = canvas.findChild<QPlainTextEdit *>();
        QVERIFY(editor);
        const auto compose = [editor](const QString &word) {
            QInputMethodEvent event(word, {});
            QCoreApplication::sendEvent(editor, &event);
        };

        const QString words = QStringLiteral("tiếng Việt có dấu");
        compose(words);
        QVERIFY(editor->toPlainText().isEmpty());
        QVERIFY(editor->width() >= editor->fontMetrics().horizontalAdvance(words));
        canvas.commitText();
        QCOMPARE(doc.state().items.size(), 1);
        QCOMPARE(doc.state().items.first().text, words);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        // In the middle of a later line.
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {40, 150});
        editor = canvas.findChild<QPlainTextEdit *>();
        QVERIFY(editor);
        editor->setPlainText(QStringLiteral("một\nhai bốn"));
        QTextCursor cursor = editor->textCursor();
        cursor.setPosition(8);
        editor->setTextCursor(cursor);
        QInputMethodEvent event(QStringLiteral("ba "), {});
        QCoreApplication::sendEvent(editor, &event);
        canvas.commitText();
        QCOMPARE(doc.state().items.size(), 2);
        QCOMPARE(doc.state().items.last().text, QStringLiteral("một\nhai ba bốn"));
    }

    void fallsBackFromFcitxToIbus_data()
    {
        QTest::addColumn<QByteArray>("module");
        QTest::addColumn<QByteArray>("modules");
        QTest::addColumn<bool>("fcitx");
        QTest::addColumn<QByteArray>("wanted");
        QTest::newRow("fcitx5") << QByteArray("fcitx5") << QByteArray() << true << QByteArray("fcitx5;ibus");
        QTest::newRow("fcitx") << QByteArray("fcitx") << QByteArray() << true << QByteArray("fcitx;ibus");
        QTest::newRow("list") << QByteArray("ibus") << QByteArray("wayland;fcitx") << true
                              << QByteArray("wayland;fcitx;ibus");
        QTest::newRow("complete list") << QByteArray() << QByteArray("fcitx;ibus") << true
                                       << QByteArray("fcitx;ibus");
        QTest::newRow("ibus") << QByteArray("ibus") << QByteArray() << false << QByteArray();
        QTest::newRow("none") << QByteArray() << QByteArray() << false << QByteArray();
    }

    void fallsBackFromFcitxToIbus()
    {
        QFETCH(QByteArray, module);
        QFETCH(QByteArray, modules);
        QFETCH(bool, fcitx);
        QFETCH(QByteArray, wanted);
        const char *names[] = {"QT_IM_MODULE", "QT_IM_MODULES", "IBUS_USE_PORTAL"};
        QList<QByteArray> before;
        for (const char *name : names)
            before.append(qgetenv(name));
        const auto restore = qScopeGuard([&] {
            for (int i = 0; i < before.size(); ++i) {
                if (before[i].isEmpty())
                    qunsetenv(names[i]);
                else
                    qputenv(names[i], before[i]);
            }
        });
        qputenv("QT_IM_MODULE", module);
        qputenv("QT_IM_MODULES", modules);
        qunsetenv("IBUS_USE_PORTAL");
        QCOMPARE(addFcitxFallback(), fcitx);
        QCOMPARE(qgetenv("QT_IM_MODULES"), wanted);
        // Someone who chose IBus keeps the way it already works.
        QCOMPARE(qgetenv("IBUS_USE_PORTAL"), QByteArray(wanted != modules ? "1" : ""));
    }

    void movesResizesAndDeletes()
    {
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Rect);
        drag(&canvas, {50, 50}, {150, 100});
        canvas.setTool(Tool::Select);
        drag(&canvas, {50, 75}, {70, 95}); // the left edge
        const QRectF moved(70, 70, 100, 50);
        QCOMPARE(doc.state().items.first().points.boundingRect(), moved);
        drag(&canvas, {170, 120}, {200, 200}); // the bottom right corner
        QCOMPARE(doc.state().items.first().points.boundingRect(), QRectF(70, 70, 130, 130));
        QTest::keyClick(&canvas, Qt::Key_Delete);
        QVERIFY(doc.state().items.isEmpty());
        doc.undoStack()->undo();
        doc.undoStack()->undo();
        QCOMPARE(doc.state().items.first().points.boundingRect(), moved);
    }

    void repeatedStyleChangesAreOneUndoStep()
    {
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Line);
        drag(&canvas, {50, 50}, {150, 50});
        canvas.setTool(Tool::Select);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {100, 50});
        QVERIFY(canvas.selectedId());
        const int steps = doc.undoStack()->count();
        for (int width = 5; width < 10; ++width)
            canvas.setStroke(width);
        QCOMPARE(doc.undoStack()->count(), steps + 1);
        doc.undoStack()->undo();
        QCOMPARE(doc.state().items.first().width, 4);
    }

    void numbersAreCentered_data()
    {
        QTest::addColumn<int>("number");
        for (int number : {1, 4, 7, 10})
            QTest::addRow("%d", number) << number;
    }

    void numbersAreCentered()
    {
        QFETCH(int, number);
        Annotation a;
        a.kind = Tool::Number;
        a.points = {QPointF(150, 150)};
        a.color = Qt::red;
        a.fontSize = 100; // radius 80
        a.number = number;
        QImage image = whiteImage(300, 300);
        QPainter p(&image);
        a.paint(p, image);
        p.end();
        QRect ink; // the white digits; the ring around them is farther out
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (QLineF(x, y, 150, 150).length() < 72 && qGreen(image.pixel(x, y)) > 128)
                    ink |= QRect(x, y, 1, 1);
            }
        }
        const QPointF offset = QRectF(ink).center() - QPointF(150, 150);
        QVERIFY2(qAbs(offset.x()) <= 1.5 && qAbs(offset.y()) <= 1.5,
                 qPrintable(QStringLiteral("off by %1, %2").arg(offset.x()).arg(offset.y())));
    }

    void numbersCountUp()
    {
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Number);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {50, 50});
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {150, 50});
        QCOMPARE(doc.state().items.last().number, 2);
        doc.undoStack()->undo();
        QCOMPARE(doc.nextNumber(), 2);
    }

    void cropKeepsAnnotationsInPlace()
    {
        Document doc;
        Canvas canvas(&doc);
        doc.setImage(whiteImage());
        canvas.setTool(Tool::Rect);
        drag(&canvas, {100, 100}, {200, 200});
        const QImage before = doc.render();
        canvas.setTool(Tool::Crop);
        drag(&canvas, {80, 90}, {280, 240});
        QCOMPARE(doc.render(), before); // only selected so far
        QTest::keyClick(&canvas, Qt::Key_Return);
        QCOMPARE(doc.render(), before.copy(80, 90, 200, 150));
        QCOMPARE(canvas.toImage({0, 0}), QPointF(80, 90));
        doc.undoStack()->undo();
        QCOMPARE(doc.render(), before);
    }

    void cropAreaCanBeAdjusted()
    {
        Document doc;
        doc.setImage(whiteImage(400, 300));
        Canvas canvas(&doc);
        canvas.setTool(Tool::Crop);
        drag(&canvas, {100, 100}, {200, 200});
        QCOMPARE(canvas.cropArea(), QRect(100, 100, 100, 100));
        drag(&canvas, {200, 200}, {250, 220}); // corner
        QCOMPARE(canvas.cropArea(), QRect(100, 100, 150, 120));
        drag(&canvas, {100, 160}, {60, 10}); // left edge: only sideways
        QCOMPARE(canvas.cropArea(), QRect(60, 100, 190, 120));
        drag(&canvas, {150, 150}, {160, 170}); // inside: moves
        QCOMPARE(canvas.cropArea(), QRect(70, 120, 190, 120));
        drag(&canvas, {150, 150}, {900, -900}); // stays on the image
        QCOMPARE(canvas.cropArea(), QRect(210, 0, 190, 120));
        drag(&canvas, {210, 120}, {390, 900}); // corner, past the image edge
        QCOMPARE(canvas.cropArea(), QRect(390, 0, 10, 300));
    }

    void cropAreaCanBeDropped()
    {
        Document doc;
        doc.setImage(whiteImage(400, 300));
        Canvas canvas(&doc);
        canvas.setTool(Tool::Crop);
        QTest::keyClick(&canvas, Qt::Key_Return); // nothing chosen
        drag(&canvas, {100, 100}, {200, 200});
        QTest::keyClick(&canvas, Qt::Key_Escape);
        QVERIFY(canvas.cropArea().isEmpty());
        drag(&canvas, {100, 100}, {200, 200});
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, {300, 50}); // outside
        QVERIFY(canvas.cropArea().isEmpty());
        drag(&canvas, {100, 100}, {200, 200});
        QTest::mousePress(&canvas, Qt::LeftButton, {}, {150, 150});
        QTest::mouseMove(&canvas, {180, 180});
        QTest::keyClick(&canvas, Qt::Key_Escape); // only undoes the drag
        QTest::mouseRelease(&canvas, Qt::LeftButton, {}, {180, 180});
        QCOMPARE(canvas.cropArea(), QRect(100, 100, 100, 100));
        canvas.setTool(Tool::Arrow);
        QVERIFY(canvas.cropArea().isEmpty());
        QVERIFY(doc.undoStack()->isClean());

        canvas.setTool(Tool::Crop);
        drag(&canvas, {100, 100}, {200, 180});
        QTest::mouseDClick(&canvas, Qt::LeftButton, {}, {150, 150});
        QCOMPARE(doc.render().size(), QSize(100, 80));
    }

    void cropButtonsAppearWithAnArea()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        window.setImage(whiteImage(400, 300));
        auto *button = window.findChild<QToolButton *>(QStringLiteral("applyCrop"));
        QVERIFY(button && !button->isVisible());
        Canvas *c = window.canvas();
        c->setTool(Tool::Crop);
        const qreal z = c->zoom();
        drag(c, (QPointF(100, 100) * z).toPoint(), (QPointF(200, 200) * z).toPoint());
        QCoreApplication::processEvents();
        QVERIFY(button->isVisible());
        const QString dir = qEnvironmentVariable("SHOT_DIR");
        if (!dir.isEmpty())
            QVERIFY(window.grab().save(dir + QStringLiteral("/crop.png")));
        button->click();
        QTRY_VERIFY(!button->isVisible()); // after the bar is laid out again
        QCOMPARE(window.document()->render().size(), QSize(100, 100));
        QCOMPARE(c->tool(), Tool::Select);
    }

    void toolBarsCanBeMoved()
    {
        const QPalette old = QApplication::palette();
        const QString oldStyle = QApplication::style()->name();
        QApplication::setStyle(QStringLiteral("Fusion"));
        Theme::apply(false);
        const auto restore = qScopeGuard([&] {
            qApp->setStyleSheet({});
            QApplication::setStyle(oldStyle);
            QApplication::setPalette(old);
        });
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.resize(1000, 700);
        window.show();
        window.setImage(whiteImage(400, 300));
        const auto bars = window.findChildren<QToolBar *>();
        QCOMPARE(bars.size(), 3);
        for (QToolBar *bar : bars)
            QVERIFY2(bar->isMovable(), qPrintable(bar->objectName()));
        const QString dir = qEnvironmentVariable("SHOT_DIR");
        const struct { Qt::ToolBarArea area; const char *name; } places[] = {
            {Qt::RightToolBarArea, "right"}, {Qt::BottomToolBarArea, "bottom"},
            {Qt::TopToolBarArea, "top"}, {Qt::LeftToolBarArea, "left"}};
        for (QToolBar *bar : bars) {
            auto *more = bar->findChild<QToolButton *>(QStringLiteral("qt_toolbar_ext_button"));
            QVERIFY(more);
            const Qt::ToolBarArea home = window.toolBarArea(bar);
            QHash<Qt::Orientation, QImage> arrows;
            for (const auto &place : places) {
                window.addToolBar(place.area, bar);
                QCoreApplication::processEvents();
                const bool vertical = place.area == Qt::LeftToolBarArea || place.area == Qt::RightToolBarArea;
                QCOMPARE(bar->orientation(), vertical ? Qt::Vertical : Qt::Horizontal);
                const QImage arrow = more->icon().pixmap(24).toImage();
                if (!arrows.contains(bar->orientation()))
                    arrows.insert(bar->orientation(), arrow);
                QCOMPARE(arrow, arrows.value(bar->orientation()));
                if (!dir.isEmpty())
                    QVERIFY(window.grab().save(dir + QStringLiteral("/%1_%2.png")
                                                         .arg(bar->objectName(), QLatin1String(place.name))));
            }
            QVERIFY(arrows.value(Qt::Vertical) != arrows.value(Qt::Horizontal));
            window.addToolBar(home, bar);
        }
    }

    void toolBarsCanBeReset()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.resize(1000, 700);
        window.show();
        QCoreApplication::processEvents();
        const auto bars = window.findChildren<QToolBar *>();
        QList<QRect> before;
        for (QToolBar *bar : bars)
            before.append(bar->geometry());
        auto *capture = window.findChild<QToolBar *>(QStringLiteral("captureBar"));
        auto *style = window.findChild<QToolBar *>(QStringLiteral("styleBar"));
        auto *tools = window.findChild<QToolBar *>(QStringLiteral("toolBar"));
        window.addToolBar(Qt::RightToolBarArea, style);
        window.addToolBar(Qt::BottomToolBarArea, capture);
        tools->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint); // what dragging it out does
        tools->move(300, 300);
        tools->show();
        style->hide();
        QCoreApplication::processEvents();
        QVERIFY(tools->isFloating());
        action(window, "Reset toolbars")->trigger();
        for (int i = 0; i < bars.size(); ++i) {
            QTRY_VERIFY2(bars.at(i)->isVisible(), qPrintable(bars.at(i)->objectName()));
            QVERIFY(!bars.at(i)->isFloating());
            QTRY_COMPARE(bars.at(i)->geometry(), before.at(i));
        }
    }

    void originalImageCanBeRestored()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        QAction *restore = action(window, "Restore original image");
        QVERIFY(!restore->isEnabled());
        QImage image = whiteImage(400, 300);
        image.setPixelColor(5, 5, Qt::blue);
        window.setImage(image);
        QVERIFY(!restore->isEnabled());
        Document *doc = window.document();
        const QImage original = doc->render();
        Canvas *c = window.canvas();
        const qreal z = c->zoom();
        c->setTool(Tool::Arrow);
        drag(c, (QPointF(60, 60) * z).toPoint(), (QPointF(200, 160) * z).toPoint());
        DocumentState cropped = doc->state();
        cropped.crop = QRect(50, 50, 200, 200);
        doc->apply(cropped, QStringLiteral("crop"));
        const QImage edited = doc->render();
        QVERIFY(restore->isEnabled());
        restore->trigger();
        QCOMPARE(doc->render(), original);
        QVERIFY(!restore->isEnabled());
        doc->undoStack()->undo(); // one step brings everything back
        QCOMPARE(doc->render(), edited);
        QVERIFY(restore->isEnabled());

        c->setTool(Tool::Text); // an unfinished note is not lost either
        QTest::mouseClick(c, Qt::LeftButton, {}, QPoint(20, 20));
        c->findChild<QPlainTextEdit *>()->setPlainText(QStringLiteral("note"));
        restore->trigger();
        QCOMPARE(doc->render(), original);
        doc->undoStack()->undo();
        QCOMPARE(doc->state().items.size(), 2);
    }

    void pixelateRemovesDetail()
    {
        QImage stripes = whiteImage(120, 120);
        for (int x = 0; x < 120; x += 2) {
            for (int y = 0; y < 120; ++y)
                stripes.setPixelColor(x, y, Qt::black);
        }
        Document doc;
        doc.setImage(stripes);
        Annotation a;
        a.kind = Tool::Mosaic;
        a.width = 4;
        a.points = {QPointF(0, 0), QPointF(120, 120)};
        doc.add(a, QStringLiteral("mosaic"));
        const QImage out = doc.render();
        const int gray = qGray(out.pixel(60, 60));
        QVERIFY2(gray > 90 && gray < 170, qPrintable(QString::number(gray)));
        QCOMPARE(out.pixel(60, 60), out.pixel(61, 60));
    }

    void regionUsesDevicePixels()
    {
        const auto areaAfter = [](QPoint from, QPoint to) {
            RegionOverlay overlay({nullptr, whiteImage(800, 600)});
            overlay.resize(400, 300); // a screen at 200 %
            drag(&overlay, from, to);
            return overlay.document()->state().crop;
        };
        QCOMPARE(areaAfter({10, 20}, {109, 69}), QRect(20, 40, 200, 100));
        QCOMPARE(areaAfter({300, 200}, {900, 900}), QRect(600, 400, 200, 200)); // beyond the edge
        QCOMPARE(areaAfter({50, 50}, {50, 50}), QRect(0, 0, 800, 600)); // a click
    }

    void regionCanBeChanged()
    {
        RegionOverlay overlay({nullptr, whiteImage(800, 600)});
        overlay.resize(800, 600);
        overlay.show();
        drag(&overlay, {100, 100}, {299, 249});
        const auto area = [&] { return overlay.document()->state().crop; };
        QCOMPARE(area(), QRect(100, 100, 200, 150));
        QCOMPARE(overlay.canvas()->geometry(), area());

        // The canvas and handles move below the pointer, so positions are of the overlay.
        const auto dragAt = [&](QPoint from, QPoint to) {
            QWidget *target = overlay.childAt(from);
            QTest::mousePress(target, Qt::LeftButton, {}, target->mapFrom(&overlay, from));
            for (const QPoint &p : {(from + to) / 2, to})
                QTest::mouseMove(target, target->mapFrom(&overlay, p));
            QTest::mouseRelease(target, Qt::LeftButton, {}, target->mapFrom(&overlay, to));
        };
        dragAt({299, 249}, {339, 269}); // the lower right corner
        QCOMPARE(area(), QRect(100, 100, 240, 170));
        dragAt({200, 180}, {230, 200}); // the inside moves it
        QCOMPARE(area(), QRect(130, 120, 240, 170));
        dragAt({200, 180}, {-900, 180}); // never beyond the screen
        QCOMPARE(area(), QRect(0, 120, 240, 170));
        QCOMPARE(overlay.canvas()->geometry(), area());

        // Annotations stay where they are, and drawing does not move the area.
        overlay.canvas()->setTool(Tool::Rect);
        dragAt({50, 150}, {150, 250});
        QCOMPARE(area(), QRect(0, 120, 240, 170));
        const QRectF drawn = overlay.document()->state().items.first().bounds();
        overlay.canvas()->setTool(Tool::Select);
        dragAt({200, 200}, {240, 200});
        QCOMPARE(area().x(), 40);
        QCOMPARE(overlay.document()->state().items.first().bounds(), drawn);
        overlay.document()->undoStack()->undo();
        QCOMPARE(area().x(), 0);

        // A click outside starts again only while nothing has been drawn.
        QTest::mouseClick(&overlay, Qt::LeftButton, {}, {700, 50});
        QCOMPARE(area(), QRect(0, 120, 240, 170));
        overlay.document()->undoStack()->undo();
        drag(&overlay, {500, 100}, {599, 199});
        QCOMPARE(area(), QRect(500, 100, 100, 100));
    }

    void regionBarStaysOnScreen()
    {
        for (const QRect &r : {QRect(500, 100, 300, 200), QRect(0, 0, 60, 60), QRect(900, 400, 299, 299),
                               QRect(0, 0, 1199, 699)}) {
            RegionOverlay overlay({nullptr, whiteImage(1200, 700)});
            overlay.resize(1200, 700);
            overlay.show();
            drag(&overlay, r.topLeft(), r.bottomRight());
            const auto *bar = overlay.findChild<QToolBar *>();
            QVERIFY(bar && bar->isVisible());
            QVERIFY(overlay.rect().contains(bar->geometry()));
            QCOMPARE(bar->width(), bar->sizeHint().width()); // no button is hidden
            if (r.height() < 600)
                QVERIFY(!bar->geometry().intersects(overlay.canvas()->geometry()));
        }
    }

    void regionKeys()
    {
        RegionOverlay overlay({nullptr, whiteImage()});
        overlay.resize(400, 300);
        overlay.show();
        QSignalSpy copied(&overlay, &RegionOverlay::copyRequested);
        QSignalSpy cancelled(&overlay, &RegionOverlay::cancelled);
        drag(&overlay, {100, 100}, {199, 179});
        Canvas *canvas = overlay.canvas();
        canvas->setTool(Tool::Text);
        QTest::mouseClick(canvas, Qt::LeftButton, {}, {10, 10});
        auto *editor = canvas->findChild<QPlainTextEdit *>();
        QTest::keyClicks(editor, QStringLiteral("Hi"));
        QTest::keyClick(editor, Qt::Key_Return); // a new line, not a copy
        QCOMPARE(copied.count(), 0);
        QTest::keyClick(editor, Qt::Key_Escape); // finishes the note only
        QCOMPARE(cancelled.count(), 0);
        QCOMPARE(overlay.document()->state().items.size(), 1);
        QTest::keyClick(canvas, Qt::Key_Return);
        QCOMPARE(copied.count(), 1);
        const QImage image = copied.first().first().value<QImage>();
        QCOMPARE(image.size(), QSize(100, 80));
        QVERIFY(image != overlay.document()->image().copy(100, 100, 100, 80)); // with the note
        auto *size = overlay.findChild<QSpinBox *>();
        QTest::keyClick(size, Qt::Key_Return); // finishes the number only
        QCOMPARE(copied.count(), 1);
        QTest::keyClick(canvas, Qt::Key_Escape);
        QCOMPARE(cancelled.count(), 1);
    }

    void regionSelectorAnswersOnce()
    {
        auto *selector = new RegionSelector(this);
        QSignalSpy closed(selector, &RegionSelector::closed);
        selector->start({{QGuiApplication::primaryScreen(), whiteImage()},
                         {QGuiApplication::primaryScreen(), whiteImage()}});
        const auto overlays = visibleOverlays();
        QCOMPARE(overlays.size(), 2);
        drag(overlays.first(), {10, 10}, {60, 60});
        drag(overlays.last(), {10, 10}, {60, 60}); // only one screen at a time
        QVERIFY(overlays.first()->isEditing());
        QVERIFY(!overlays.last()->isEditing());
        QTest::keyClick(overlays.last(), Qt::Key_Escape);
        overlays.first()->close();
        QCOMPARE(closed.count(), 1);
        QVERIFY(visibleOverlays().isEmpty());
    }

    void areaIsCopiedWithoutOpeningTheWindow()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        QApplication::clipboard()->clear();
        window.capture(CaptureMode::Region);
        QTRY_COMPARE(visibleOverlays().size(), 1);
        RegionOverlay *overlay = visibleOverlays().first();
        drag(overlay, {20, 20}, {119, 69});
        QVERIFY(!window.isVisible());
        QVERIFY(QApplication::clipboard()->image().isNull()); // not before the user says so
        const QSize wanted = overlay->document()->state().crop.size();
        action(*overlay, "Copy")->trigger();
        QCOMPARE(finished.count(), 1);
        QVERIFY(visibleOverlays().isEmpty());
        QVERIFY(!window.isVisible());
        QVERIFY(!findPreview());
        QCOMPARE(QApplication::clipboard()->image().size(), wanted);
    }

    void areaOpensInTheWindowWithItsDrawing()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.capture(CaptureMode::Region);
        QTRY_COMPARE(visibleOverlays().size(), 1);
        RegionOverlay *overlay = visibleOverlays().first();
        drag(overlay, {40, 40}, {239, 189});
        overlay->canvas()->setTool(Tool::Rect);
        drag(overlay->canvas(), {20, 20}, {90, 80});
        const QImage expected = overlay->document()->render();
        action(*overlay, "Open in ShotNote")->trigger();
        QVERIFY(visibleOverlays().isEmpty());
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->render(), expected);
        QCOMPARE(window.document()->state().items.size(), 1); // still editable
        QVERIFY(window.isWindowModified());
    }

    void windowCapturesScreen()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        window.capture(CaptureMode::Screen);
        window.capture(CaptureMode::Screen); // ignored while one is running
        QVERIFY(!window.isVisible());
        QVERIFY(finished.wait());
        QCOMPARE(capturer.calls, 1);
        QVERIFY(window.isVisible()); // back, but with the picture only in the corner
        QVERIFY(window.document()->isEmpty());
        QCOMPARE(QApplication::clipboard()->image().size(), QSize(400, 300));
        QVERIFY(findPreview());
    }

    void previewOpensTheEditor()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer); // in the background
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        QApplication::clipboard()->clear();
        window.capture(CaptureMode::Screen);
        QVERIFY(finished.wait());
        QVERIFY(!window.isVisible());
        QCOMPARE(QApplication::clipboard()->image().size(), QSize(400, 300));
        QPointer<CapturePreview> preview = findPreview();
        QVERIFY(preview);
        QVERIFY(preview->testAttribute(Qt::WA_ShowWithoutActivating));
        QVERIFY(QGuiApplication::primaryScreen()->availableGeometry().contains(preview->geometry()));
        QTest::mouseClick(preview, Qt::LeftButton, {}, {5, 5});
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->image().size(), QSize(400, 300));
        QTRY_VERIFY(!preview);
    }

    void previewGoesAwayByItself()
    {
        QPointer<CapturePreview> preview = new CapturePreview(whiteImage(3000, 40), QStringLiteral("Copied"));
        preview->setTimeout(100);
        QSignalSpy clicked(preview, &CapturePreview::clicked);
#ifdef Q_OS_WIN
        const HWND focused = GetForegroundWindow();
#endif
        preview->showOn(QGuiApplication::primaryScreen());
#ifdef Q_OS_WIN
        if (QGuiApplication::platformName() == QLatin1String("windows")) {
            QVERIFY(QTest::qWaitForWindowExposed(preview));
            QCOMPARE(GetForegroundWindow(), focused); // the user can go on typing
        }
#endif
        QEnterEvent enter({5, 5}, {5, 5}, {5, 5});
        QApplication::sendEvent(preview, &enter);
        QTest::qWait(300);
        QVERIFY(preview); // the pointer is on it
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(preview, &leave);
        QTRY_VERIFY(!preview);
        QCOMPARE(clicked.count(), 0);
    }

    void previewIsNotInTheNextCapture()
    {
        class Capturer : public FakeCapturer
        {
        public:
            void capture() override
            {
                previewSeen |= findPreview() != nullptr;
                FakeCapturer::capture();
            }
            bool previewSeen = false;
        } capturer;
        MainWindow window(&capturer);
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        window.capture(CaptureMode::Screen);
        QVERIFY(finished.wait());
        QVERIFY(findPreview());
        window.capture(CaptureMode::Screen);
        QVERIFY(finished.wait());
        QVERIFY(!capturer.previewSeen);
    }

    void captureFromTheWindowOpensInIt()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        action(window, "Capture screen")->trigger();
        QVERIFY(finished.wait());
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->image().size(), QSize(400, 300));
        QCOMPARE(QApplication::clipboard()->image().size(), QSize(400, 300));
        QVERIFY(!findPreview());
    }

    void settingsChangeShortcuts()
    {
        const auto cleanUp = qScopeGuard([] { QSettings().clear(); });
        FakeHotkeys hotkeys;
        QCOMPARE(hotkeys.registerAll(), Hotkeys::Keys());
        QCOMPARE(hotkeys.active, Hotkeys::defaults());
        const QKeySequence wanted(Qt::CTRL | Qt::ALT | Qt::Key_S);
        const QKeySequence taken(Qt::CTRL | Qt::ALT | Qt::Key_T);
        hotkeys.heldByOthers = {taken};
        {
            SettingsDialog dialog(&hotkeys);
            dialog.show();
            QCOMPARE(hotkeys.active, Hotkeys::Keys(Hotkeys::SlotCount)); // free while choosing
            const auto edits = dialog.findChildren<QKeySequenceEdit *>();
            QCOMPARE(edits.size(), int(Hotkeys::SlotCount));
            const auto *error = dialog.findChild<QLabel *>(QStringLiteral("error"));
            const auto refuses = [&](const QKeySequence &key) {
                edits.first()->setKeySequence(key);
                dialog.accept();
                return dialog.isVisible() && error->isVisible();
            };
            QVERIFY(refuses(taken));
            QVERIFY(refuses(QKeySequence(Qt::Key_S))); // needed for typing
            QVERIFY(refuses(Hotkeys::defaults().at(Hotkeys::Screen))); // used twice
            QCOMPARE(Hotkeys::saved(), Hotkeys::defaults());
            edits.first()->clear();
            QTest::keyClick(edits.first(), Qt::Key_S, Qt::ControlModifier | Qt::AltModifier);
            edits.at(1)->clear();
            dialog.accept();
            QVERIFY(!dialog.isVisible());
        }
        const Hotkeys::Keys expected{wanted, {}, Hotkeys::defaults().at(Hotkeys::Screen)};
        QCOMPARE(hotkeys.active, expected);
        QCOMPARE(Hotkeys::saved(), expected);

        SettingsDialog cancelled(&hotkeys);
        cancelled.findChildren<QKeySequenceEdit *>().first()->clear();
        cancelled.reject();
        QCOMPARE(hotkeys.active, expected);
    }

    // A key that was already taken must not keep the user from saving the language.
    void settingsIgnoreOldConflicts()
    {
        const auto cleanUp = qScopeGuard([] { QSettings().clear(); });
        FakeHotkeys hotkeys;
        hotkeys.heldByOthers = {Hotkeys::defaults().first()};
        SettingsDialog dialog(&hotkeys);
        dialog.show();
        auto *language = dialog.findChild<QComboBox *>(QStringLiteral("language"));
        language->setCurrentIndex(language->findData(QStringLiteral("vi")));
        dialog.accept();
        QVERIFY(!dialog.isVisible());
        QCOMPARE(Language::saved(), QStringLiteral("vi"));
    }

    void languageChangesWhileRunning()
    {
        const auto cleanUp = qScopeGuard([] { Language::apply(QStringLiteral("en")); });
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        window.setImage(whiteImage());
        window.canvas()->setTool(Tool::Rect);
        drag(window.canvas(), {20, 20}, {120, 90});
        action(window, "Ellipse")->trigger();
        action(window, "Blue")->trigger();
        const auto stroke = [&] { return window.findChildren<QSpinBox *>().at(1); };
        stroke()->setValue(9);
        const QImage before = window.document()->render();
        const auto bars = window.findChildren<QToolBar *>().size();
        const auto actionNames = [&] {
            QStringList names;
            for (const QAction *a : window.findChildren<QAction *>()) {
                if (!a->text().isEmpty()) // Qt adds separators of its own
                    names.append(a->text() + QLatin1Char('/') + QLatin1String(a->parent()->metaObject()->className()));
            }
            names.sort();
            return names;
        };
        const QStringList actions = actionNames();

        Language::apply(QStringLiteral("vi"), vietnameseFolder());
        QTRY_COMPARE(window.menuBar()->actions().first()->text(), QStringLiteral("&Tệp"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(window.findChildren<QToolBar *>().size(), bars);
        QCOMPARE(window.document()->render(), before);
        QCOMPARE(window.canvas()->tool(), Tool::Ellipse);
        QCOMPARE(stroke()->value(), 9);
        QVERIFY(window.isWindowModified());

        Language::apply(QStringLiteral("en"));
        QTRY_COMPARE(window.menuBar()->actions().first()->text(), QStringLiteral("&File"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(actionNames(), actions); // nothing lost or left over
        QVERIFY(action(window, "Blue")->isChecked());
        QVERIFY(action(window, "Ellipse")->isChecked());
        window.document()->undoStack()->undo();
        QCOMPARE(window.document()->render(), whiteImage());
    }

    void declinedCaptureKeepsImage()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        window.setImage(whiteImage(50, 40));
        capturer.image = {};
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        window.capture(CaptureMode::Region);
        QVERIFY(finished.wait());
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->image().size(), QSize(50, 40));
    }

    void unsavedWorkDoesNotDelayCapture()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.setImage(whiteImage(50, 40));
        window.canvas()->setTool(Tool::Number);
        QTest::mouseClick(window.canvas(), Qt::LeftButton, {}, {10, 10});
        window.findChildren<QSpinBox *>().first()->setValue(5); // the delay is for the menus
        capturer.image = {}; // the user cancels
        window.capture(CaptureMode::Region);
        QVERIFY(!QApplication::activeModalWidget());
        QTRY_COMPARE_WITH_TIMEOUT(capturer.calls, 1, 500);
        QCOMPARE(window.document()->state().items.size(), 1); // nothing lost
    }

    void closingAsksToSave_data()
    {
        QTest::addColumn<QMessageBox::ButtonRole>("answer");
        QTest::addColumn<bool>("closes");
        QTest::newRow("cancel") << QMessageBox::RejectRole << false;
        QTest::newRow("discard") << QMessageBox::DestructiveRole << true;
        QTest::newRow("save, then cancel the file dialog") << QMessageBox::AcceptRole << false;
    }

    void closingAsksToSave()
    {
        QFETCH(QMessageBox::ButtonRole, answer);
        QFETCH(bool, closes);
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        window.setImage(whiteImage()); // no annotations
        int questions = 0;
        int fileDialogs = 0;
        QTimer user;
        connect(&user, &QTimer::timeout, this, [&] {
            QWidget *dialog = QApplication::activeModalWidget();
            if (auto *box = qobject_cast<QMessageBox *>(dialog)) {
                ++questions;
                for (QAbstractButton *button : box->buttons()) {
                    if (box->buttonRole(button) == answer)
                        button->click();
                }
            } else if (auto *files = qobject_cast<QFileDialog *>(dialog)) {
                ++fileDialogs;
                files->reject();
            }
        });
        user.start(20);
        QCOMPARE(window.close(), closes);
        QCOMPARE(questions, 1);
        QCOMPARE(fileDialogs, answer == QMessageBox::AcceptRole ? 1 : 0);
        QCOMPARE(window.isVisible(), !closes);
        QCOMPARE(window.document()->isEmpty(), closes);
        if (!closes)
            return;

        // Still there for the next capture, and nothing is left to ask about.
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        window.capture(CaptureMode::Screen);
        QVERIFY(finished.wait());
        QVERIFY(findPreview());
        QTest::mouseClick(findPreview(), Qt::LeftButton, {}, {5, 5});
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->image().size(), QSize(400, 300));
        QCOMPARE(questions, 1);
    }

    void buttonOrderIsTheSameEverywhere()
    {
        const QPalette old = QApplication::palette();
        const QString oldStyle = QApplication::style()->name();
        QApplication::setStyle(new GnomeButtonStyle);
        Theme::apply(false);
        const auto restore = qScopeGuard([&] {
            qApp->setStyleSheet({});
            QApplication::setStyle(oldStyle);
            QApplication::setPalette(old);
        });
        QMessageBox box;
        const auto *save = box.addButton(QStringLiteral("Save"), QMessageBox::AcceptRole);
        const auto *discard = box.addButton(QStringLiteral("Discard"), QMessageBox::DestructiveRole);
        const auto *cancel = box.addButton(QStringLiteral("Cancel"), QMessageBox::RejectRole);
        box.show();
        QCoreApplication::processEvents();
        QVERIFY(save->x() < discard->x());
        QVERIFY(discard->x() < cancel->x());
    }

    void closingAnEmptyWindowDoesNotAsk()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        QVERIFY(window.close());
        QVERIFY(!window.isVisible());
    }

    // Flashes the overlay on the real screen and prints how long it took.
    void overlayAppearsQuickly_data()
    {
        QTest::addColumn<bool>("windowOpen");
        QTest::newRow("in background") << false;
        QTest::newRow("window open") << true;
    }

    void overlayAppearsQuickly()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real desktop");
        QFETCH(bool, windowOpen);
        const auto findOverlay = []() -> RegionOverlay * {
            for (QWidget *w : QApplication::topLevelWidgets()) {
                auto *overlay = qobject_cast<RegionOverlay *>(w);
                if (overlay && overlay->isVisible() && overlay->windowHandle()->isExposed())
                    return overlay;
            }
            return nullptr;
        };
        ScreenCapturer capturer;
        MainWindow window(&capturer);
        if (windowOpen) {
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(300);
            window.setImage(whiteImage());
        }
        QSignalSpy finished(&window, &MainWindow::captureFinished);
        QElapsedTimer timer;
        timer.start();
        window.capture(CaptureMode::Region);
        QTRY_VERIFY_WITH_TIMEOUT(findOverlay(), 3000);
        qInfo("overlay after %lld ms", timer.elapsed());
        QTest::keyClick(findOverlay(), Qt::Key_Escape);
        QCOMPARE(finished.count(), 1);
        QCOMPARE(window.isVisible(), windowOpen);
        QTRY_VERIFY(!findOverlay());
    }

    void savesFiles()
    {
        QString error;
        const QString png = m_dir.filePath(QStringLiteral("ảnh.png"));
        QVERIFY(MainWindow::saveImage(whiteImage(), png, &error));
        QCOMPARE(QImage(png).size(), QSize(400, 300));
        QVERIFY(!MainWindow::saveImage(whiteImage(), m_dir.filePath(QStringLiteral("a.xyz")), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!QFile::exists(m_dir.filePath(QStringLiteral("a.xyz"))));
    }

    void undoShortcutWorksInNumberField()
    {
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.setImage(whiteImage());
        window.canvas()->setTool(Tool::Line);
        drag(window.canvas(), {50, 50}, {150, 50});
        QCOMPARE(window.document()->state().items.size(), 1);
        for (QSpinBox *box : window.findChildren<QSpinBox *>()) {
            if (!box->isEnabled())
                continue;
            box->setFocus();
            QTest::keyClick(box, Qt::Key_Z, Qt::ControlModifier);
            QCOMPARE(window.document()->state().items.size(), 0);
            QTest::keyClick(box, Qt::Key_Y, Qt::ControlModifier);
            QCOMPARE(window.document()->state().items.size(), 1);
        }
    }

    // Offscreen there is nothing to capture; run this one on a real desktop.
    void capturesRealScreen()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real screen");
        ScreenCapturer capturer;
        QSignalSpy captured(&capturer, &ScreenCapturer::captured);
        capturer.capture();
        QCOMPARE(captured.count(), 1);
        const auto shots = captured.first().first().value<QList<ScreenShot>>();
        QCOMPARE(shots.size(), QGuiApplication::screens().size());
        for (const ScreenShot &shot : shots) {
            const QSizeF expected = QSizeF(shot.screen->size()) * shot.screen->devicePixelRatio();
            QVERIFY(qAbs(shot.image.width() - expected.width()) <= 1);
            QVERIFY(qAbs(shot.image.height() - expected.height()) <= 1);
        }
    }

    void aboutShowsVersion()
    {
        QTranslator vi;
        QVERIFY(vi.load(QStringLiteral(VI_QM)));
        QApplication::installTranslator(&vi);
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        for (QAction *action : window.findChildren<QAction *>()) {
            if (action->menuRole() == QAction::AboutRole)
                action->trigger();
        }
        QPointer<QMessageBox> box = window.findChild<QMessageBox *>();
        QVERIFY(box && box->isVisible());
        QVERIFY(box->text().contains(QStringLiteral(APP_VERSION)));
        const QString dir = qEnvironmentVariable("SHOT_DIR");
        if (!dir.isEmpty())
            QVERIFY(box->grab().save(dir + QStringLiteral("/about.png")));
        QTest::keyClick(box, Qt::Key_Escape);
        QTRY_VERIFY(!box); // closed and deleted
    }

    // Set SHOT_DIR to look at the window, e.g. after changing icons or layout.
    void rendersWindow_data()
    {
        QTest::addColumn<bool>("dark");
        QTest::newRow("light") << false;
        QTest::newRow("dark") << true;
    }

    void rendersWindow()
    {
        QFETCH(bool, dark);
        QTranslator vi;
        QVERIFY(vi.load(QStringLiteral(VI_QM)));
        QApplication::installTranslator(&vi);
        const QPalette old = QApplication::palette();
        const QString oldStyle = QApplication::style()->name();
        QApplication::setStyle(QStringLiteral("Fusion"));
        Theme::apply(dark);
        const auto restore = qScopeGuard([&] {
            qApp->setStyleSheet({});
            QApplication::setStyle(oldStyle);
            QApplication::setPalette(old);
        });
        QCOMPARE(QApplication::palette().color(QPalette::Window).lightness() < 128, dark);
        FakeCapturer capturer;
        MainWindow window(&capturer);
        window.show();
        const QString dir = qEnvironmentVariable("SHOT_DIR");
        const QString suffix = QLatin1String(dark ? "dark" : "light");
        if (!dir.isEmpty())
            QVERIFY(window.grab().save(dir + QStringLiteral("/empty_%1.png").arg(suffix)));
        window.setImage(whiteImage(800, 500));
        Canvas *c = window.canvas();
        const qreal z = c->zoom();
        const auto at = [z](int x, int y) { return (QPointF(x, y) * z).toPoint(); };
        c->setTool(Tool::Arrow);
        drag(c, at(60, 60), at(250, 160));
        c->setTool(Tool::Ellipse);
        drag(c, at(260, 120), at(500, 260));
        c->setTool(Tool::Number);
        QTest::mouseClick(c, Qt::LeftButton, {}, at(560, 100));
        c->setTool(Tool::Text);
        QTest::mouseClick(c, Qt::LeftButton, {}, at(300, 320));
        c->findChild<QPlainTextEdit *>()->setPlainText(QStringLiteral("Ghi chú ở đây\ndòng thứ hai"));
        c->commitText();
        c->setTool(Tool::Highlighter);
        drag(c, at(300, 420), at(500, 420));
        QCOMPARE(window.document()->state().items.size(), 5);
        QTest::keyClick(c, Qt::Key_Escape);
        QCoreApplication::processEvents(); // lay out the status bar
        const QPixmap shot = window.grab();
        QVERIFY(!shot.isNull());
        if (!dir.isEmpty()) {
            QVERIFY(shot.save(dir + QStringLiteral("/window_%1.png").arg(suffix)));
            SettingsDialog settings(nullptr);
            FakeHotkeys hotkeys;
            SettingsDialog withKeys(&hotkeys);
            settings.show();
            withKeys.show();
            QCoreApplication::processEvents();
            QVERIFY(settings.grab().save(dir + QStringLiteral("/settings_nokeys_%1.png").arg(suffix)));
            QVERIFY(withKeys.grab().save(dir + QStringLiteral("/settings_%1.png").arg(suffix)));
            auto *preview = new CapturePreview(window.document()->render(),
                                               QCoreApplication::translate("MainWindow", "Copied. Click to edit."));
            preview->showOn(QGuiApplication::primaryScreen());
            QVERIFY(preview->grab().save(dir + QStringLiteral("/preview_%1.png").arg(suffix)));
            preview->close();
            RegionOverlay overlay({nullptr, window.document()->render()});
            overlay.resize(800, 500);
            QVERIFY(overlay.grab().save(dir + QStringLiteral("/overlay.png")));
            RegionOverlay editing({nullptr, whiteImage(1200, 700)});
            editing.resize(1200, 700);
            editing.show();
            drag(&editing, {200, 100}, {999, 499});
            editing.canvas()->setTool(Tool::Arrow);
            drag(editing.canvas(), {100, 100}, {300, 200});
            QCoreApplication::processEvents();
            QVERIFY(editing.grab().save(dir + QStringLiteral("/editing_%1.png").arg(suffix)));
            window.resize(480, 480);
            QTest::qWait(50); // lay out the bars
            QVERIFY(window.grab().save(dir + QStringLiteral("/narrow_%1.png").arg(suffix)));
        }
    }

    void autostartFiles()
    {
        const QString entry = Autostart::desktopEntry(QStringLiteral("/opt/my $app/50%/run"));
        QVERIFY2(entry.contains(QLatin1String("\nExec=\"/opt/my \\\\$app/50%%/run\" --tray\n")),
                 qPrintable(entry));
        const QString agent = Autostart::launchAgent(QStringLiteral("/Apps/A & B"));
        QVERIFY(agent.contains(QLatin1String("<string>/Apps/A &amp; B</string>")));
    }

    void autostartTogglesOnAndOff()
    {
#ifdef Q_OS_WIN
        // A key of our own: the real startup list stays untouched.
        const QString key = QStringLiteral("Software\\shotnote_test_%1")
                                .arg(QCoreApplication::applicationPid());
        const auto cleanup = qScopeGuard([&] {
            RegDeleteTreeW(HKEY_CURRENT_USER, reinterpret_cast<LPCWSTR>(key.utf16()));
        });
        const QString approvals = key + QStringLiteral("\\Approved");
        Autostart autostart(key + QStringLiteral("\\Run"), approvals);
#else
        Autostart autostart(m_dir.filePath(QStringLiteral("new/autostart")), {});
#endif
        QString error;
        QVERIFY(!autostart.isEnabled());
        QVERIFY(autostart.setEnabled(false, &error)); // nothing to remove is fine
        QVERIFY2(autostart.setEnabled(true, &error), qPrintable(error));
        QVERIFY(autostart.isEnabled());
#ifdef Q_OS_WIN
        const BYTE off[12] = {3}; // what Task Manager writes for "Disable"
        QCOMPARE(RegSetKeyValueW(HKEY_CURRENT_USER, reinterpret_cast<LPCWSTR>(approvals.utf16()),
                                 L"shotnote", REG_BINARY, off, sizeof(off)), ERROR_SUCCESS);
        QVERIFY(!autostart.isEnabled());
        QVERIFY(autostart.setEnabled(true, &error));
        QVERIFY(autostart.isEnabled());
#endif
        QVERIFY(autostart.setEnabled(false, &error));
        QVERIFY(!autostart.isEnabled());
    }

#ifdef Q_OS_WIN
    void hotkeyMessages()
    {
        Hotkeys hotkeys; // not registered: the real shortcuts stay untouched
        QSignalSpy region(&hotkeys, &Hotkeys::regionRequested);
        QSignalSpy screen(&hotkeys, &Hotkeys::screenRequested);
        MSG msg{};
        msg.message = WM_HOTKEY;
        msg.wParam = 1;
        QVERIFY(hotkeys.nativeEventFilter("windows_generic_MSG", &msg, nullptr));
        msg.wParam = 3;
        QVERIFY(hotkeys.nativeEventFilter("windows_generic_MSG", &msg, nullptr));
        QCOMPARE(region.count(), 1);
        QCOMPARE(screen.count(), 1);
        msg.wParam = 2; // the second shortcut for an area
        QVERIFY(hotkeys.nativeEventFilter("windows_generic_MSG", &msg, nullptr));
        QCOMPARE(region.count(), 2);
    }

    void hotkeyChoices()
    {
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::Key_Print)));
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::Key_F8)));
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_1)));
        QVERIFY(!Hotkeys::isUsable(QKeySequence(Qt::SHIFT | Qt::Key_A)));
        QVERIFY(!Hotkeys::isUsable(QKeySequence(Qt::CTRL | Qt::Key_VolumeUp)));
        QVERIFY(!Hotkeys::isUsable(QKeySequence(Qt::CTRL | Qt::Key_K, Qt::CTRL | Qt::Key_C)));
    }

    // Windows sends only the release of this key, and Qt drops it.
    void settingsRecordPrintScreen()
    {
        class Dialog : public SettingsDialog
        {
        public:
            using SettingsDialog::nativeEvent;
            using SettingsDialog::SettingsDialog;
        };
        FakeHotkeys hotkeys;
        Dialog dialog(&hotkeys);
        dialog.show();
        auto *edit = dialog.findChildren<QKeySequenceEdit *>().first();
        edit->clear();
        edit->setFocus();
        MSG msg{};
        msg.message = WM_KEYUP;
        msg.wParam = VK_SNAPSHOT;
        QVERIFY(dialog.nativeEvent("windows_generic_MSG", &msg, nullptr));
        QCOMPARE(edit->keySequence()[0].key(), Qt::Key_Print);
    }

    void registersChosenHotkeys()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real desktop");
        const QKeySequence key(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_F9);
        Hotkeys first;
        QCOMPARE(first.apply({key}), Hotkeys::Keys());
        QCOMPARE(first.apply({{}, key}), Hotkeys::Keys()); // the old one was released
        first.suspend();
        QVERIFY(RegisterHotKey(nullptr, 99, MOD_CONTROL | MOD_ALT | MOD_SHIFT, VK_F9));
        QCOMPARE(first.apply({key}), Hotkeys::Keys{key}); // held by someone else
        UnregisterHotKey(nullptr, 99);
    }

    // Holds the real keys for a moment. Close the app before running this one.
    void registersRealHotkeys()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real desktop");
        Hotkeys hotkeys;
        QCOMPARE(hotkeys.registerAll(), Hotkeys::Keys());
        QSignalSpy region(&hotkeys, &Hotkeys::regionRequested);
        PostThreadMessageW(GetCurrentThreadId(), WM_HOTKEY, 1, 0); // through the Qt event loop
        QTRY_COMPARE(region.count(), 1);
    }
#endif

#ifdef Q_OS_MACOS
    void hotkeyChoicesMac()
    {
        for (const QKeySequence &key : Hotkeys::defaults()) {
            if (!key.isEmpty())
                QVERIFY(Hotkeys::isUsable(key));
        }
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::Key_F8)));
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_At))); // Shift+2 as typed
        QVERIFY(Hotkeys::isUsable(QKeySequence(Qt::META | Qt::ALT | Qt::Key_S)));
        QVERIFY(!Hotkeys::isUsable(QKeySequence(Qt::Key_Print))); // no such key
        QVERIFY(!Hotkeys::isUsable(QKeySequence(Qt::SHIFT | Qt::Key_A)));
    }

    void hotkeysActivate()
    {
        Hotkeys hotkeys; // nothing registered
        QVERIFY(hotkeys.isSupported());
        QSignalSpy region(&hotkeys, &Hotkeys::regionRequested);
        QSignalSpy screen(&hotkeys, &Hotkeys::screenRequested);
        hotkeys.activate(Hotkeys::OtherRegion);
        hotkeys.activate(Hotkeys::Screen);
        QCOMPARE(region.count(), 1);
        QCOMPARE(screen.count(), 1);
    }

    void registersChosenHotkeysMac()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real desktop");
        const QKeySequence key(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_F9);
        Hotkeys first;
        QCOMPARE(first.apply({key}), Hotkeys::Keys());
        QCOMPARE(first.apply({{}, key}), Hotkeys::Keys()); // the old one was released
        Hotkeys second;
        QCOMPARE(second.apply({key}), Hotkeys::Keys{key}); // held by the first
        first.suspend();
        QCOMPARE(second.apply({key}), Hotkeys::Keys());
    }
#endif

    void opensPictureChosenInDesktopTool()
    {
        FakeCapturer capturer;
        capturer.image = {};
        FakeHotkeys hotkeys;
        MainWindow window(&capturer, &hotkeys);
        // The desktop's tool answers instead of the silent capture.
        capturer.chosenImage = whiteImage(120, 80);
        window.capture(CaptureMode::Region);
        QTRY_VERIFY(window.isVisible());
        QCOMPARE(window.findChild<Document *>()->image().size(), QSize(120, 80));
        for (const QWidget *w : QApplication::topLevelWidgets())
            QVERIFY(!qobject_cast<const RegionOverlay *>(w));
        window.capture(CaptureMode::Region); // ready for the next one
        QTRY_COMPARE(capturer.calls, 2);
    }

#ifdef HAS_PORTAL
    void portalFallsBackToDesktopTool_data()
    {
        QTest::addColumn<QList<uint>>("codes");
        QTest::addColumn<QList<bool>>("interactive");
        QTest::addColumn<QString>("result");
        QTest::addColumn<bool>("fileKept");
        QTest::newRow("allowed") << QList<uint>{0} << QList<bool>{false} << "finished" << false;
        QTest::newRow("declined") << QList<uint>{1} << QList<bool>{false} << "failed" << true;
        QTest::newRow("refused") << QList<uint>{2, 0} << QList<bool>{false, true} << "chosen" << true;
        QTest::newRow("refused, then closed") << QList<uint>{2, 2} << QList<bool>{false, true} << "failed" << true;
    }

    void portalFallsBackToDesktopTool()
    {
        if (!qEnvironmentVariableIsSet("SHOTNOTE_TEST_BUS"))
            QSKIP("needs a private D-Bus session, which ctest starts");
        QFETCH(QList<uint>, codes);
        QFETCH(QList<bool>, interactive);
        QFETCH(QString, result);
        QFETCH(bool, fileKept);

        FakePortal portal;
        portal.codes = codes;
        portal.file = m_dir.filePath(QStringLiteral("portal.png"));
        QVERIFY(whiteImage(50, 40).save(portal.file));
        const QString name = QStringLiteral("fakeportal");
        const auto cleanup = qScopeGuard([&] { QDBusConnection::disconnectFromBus(name); });
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, name);
        QVERIFY(bus.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), &portal,
                                   QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService(QStringLiteral("org.freedesktop.portal.Desktop")));

        PortalCapture capture;
        QSignalSpy finished(&capture, &PortalCapture::finished);
        QSignalSpy chosen(&capture, &PortalCapture::chosen);
        QSignalSpy failed(&capture, &PortalCapture::failed);
        capture.start();
        QTRY_COMPARE(finished.count() + chosen.count() + failed.count(), 1);
        QCOMPARE(finished.count(), result == QLatin1String("finished") ? 1 : 0);
        QCOMPARE(chosen.count(), result == QLatin1String("chosen") ? 1 : 0);
        if (!failed.isEmpty())
            QCOMPARE(failed.first().first().toString(), QString()); // the user's choice, no error
        QCOMPARE(portal.interactive, interactive);
        QCOMPARE(QFile::exists(portal.file), fileKept);
    }
#endif

private:
    QTemporaryDir m_dir;
};

QTEST_MAIN(TestShotNote)
#include "test_shotnote.moc"
