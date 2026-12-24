#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QStringList>

// System-wide shortcuts. Implemented on Windows only; elsewhere the user binds
// "shotnote --region" in the desktop's own shortcut settings.
class Hotkeys : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    explicit Hotkeys(QObject *parent = nullptr);
    ~Hotkeys() override;

    // Print Screen and Ctrl+Print Screen select an area, Ctrl+Shift+Print Screen
    // takes the screen. Returns the keys another program already holds.
    QStringList registerAll();

    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;

signals:
    void regionRequested();
    void screenRequested();
};
