#include "capture/screencapturer.h"

#ifdef HAS_PORTAL
#include "capture/portalcapture.h"
#endif

#include <QCursor>
#include <QGuiApplication>
#include <QPixmap>

#ifdef Q_OS_MACOS
#include <CoreGraphics/CoreGraphics.h>
#endif

void ScreenCapturer::capture()
{
    if (QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
#ifdef HAS_PORTAL
        auto *portal = new PortalCapture(this);
        connect(portal, &PortalCapture::finished, this, [this, portal](const QImage &desktop) {
            portal->deleteLater();
            emit captured(splitDesktop(desktop));
        });
        connect(portal, &PortalCapture::chosen, this, [this, portal](const QImage &image) {
            portal->deleteLater();
            emit chosen(image);
        });
        connect(portal, &PortalCapture::failed, this, [this, portal](const QString &message) {
            portal->deleteLater();
            emit failed(message);
        });
        portal->start();
#else
        emit failed(tr("This build cannot capture the screen on Wayland."));
#endif
        return;
    }

#ifdef Q_OS_MACOS
    // Without the permission macOS returns a picture without any windows.
    if (!CGPreflightScreenCaptureAccess()) {
        CGRequestScreenCaptureAccess();
        emit failed(tr("Allow screen recording for this app in System Settings > Privacy & "
                       "Security, then restart the app."));
        return;
    }
#endif

    QList<ScreenShot> shots;
    const auto screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        const QImage image = screen->grabWindow(0).toImage();
        if (!image.isNull())
            shots.append({screen, image});
    }
    if (shots.isEmpty())
        emit failed(tr("The screen could not be captured."));
    else
        emit captured(shots);
}

QList<ScreenShot> splitDesktop(const QImage &desktop)
{
    QList<ScreenShot> shots;
    const auto screens = QGuiApplication::screens();
    if (desktop.isNull() || screens.isEmpty())
        return shots;
    const QRect all = screens.first()->virtualGeometry();
    const qreal sx = qreal(desktop.width()) / all.width();
    const qreal sy = qreal(desktop.height()) / all.height();
    for (QScreen *screen : screens) {
        const QRect g = screen->geometry().translated(-all.topLeft());
        const QRect part = QRectF(g.x() * sx, g.y() * sy, g.width() * sx, g.height() * sy)
                               .toRect().intersected(desktop.rect());
        if (!part.isEmpty())
            shots.append({screen, desktop.copy(part)});
    }
    return shots;
}

ScreenShot shotAtCursor(const QList<ScreenShot> &shots)
{
    const QScreen *current = QGuiApplication::screenAt(QCursor::pos());
    for (const ScreenShot &shot : shots) {
        if (shot.screen == current)
            return shot;
    }
    return shots.value(0);
}
