#include "capture/portalcapture.h"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QUrl>
#include <QUuid>

void PortalCapture::start()
{
    m_interactive = false;
    request();
}

void PortalCapture::request()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = QStringLiteral("org.freedesktop.portal.Desktop");
    const QString handle = QLatin1String("shotnote_")
        + QUuid::createUuid().toString(QUuid::Id128);

    // The reply path is predictable; subscribe first so the answer is not missed.
    const QString sender = bus.baseService().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
    const QString path = QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2")
                             .arg(sender, handle);
    bus.connect(service, path, QStringLiteral("org.freedesktop.portal.Request"),
                QStringLiteral("Response"), this, SLOT(onResponse(QDBusMessage)));

    QDBusMessage call = QDBusMessage::createMethodCall(
        service, QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Screenshot"), QStringLiteral("Screenshot"));
    call << QString() << QVariantMap{{QStringLiteral("handle_token"), handle},
                                     {QStringLiteral("interactive"), m_interactive}};
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (watcher->isError())
            emit failed(tr("The desktop portal refused the screenshot: %1")
                            .arg(watcher->error().message()));
    });
}

void PortalCapture::onResponse(const QDBusMessage &message)
{
    const QVariantList args = message.arguments();
    const uint code = args.value(0).toUInt();
    if (code == 1) { // the user declined
        emit failed(QString());
        return;
    }
    if (code != 0 && !m_interactive) {
        // GNOME asks for the permission only while the app has the focus, which a program
        // in the background never has. It also refuses after an earlier "Deny".
        m_interactive = true;
        request();
        return;
    }
    if (code != 0) { // GNOME answers like this when the user closes its tool
        emit failed(QString());
        return;
    }
    const QVariantMap results = qdbus_cast<QVariantMap>(args.value(1));
    const QString file = QUrl(results.value(QStringLiteral("uri")).toString()).toLocalFile();
    const QImage image(file);
    if (image.isNull()) {
        emit failed(tr("The screen could not be captured."));
        return;
    }
    if (m_interactive) { // the desktop saved this one for the user, so it stays
        emit chosen(image);
        return;
    }
    QFile::remove(file); // a temporary picture the portal wrote for this request
    emit finished(image);
}
