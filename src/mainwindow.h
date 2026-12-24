#pragma once

#include "annotation.h"
#include "autostart.h"
#include "screencapturer.h"

#include <QMainWindow>

class Canvas;
class Document;
class QActionGroup;
class QLabel;
class QScrollArea;
class QSpinBox;
class QSystemTrayIcon;

enum class CaptureMode { Region, Screen };

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ScreenCapturer *capturer, QWidget *parent = nullptr);

    Document *document() const { return m_doc; }
    Canvas *canvas() const { return m_canvas; }

    void showTrayIcon();
    // Starts at once; the shortcuts use this. Only our own window is waited for.
    void capture(CaptureMode mode, int delayMs = 0);
    void showWindow();
    void startHidden(); // minimized when there is no tray to open it from
    void setImage(const QImage &image);
    void quit(); // asks about unsaved annotations first
    void notify(const QString &message, int timeoutMs = 5000); // 0 keeps it visible

    // Writes the whole file or leaves an existing one untouched.
    static bool saveImage(const QImage &image, const QString &path, QString *error);

public slots:
    void copy();

signals:
    void captureFinished();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void createActions();
    void createStyleBar();
    void setAutostart(bool enabled);
    void showAbout();
    void selectTool(Tool tool);
    void setColor(const QColor &color);
    void updateStyleBar(const Annotation *selected);
    void updateActions();

    void captureFromMenu(CaptureMode mode);
    void onCaptured(const QList<ScreenShot> &shots);
    void endCapture(const QImage &image);

    bool confirmDiscard();
    bool save();
    void open();
    void paste();
    void zoomToFit();

    ScreenCapturer *m_capturer;
    Document *m_doc;
    Canvas *m_canvas;
    QScrollArea *m_scroll;
    QActionGroup *m_tools = nullptr;
    QActionGroup *m_colors = nullptr;
    QAction *m_customColor = nullptr;
    QAction *m_delete = nullptr;
    QAction *m_autostartAction = nullptr;
    QList<QAction *> m_imageActions; // need a loaded image
    QSpinBox *m_stroke = nullptr;
    QSpinBox *m_fontSize = nullptr;
    QSpinBox *m_delay = nullptr;
    QLabel *m_info = nullptr;
    QSystemTrayIcon *m_tray = nullptr;

    Autostart m_autostart;
    CaptureMode m_mode = CaptureMode::Region;
    bool m_capturing = false;
    bool m_wasVisible = false;
};
