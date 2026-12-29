#include "app/inputmethod.h"

#include <QByteArray>
#include <QByteArrayList>

#ifdef HAS_PORTAL
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QElapsedTimer>
#include <QThread>
#endif

bool addFcitxFallback()
{
    // Qt 6.7 and newer read the list first. Older ones ignore it.
    QByteArray modules = qgetenv("QT_IM_MODULES");
    if (modules.isEmpty())
        modules = qgetenv("QT_IM_MODULE");
    const QByteArrayList names = modules.toLower().split(';');
    if (!names.contains("fcitx") && !names.contains("fcitx5"))
        return false;
    if (!names.contains("ibus")) {
        qputenv("QT_IM_MODULES", modules + ";ibus");
        qputenv("IBUS_USE_PORTAL", "1");
    }
    return true;
}

void waitForFcitx(int &argc, char **argv, int timeoutMs)
{
#ifdef HAS_PORTAL
    const QCoreApplication app(argc, argv); // D-Bus needs one
    const QString name = QStringLiteral("shotnote-input-method");
    {
        const QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, name);
        QElapsedTimer timer;
        timer.start();
        while (bus.isConnected() && timer.elapsed() < timeoutMs
               && !bus.interface()->isServiceRegistered(QStringLiteral("org.freedesktop.portal.IBus")))
            QThread::msleep(100);
    }
    QDBusConnection::disconnectFromBus(name);
#else
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    Q_UNUSED(timeoutMs)
#endif
}
