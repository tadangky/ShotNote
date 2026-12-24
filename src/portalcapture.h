#pragma once

#include <QDBusMessage>
#include <QImage>
#include <QObject>

// One screenshot request to xdg-desktop-portal, the only way in on Wayland.
class PortalCapture : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    void start();

signals:
    void finished(const QImage &desktop);
    void failed(const QString &message);

private slots:
    void onResponse(const QDBusMessage &message);
};
