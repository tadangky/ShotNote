#pragma once

#include <QFrame>
#include <QImage>
#include <QTimer>

// Small picture of a new capture in the corner of the screen. It never takes the
// focus, so the user can go on typing or paste at once. Deletes itself when closed.
class CapturePreview : public QFrame
{
    Q_OBJECT

public:
    CapturePreview(const QImage &image, const QString &caption);

    void showOn(const QScreen *screen);
    void setTimeout(int ms) { m_timer.setInterval(ms); }

signals:
    void clicked(const QImage &image);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QImage m_image;
    QString m_caption;
    QTimer m_timer;
};
