#pragma once

#include <QAbstractNativeEventFilter>
#include <QKeySequence>
#include <QList>
#include <QObject>

// System-wide shortcuts, chosen by the user. Implemented on Windows and macOS; elsewhere
// the user binds "shotnote --region" in the desktop's own shortcut settings.
class Hotkeys : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    // One shortcut for each of these, in this order. An empty one is switched off.
    enum Slot { Region, OtherRegion, Screen, SlotCount };
    using Keys = QList<QKeySequence>;

    explicit Hotkeys(QObject *parent = nullptr);
    ~Hotkeys() override;

    static Keys defaults();
    static Keys saved();
    static void save(const Keys &keys);

    // False for keys that are needed for typing, such as a letter without Ctrl or Alt,
    // and for keys the system cannot register.
    static bool isUsable(const QKeySequence &key);

    virtual bool isSupported() const;
    // Replaces the active shortcuts. Returns those another program already holds.
    Keys apply(const Keys &keys);
    Keys registerAll() { return apply(saved()); }
    void suspend(); // so that the keys reach the settings window

    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;
    // Acts as if the shortcut of this slot was pressed.
    void activate(int slot);

signals:
    void regionRequested();
    void screenRequested();

protected:
    virtual bool registerKey(int slot, const QKeySequence &key);
    virtual void unregisterKey(int slot);

private:
    friend class HotkeyEvents; // macOS: passes the shortcuts on

    void *m_registered[SlotCount] = {}; // macOS: the EventHotKeyRef of each slot
    void *m_handler = nullptr;          // macOS: the EventHandlerRef that receives them
    quint32 m_instance = 0;             // macOS: tells the shortcuts of two objects apart
};
