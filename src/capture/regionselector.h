#pragma once

#include "capture/screencapturer.h"
#include "editor/annotation.h"

#include <QWidget>

#include <optional>

class Canvas;
class Document;
class RegionBar;

// Full-screen view of one frozen screen where the user drags a rectangle, then
// adjusts and annotates it in place.
class RegionOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit RegionOverlay(const ScreenShot &shot, QWidget *parent = nullptr);

    bool isEditing() const { return m_canvas != nullptr; }
    Document *document() const { return m_doc; } // the whole screen; its crop is the area
    Canvas *canvas() const { return m_canvas; }
    void lock(); // another screen is being edited
    void showMessage(const QString &message);

signals:
    void editingStarted();
    void copyRequested(const QImage &image);
    void saveRequested(const QImage &image);
    // The area without its annotations, and these relative to it.
    void editRequested(const QImage &image, const QList<Annotation> &items);
    void cancelled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QRect selection() const; // in widget pixels
    QRect toImage(const QRect &area) const;
    void startEditing(const QRect &area);
    void stopEditing(); // back to choosing an area
    void changeArea(int handle, QPoint moved); // handle -1 moves it
    void layoutEditing();
    QImage finishedImage();

    QImage m_image;
    std::optional<QPoint> m_start;
    QPoint m_end;
    bool m_locked = false;
    QString m_message;

    Document *m_doc = nullptr; // these exist while editing
    Canvas *m_canvas = nullptr;
    RegionBar *m_bar = nullptr;
    QList<QWidget *> m_handles;
    std::optional<QPoint> m_dragStart; // global, while the area is changed
    QRect m_dragArea; // in image pixels, before that
};

// Shows an overlay on every screen until close() is called or the user cancels.
// Then emits closed() once and deletes itself.
class RegionSelector : public QObject
{
    Q_OBJECT

public:
    explicit RegionSelector(QObject *parent = nullptr) : QObject(parent) {}
    ~RegionSelector() override;
    void start(const QList<ScreenShot> &shots);
    void close();

signals:
    void copyRequested(const QImage &image, RegionOverlay *overlay);
    void saveRequested(const QImage &image, RegionOverlay *overlay);
    void editRequested(const QImage &image, const QList<Annotation> &items);
    void closed();

private:
    QList<RegionOverlay *> m_overlays;
    bool m_done = false;
};
