#include "app/hotkeys.h"

#include <QCoreApplication>
#include <QSettings>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {

const char *const settingNames[Hotkeys::SlotCount] = {
    "shortcuts/area", "shortcuts/otherArea", "shortcuts/screen"};

#ifdef Q_OS_WIN
int hotkeyId(int slot)
{
    return slot + 1;
}

bool toNative(const QKeySequence &sequence, UINT *modifiers, UINT *virtualKey)
{
    const QKeyCombination combination = sequence[0];
    const Qt::KeyboardModifiers held = combination.keyboardModifiers();
    *modifiers = (held & Qt::ShiftModifier ? MOD_SHIFT : 0) | (held & Qt::ControlModifier ? MOD_CONTROL : 0)
        | (held & Qt::AltModifier ? MOD_ALT : 0) | (held & Qt::MetaModifier ? MOD_WIN : 0);
    const int key = combination.key();
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        *virtualKey = UINT(VK_F1 + key - Qt::Key_F1);
        return true;
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        *virtualKey = UINT((held & Qt::KeypadModifier ? VK_NUMPAD0 : '0') + key - Qt::Key_0);
        return true;
    }
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        *virtualKey = UINT(key); // same values as in ASCII
        return true;
    }
    static const struct { int key; UINT native; } named[] = {
        {Qt::Key_Print, VK_SNAPSHOT}, {Qt::Key_Pause, VK_PAUSE}, {Qt::Key_ScrollLock, VK_SCROLL},
        {Qt::Key_Insert, VK_INSERT}, {Qt::Key_Delete, VK_DELETE}, {Qt::Key_Home, VK_HOME},
        {Qt::Key_End, VK_END}, {Qt::Key_PageUp, VK_PRIOR}, {Qt::Key_PageDown, VK_NEXT},
        {Qt::Key_Left, VK_LEFT}, {Qt::Key_Right, VK_RIGHT}, {Qt::Key_Up, VK_UP},
        {Qt::Key_Down, VK_DOWN}, {Qt::Key_Space, VK_SPACE},
    };
    for (const auto &n : named) {
        if (n.key == key) {
            *virtualKey = n.native;
            return true;
        }
    }
    if (key > 0xFFFF || held & Qt::KeypadModifier)
        return false;
    // Other characters: where they are depends on the keyboard layout. Qt leaves out
    // the Shift that was needed to type them.
    const SHORT found = VkKeyScanW(WCHAR(key));
    if (found == -1 || HIBYTE(found) & ~1)
        return false;
    if (HIBYTE(found) & 1)
        *modifiers |= MOD_SHIFT;
    *virtualKey = LOBYTE(found);
    return true;
}
#endif

} // namespace

Hotkeys::Hotkeys(QObject *parent) : QObject(parent)
{
    qApp->installNativeEventFilter(this);
}

Hotkeys::~Hotkeys()
{
    for (int slot = 0; slot < SlotCount; ++slot)
        Hotkeys::unregisterKey(slot);
    if (qApp)
        qApp->removeNativeEventFilter(this);
}

Hotkeys::Keys Hotkeys::defaults()
{
    return {QKeySequence(Qt::Key_Print), QKeySequence(Qt::CTRL | Qt::Key_Print),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Print)};
}

Hotkeys::Keys Hotkeys::saved()
{
    Keys keys = defaults();
    const QSettings settings;
    for (int slot = 0; slot < SlotCount; ++slot) {
        const QVariant value = settings.value(QLatin1String(settingNames[slot]));
        if (!value.isValid())
            continue;
        const QKeySequence key(value.toString(), QKeySequence::PortableText);
        if (key.isEmpty() || isUsable(key)) // the file may have been edited by hand
            keys[slot] = key;
    }
    return keys;
}

void Hotkeys::save(const Keys &keys)
{
    QSettings settings;
    for (int slot = 0; slot < SlotCount; ++slot)
        settings.setValue(QLatin1String(settingNames[slot]), keys.value(slot).toString(QKeySequence::PortableText));
}

bool Hotkeys::isUsable(const QKeySequence &key)
{
    if (key.count() != 1)
        return false;
    const int code = key[0].key();
    const bool standsAlone = (code >= Qt::Key_F1 && code <= Qt::Key_F24) || code == Qt::Key_Print
        || code == Qt::Key_Pause || code == Qt::Key_ScrollLock;
    if (!standsAlone && !(key[0].keyboardModifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)))
        return false;
#ifdef Q_OS_WIN
    UINT modifiers = 0;
    UINT virtualKey = 0;
    return toNative(key, &modifiers, &virtualKey);
#else
    return true;
#endif
}

bool Hotkeys::isSupported() const
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

Hotkeys::Keys Hotkeys::apply(const Keys &keys)
{
    suspend();
    Keys taken;
    if (!isSupported())
        return taken;
    for (int slot = 0; slot < SlotCount; ++slot) {
        const QKeySequence key = keys.value(slot);
        if (!key.isEmpty() && !registerKey(slot, key))
            taken.append(key);
    }
    return taken;
}

void Hotkeys::suspend()
{
    for (int slot = 0; slot < SlotCount; ++slot)
        unregisterKey(slot);
}

bool Hotkeys::registerKey(int slot, const QKeySequence &key)
{
#ifdef Q_OS_WIN
    UINT modifiers = 0;
    UINT virtualKey = 0;
    return toNative(key, &modifiers, &virtualKey)
        && RegisterHotKey(nullptr, hotkeyId(slot), modifiers | MOD_NOREPEAT, virtualKey);
#else
    Q_UNUSED(slot)
    Q_UNUSED(key)
    return false;
#endif
}

void Hotkeys::unregisterKey(int slot)
{
#ifdef Q_OS_WIN
    UnregisterHotKey(nullptr, hotkeyId(slot));
#else
    Q_UNUSED(slot)
#endif
}

bool Hotkeys::nativeEventFilter(const QByteArray &type, void *message, qintptr *)
{
#ifdef Q_OS_WIN
    if (type != "windows_generic_MSG" && type != "windows_dispatcher_MSG")
        return false;
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message != WM_HOTKEY)
        return false;
    if (msg->wParam == WPARAM(hotkeyId(Region)) || msg->wParam == WPARAM(hotkeyId(OtherRegion)))
        emit regionRequested();
    else if (msg->wParam == WPARAM(hotkeyId(Screen)))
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
