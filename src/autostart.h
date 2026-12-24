#pragma once

#include <QString>

// Starts the app hidden in the tray when the user logs in. No admin rights:
// a Run entry on Windows, a launch agent on macOS, an autostart file on Linux.
class Autostart
{
public:
    Autostart();
    // Other places to write to, for tests. Windows: registry keys below
    // HKEY_CURRENT_USER. Elsewhere: the file to write; approvals is unused.
    Autostart(const QString &location, const QString &approvals);

    // True only when this copy of the app is the one that will start.
    bool isEnabled() const;
    bool setEnabled(bool enabled, QString *error);

    static QString desktopEntry(const QString &program);
    static QString launchAgent(const QString &program);

private:
    QString m_location;
    QString m_approvals; // where Task Manager stores "disabled"
};
