#pragma once

#include "screencapturer.h"

#include <QWidget>

#include <optional>

// Full-screen view of one frozen screen where the user drags a rectangle.
class RegionOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit RegionOverlay(const ScreenShot &shot, QWidget *parent = nullptr);

signals:
    void selected(const QImage &image);
    void cancelled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    QRect selection() const;
    QRect toImage(const QRect &area) const;

    QImage m_image;
    std::optional<QPoint> m_start;
    QPoint m_end;
};

// Shows an overlay on every screen. Emits one signal, then deletes itself.
class RegionSelector : public QObject
{
    Q_OBJECT

public:
    explicit RegionSelector(QObject *parent = nullptr) : QObject(parent) {}
    ~RegionSelector() override;
    void start(const QList<ScreenShot> &shots);

signals:
    void selected(const QImage &image);
    void cancelled();

private:
    bool finish();

    QList<RegionOverlay *> m_overlays;
    bool m_done = false;
};
