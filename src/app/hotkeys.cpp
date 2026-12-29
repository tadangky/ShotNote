#include "app/hotkeys.h"

#include <QCoreApplication>
#include <QSettings>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#ifdef Q_OS_MACOS
#include <QAtomicInteger>

#include <Carbon/Carbon.h>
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

#ifdef Q_OS_MACOS
const OSType hotkeySignature = 'ShNt';

// Finds the key that types this character in the current keyboard layout,
// with Shift if it needs it.
bool findKeyCode(char32_t character, UInt32 *keyCode, bool *shift)
{
    TISInputSourceRef source = TISCopyCurrentKeyboardLayoutInputSource();
    CFDataRef data = source ? static_cast<CFDataRef>(
                                  TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData))
                            : nullptr;
    if (!data) { // an input method without its own layout
        if (source)
            CFRelease(source);
        source = TISCopyCurrentASCIICapableKeyboardLayoutInputSource();
        data = source ? static_cast<CFDataRef>(
                            TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData))
                      : nullptr;
    }
    bool found = false;
    if (data) {
        const auto *layout = reinterpret_cast<const UCKeyboardLayout *>(CFDataGetBytePtr(data));
        const QString wanted = QString::fromUcs4(&character, 1).toUpper();
        for (int withShift = 0; withShift < 2 && !found; ++withShift) {
            // Keypad keys come last, so the main keys win.
            for (UInt16 code = 0; code < 128 && !found; ++code) {
                UInt32 deadKeys = 0;
                UniChar text[4];
                UniCharCount length = 0;
                const UInt32 modifiers = withShift ? (shiftKey >> 8) & 0xFF : 0;
                if (UCKeyTranslate(layout, code, kUCKeyActionDisplay, modifiers, LMGetKbdType(),
                                   kUCKeyTranslateNoDeadKeysBit, &deadKeys, 4, &length, text) != noErr
                    || length != 1)
                    continue;
                if (QString(QChar(text[0])).toUpper() == wanted) {
                    *keyCode = code;
                    *shift = withShift;
                    found = true;
                }
            }
        }
    }
    if (source)
        CFRelease(source);
    return found;
}

// Qt calls Command "Control" and Control "Meta" on macOS.
bool toNative(const QKeySequence &sequence, UInt32 *modifiers, UInt32 *keyCode)
{
    const QKeyCombination combination = sequence[0];
    const Qt::KeyboardModifiers held = combination.keyboardModifiers();
    *modifiers = (held & Qt::ShiftModifier ? shiftKey : 0) | (held & Qt::ControlModifier ? cmdKey : 0)
        | (held & Qt::AltModifier ? optionKey : 0) | (held & Qt::MetaModifier ? controlKey : 0);
    const int key = combination.key();
    static const struct { int key; UInt32 native; } named[] = {
        {Qt::Key_F1, kVK_F1}, {Qt::Key_F2, kVK_F2}, {Qt::Key_F3, kVK_F3}, {Qt::Key_F4, kVK_F4},
        {Qt::Key_F5, kVK_F5}, {Qt::Key_F6, kVK_F6}, {Qt::Key_F7, kVK_F7}, {Qt::Key_F8, kVK_F8},
        {Qt::Key_F9, kVK_F9}, {Qt::Key_F10, kVK_F10}, {Qt::Key_F11, kVK_F11}, {Qt::Key_F12, kVK_F12},
        {Qt::Key_F13, kVK_F13}, {Qt::Key_F14, kVK_F14}, {Qt::Key_F15, kVK_F15}, {Qt::Key_F16, kVK_F16},
        {Qt::Key_F17, kVK_F17}, {Qt::Key_F18, kVK_F18}, {Qt::Key_F19, kVK_F19}, {Qt::Key_F20, kVK_F20},
        {Qt::Key_Home, kVK_Home}, {Qt::Key_End, kVK_End}, {Qt::Key_PageUp, kVK_PageUp},
        {Qt::Key_PageDown, kVK_PageDown}, {Qt::Key_Delete, kVK_ForwardDelete},
        {Qt::Key_Left, kVK_LeftArrow}, {Qt::Key_Right, kVK_RightArrow}, {Qt::Key_Up, kVK_UpArrow},
        {Qt::Key_Down, kVK_DownArrow}, {Qt::Key_Space, kVK_Space},
    };
    for (const auto &n : named) {
        if (n.key == key) {
            *keyCode = n.native;
            return true;
        }
    }
    if (key < 0x21 || key > 0x10FFFF || held & Qt::KeypadModifier)
        return false;
    // Qt may give the character that Shift typed, such as @ for Shift+2.
    bool shift = false;
    if (!findKeyCode(char32_t(key), keyCode, &shift))
        return false;
    if (shift)
        *modifiers |= shiftKey;
    return true;
}

#endif

} // namespace

#ifdef Q_OS_MACOS
class HotkeyEvents
{
public:
    static OSStatus pressed(EventHandlerCallRef, EventRef event, void *data)
    {
        EventHotKeyID id{};
        if (GetEventParameter(event, kEventParamDirectObject, typeEventHotKeyID, nullptr, sizeof id, nullptr,
                              &id) != noErr
            || id.signature != hotkeySignature)
            return eventNotHandledErr;
        auto *hotkeys = static_cast<Hotkeys *>(data);
        if (id.id >> 4 != hotkeys->m_instance)
            return eventNotHandledErr; // another Hotkeys object, which has its own handler
        // Later, so that a capture does not start inside the system's event handling.
        const int slot = int(id.id & 0xF);
        QMetaObject::invokeMethod(hotkeys, [hotkeys, slot] { hotkeys->activate(slot); }, Qt::QueuedConnection);
        return noErr;
    }
};
#endif

Hotkeys::Hotkeys(QObject *parent) : QObject(parent)
{
    qApp->installNativeEventFilter(this);
#ifdef Q_OS_MACOS
    static QAtomicInteger<quint32> instances;
    m_instance = ++instances;
    const EventTypeSpec pressed{kEventClassKeyboard, kEventHotKeyPressed};
    EventHandlerRef handler = nullptr;
    if (InstallApplicationEventHandler(&HotkeyEvents::pressed, 1, &pressed, this, &handler) == noErr)
        m_handler = handler;
#endif
}

Hotkeys::~Hotkeys()
{
    for (int slot = 0; slot < SlotCount; ++slot)
        Hotkeys::unregisterKey(slot);
#ifdef Q_OS_MACOS
    if (m_handler)
        RemoveEventHandler(static_cast<EventHandlerRef>(m_handler));
#endif
    if (qApp)
        qApp->removeNativeEventFilter(this);
}

Hotkeys::Keys Hotkeys::defaults()
{
#ifdef Q_OS_MACOS
    // A Mac has no Print Screen key, and macOS uses Command+Shift+3 to 6 itself.
    return {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_2), QKeySequence(),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_1)};
#else
    return {QKeySequence(Qt::Key_Print), QKeySequence(Qt::CTRL | Qt::Key_Print),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Print)};
#endif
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
#elif defined(Q_OS_MACOS)
    UInt32 modifiers = 0;
    UInt32 keyCode = 0;
    return toNative(key, &modifiers, &keyCode);
#else
    return true;
#endif
}

bool Hotkeys::isSupported() const
{
#ifdef Q_OS_WIN
    return true;
#elif defined(Q_OS_MACOS)
    return m_handler;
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
#elif defined(Q_OS_MACOS)
    UInt32 modifiers = 0;
    UInt32 keyCode = 0;
    if (!toNative(key, &modifiers, &keyCode))
        return false;
    const EventHotKeyID id{hotkeySignature, UInt32(m_instance << 4 | quint32(slot))};
    EventHotKeyRef registered = nullptr;
    if (RegisterEventHotKey(keyCode, modifiers, id, GetApplicationEventTarget(), 0, &registered) != noErr)
        return false;
    m_registered[slot] = registered;
    return true;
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
#elif defined(Q_OS_MACOS)
    if (m_registered[slot]) {
        UnregisterEventHotKey(static_cast<EventHotKeyRef>(m_registered[slot]));
        m_registered[slot] = nullptr;
    }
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
    const int slot = int(msg->wParam) - 1;
    if (slot < 0 || slot >= SlotCount || msg->wParam != WPARAM(hotkeyId(slot)))
        return false;
    activate(slot);
    return true;
#else
    Q_UNUSED(type)
    Q_UNUSED(message)
    return false;
#endif
}

void Hotkeys::activate(int slot)
{
    if (slot == Region || slot == OtherRegion)
        emit regionRequested();
    else if (slot == Screen)
        emit screenRequested();
}
