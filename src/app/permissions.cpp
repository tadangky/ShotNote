#include "app/permissions.h"

#include <QDesktopServices>
#include <QUrl>

#ifdef Q_OS_MACOS
#include <CoreGraphics/CoreGraphics.h>
#endif

namespace Permissions {

bool screenRecordingNeeded()
{
#ifdef Q_OS_MACOS
    return true;
#else
    return false;
#endif
}

bool screenRecordingAllowed()
{
#ifdef Q_OS_MACOS
    return CGPreflightScreenCaptureAccess();
#else
    return true;
#endif
}

bool openScreenRecordingSettings()
{
#ifdef Q_OS_MACOS
    return QDesktopServices::openUrl(QUrl(QStringLiteral(
        "x-apple.systempreferences:com.apple.preference.security?Privacy_ScreenCapture")));
#else
    return false;
#endif
}

} // namespace Permissions
