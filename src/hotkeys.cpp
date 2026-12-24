#include "hotkeys.h"

#include <QCoreApplication>

#ifdef Q_OS_WIN
#include <qt_windows.h>

namespace {
enum HotkeyId { RegionId = 1, ScreenId, PlainRegionId };

const struct { int id; UINT modifiers; const char *name; } keys[] = {
    {PlainRegionId, 0, "Print Screen"},
    {RegionId, MOD_CONTROL, "Ctrl+Print Screen"},
    {ScreenId, MOD_CONTROL | MOD_SHIFT, "Ctrl+Shift+Print Screen"},
};
} // namespace
#endif

Hotkeys::Hotkeys(QObject *parent) : QObject(parent)
{
    qApp->installNativeEventFilter(this);
}

Hotkeys::~Hotkeys()
{
#ifdef Q_OS_WIN
    for (const auto &key : keys)
        UnregisterHotKey(nullptr, key.id);
#endif
    if (qApp)
        qApp->removeNativeEventFilter(this);
}

QStringList Hotkeys::registerAll()
{
    QStringList taken;
#ifdef Q_OS_WIN
    for (const auto &key : keys) {
        if (!RegisterHotKey(nullptr, key.id, key.modifiers | MOD_NOREPEAT, VK_SNAPSHOT))
            taken.append(QLatin1String(key.name));
    }
#endif
    return taken;
}

bool Hotkeys::nativeEventFilter(const QByteArray &type, void *message, qintptr *)
{
#ifdef Q_OS_WIN
    if (type != "windows_generic_MSG" && type != "windows_dispatcher_MSG")
        return false;
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message != WM_HOTKEY)
        return false;
    if (msg->wParam == RegionId || msg->wParam == PlainRegionId)
        emit regionRequested();
    else if (msg->wParam == ScreenId)
        emit screenRequested();
    else
        return false;
    return true;
#else
    Q_UNUSED(type)
    Q_UNUSED(message)
    return false;
#endif
}
