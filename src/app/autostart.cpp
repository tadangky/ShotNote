#include "app/autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {

QString programPath()
{
    // An AppImage runs from a mount that is gone after a restart.
    const QString appImage = qEnvironmentVariable("APPIMAGE");
    return appImage.isEmpty() ? QCoreApplication::applicationFilePath() : appImage;
}

#ifdef Q_OS_WIN
constexpr wchar_t valueName[] = L"shotnote";

const wchar_t *wide(const QString &s)
{
    return reinterpret_cast<const wchar_t *>(s.utf16());
}

QString command()
{
    return QStringLiteral("\"%1\" --tray").arg(QDir::toNativeSeparators(programPath()));
}
#else
QString fileContent()
{
#ifdef Q_OS_MACOS
    return Autostart::launchAgent(programPath());
#else
    return Autostart::desktopEntry(programPath());
#endif
}
#endif

} // namespace

Autostart::Autostart()
#if defined(Q_OS_WIN)
    : Autostart(QStringLiteral("Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                QStringLiteral("Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                               "StartupApproved\\Run"))
#elif defined(Q_OS_MACOS)
    : Autostart(QDir::homePath()
                    + QLatin1String("/Library/LaunchAgents/io.github.tadangky.shotnote.plist"), {})
#else
    : Autostart(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                    + QLatin1String("/autostart/shotnote.desktop"), {})
#endif
{
}

Autostart::Autostart(const QString &location, const QString &approvals)
    : m_location(location), m_approvals(approvals)
{
}

bool Autostart::isEnabled() const
{
#ifdef Q_OS_WIN
    wchar_t text[2048];
    DWORD size = sizeof(text);
    if (RegGetValueW(HKEY_CURRENT_USER, wide(m_location), valueName, RRF_RT_REG_SZ, nullptr, text,
                     &size) != ERROR_SUCCESS
        || QString::fromWCharArray(text).compare(command(), Qt::CaseInsensitive) != 0)
        return false;
    // Task Manager keeps the Run entry and marks it here; an odd first byte is "off".
    BYTE state[64];
    size = sizeof(state);
    return RegGetValueW(HKEY_CURRENT_USER, wide(m_approvals), valueName, RRF_RT_REG_BINARY, nullptr,
                        state, &size) != ERROR_SUCCESS
        || size == 0 || state[0] % 2 == 0;
#else
    QFile file(m_location);
    return file.open(QIODevice::ReadOnly) && QString::fromUtf8(file.readAll()) == fileContent();
#endif
}

bool Autostart::setEnabled(bool enabled, QString *error)
{
#ifdef Q_OS_WIN
    LSTATUS status;
    if (enabled) {
        const QString text = command();
        status = RegSetKeyValueW(HKEY_CURRENT_USER, wide(m_location), valueName, REG_SZ, wide(text),
                                 DWORD((text.size() + 1) * sizeof(wchar_t)));
    } else {
        status = RegDeleteKeyValueW(HKEY_CURRENT_USER, wide(m_location), valueName);
    }
    if (status == ERROR_SUCCESS || (!enabled && status == ERROR_FILE_NOT_FOUND))
        status = RegDeleteKeyValueW(HKEY_CURRENT_USER, wide(m_approvals), valueName);
    if (status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND)
        return true;
    *error = qt_error_string(int(status));
    return false;
#else
    if (!enabled) {
        QFile file(m_location);
        if (!file.exists() || file.remove())
            return true;
        *error = file.errorString();
        return false;
    }
    QDir().mkpath(QFileInfo(m_location).absolutePath());
    QSaveFile file(m_location);
    if (file.open(QIODevice::WriteOnly) && file.write(fileContent().toUtf8()) >= 0 && file.commit())
        return true;
    *error = file.errorString();
    return false;
#endif
}

QString Autostart::desktopEntry(const QString &program)
{
    // Quoting rules of the Desktop Entry specification: first the argument,
    // then the string value, where every backslash is doubled again.
    QString quoted;
    for (const QChar c : program) {
        if (QStringLiteral("\"`$\\").contains(c))
            quoted += QLatin1Char('\\');
        quoted += c;
        if (c == QLatin1Char('%'))
            quoted += c;
    }
    quoted.replace(QLatin1Char('\\'), QLatin1String("\\\\"));
    return QStringLiteral("[Desktop Entry]\nType=Application\nName=ShotNote\n"
                          "Exec=\"%1\" --tray\nTerminal=false\n").arg(quoted);
}

QString Autostart::launchAgent(const QString &program)
{
    return QStringLiteral(
               "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
               "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
               "<plist version=\"1.0\">\n<dict>\n"
               "    <key>Label</key>\n    <string>io.github.tadangky.shotnote</string>\n"
               "    <key>ProgramArguments</key>\n    <array>\n        <string>%1</string>\n"
               "        <string>--tray</string>\n    </array>\n"
               "    <key>RunAtLoad</key>\n    <true/>\n</dict>\n</plist>\n")
        .arg(program.toHtmlEscaped());
}
