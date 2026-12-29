#include "capture/portalcapture.h"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QUrl>
#include <QUuid>

void PortalCapture::start()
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
                                     {QStringLiteral("interactive"), false}};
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
    const QVariantMap results = qdbus_cast<QVariantMap>(args.value(1));
    const QString file = QUrl(results.value(QStringLiteral("uri")).toString()).toLocalFile();
    const QImage image(file);
    if (code != 0 || image.isNull()) {
        emit failed(tr("The screen could not be captured."));
        return;
    }
    QFile::remove(file); // a temporary picture the portal wrote for this request
    emit finished(image);
}
