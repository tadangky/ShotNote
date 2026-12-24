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

enum class CaptureMode { Region, Screen };

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ScreenCapturer *capturer, QWidget *parent = nullptr);

    Document *document() const { return m_doc; }
    Canvas *canvas() const { return m_canvas; }

    // Starts at once; the shortcuts use this. Only our own window is waited for.
    void capture(CaptureMode mode, int delayMs = 0);
    void showWindow();
    void setImage(const QImage &image);
    void quit(); // asks about an unsaved image first; closing only hides the window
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
    void restoreOriginal();
    void resetToolBars();

    void captureFromMenu(CaptureMode mode);
    void onCaptured(const QList<ScreenShot> &shots);
    void endCapture(const QImage &image);

    bool confirmDiscard(); // before another image replaces this one
    bool confirmClose();
    bool askToSave(const QString &title, const QString &question);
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
    QAction *m_restore = nullptr;
    QByteArray m_defaultLayout; // of the toolbars
    QList<QAction *> m_cropActions; // shown while an area to crop is chosen
    QAction *m_autostartAction = nullptr;
    QList<QAction *> m_imageActions; // need a loaded image
    QSpinBox *m_stroke = nullptr;
    QSpinBox *m_fontSize = nullptr;
    QSpinBox *m_delay = nullptr;
    QLabel *m_info = nullptr;

    Autostart m_autostart;
    CaptureMode m_mode = CaptureMode::Region;
    bool m_imageSaved = false; // opened from a file or saved to one
    bool m_capturing = false;
    bool m_wasVisible = false;
};
