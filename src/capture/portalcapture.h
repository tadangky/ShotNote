#pragma once

#include <QDBusMessage>
#include <QImage>
#include <QObject>

// One screenshot through xdg-desktop-portal, the only way in on Wayland. If the desktop
// refuses a silent picture, the user takes one with the desktop's own screenshot tool.
class PortalCapture : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    void start();

signals:
    void finished(const QImage &desktop);
    void chosen(const QImage &image); // taken by the user, maybe only a part of the desktop
    void failed(const QString &message); // empty when the user declined

private slots:
    void onResponse(const QDBusMessage &message);

private:
    void request();

    bool m_interactive = false;
};
