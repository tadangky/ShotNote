#include "autostart.h"
#include "canvas.h"
#include "document.h"
#include "hotkeys.h"
#include "inputmethod.h"
#include "mainwindow.h"
#include "regionselector.h"
#include "theme.h"

#include <QAbstractButton>
#include <QAction>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QInputMethodEvent>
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
        if (image.isNull())
            emit failed(QString());
        else
            emit captured({{QGuiApplication::primaryScreen(), image}});
    }
    QImage image = whiteImage();
    int calls = 0;
};

} // namespace

class TestShotNote : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs); // tests must reach their buttons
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
        RegionOverlay overlay({nullptr, whiteImage(800, 600)});
        overlay.resize(400, 300); // a screen at 200 %
        QSignalSpy selected(&overlay, &RegionOverlay::selected);
        drag(&overlay, {10, 20}, {109, 69});
        QCOMPARE(selected.takeFirst().first().value<QImage>().size(), QSize(200, 100));
        drag(&overlay, {300, 200}, {900, 900}); // beyond the edge
        QCOMPARE(selected.takeFirst().first().value<QImage>().size(), QSize(200, 200));
        QTest::mouseClick(&overlay, Qt::LeftButton, {}, {50, 50});
        QCOMPARE(selected.takeFirst().first().value<QImage>().size(), QSize(800, 600));
    }

    void regionSelectorAnswersOnce()
    {
        auto *selector = new RegionSelector(this);
        QSignalSpy selected(selector, &RegionSelector::selected);
        QSignalSpy cancelled(selector, &RegionSelector::cancelled);
        selector->start({{QGuiApplication::primaryScreen(), whiteImage()}});
        RegionOverlay *overlay = nullptr;
        for (QWidget *w : QApplication::topLevelWidgets()) {
            if (auto *o = qobject_cast<RegionOverlay *>(w))
                overlay = o;
        }
        QVERIFY(overlay);
        QTest::keyClick(overlay, Qt::Key_Escape);
        overlay->close();
        QCOMPARE(cancelled.count(), 1);
        QCOMPARE(selected.count(), 0);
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
        QVERIFY(window.isVisible());
        QCOMPARE(window.document()->render().size(), QSize(400, 300));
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
            RegionOverlay overlay({nullptr, window.document()->render()});
            overlay.resize(800, 500);
            QVERIFY(overlay.grab().save(dir + QStringLiteral("/overlay.png")));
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
        msg.wParam = 2;
        QVERIFY(hotkeys.nativeEventFilter("windows_generic_MSG", &msg, nullptr));
        QCOMPARE(region.count(), 1);
        QCOMPARE(screen.count(), 1);
        msg.wParam = 3; // Print Screen alone
        QVERIFY(hotkeys.nativeEventFilter("windows_generic_MSG", &msg, nullptr));
        QCOMPARE(region.count(), 2);
    }

    // Holds the real keys for a moment. Close the app before running this one.
    void registersRealHotkeys()
    {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QSKIP("needs a real desktop");
        Hotkeys hotkeys;
        QCOMPARE(hotkeys.registerAll(), QStringList());
        QSignalSpy region(&hotkeys, &Hotkeys::regionRequested);
        PostThreadMessageW(GetCurrentThreadId(), WM_HOTKEY, 3, 0); // through the Qt event loop
        QTRY_COMPARE(region.count(), 1);
    }
#endif

private:
    QTemporaryDir m_dir;
};

QTEST_MAIN(TestShotNote)
#include "test_shotnote.moc"
