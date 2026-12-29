#include "app/dock.h"
#include "app/hotkeys.h"
#include "app/inputmethod.h"
#include "app/language.h"
#include "app/mainwindow.h"
#include "ui/icons.h"
#include "ui/theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCryptographicHash>
#include <QDir>
#include <QLocalServer>
#include <QLocalSocket>

namespace {

constexpr int ipcTimeoutMs = 1000;
constexpr int fcitxTimeoutMs = 10000;

// One server per user, so accounts on the same machine do not collide.
QString serverName()
{
    const QByteArray home = QDir::homePath().toUtf8();
    return QLatin1String("shotnote-")
        + QString::fromLatin1(QCryptographicHash::hash(home, QCryptographicHash::Sha1).toHex().left(12));
}

bool sendToRunningInstance(const QByteArray &command)
{
    QLocalSocket socket;
    socket.connectToServer(serverName());
    if (!socket.waitForConnected(ipcTimeoutMs))
        return false;
    socket.write(command + '\n');
    socket.waitForBytesWritten(ipcTimeoutMs);
    socket.disconnectFromServer();
    return true;
}

void run(MainWindow &window, const QByteArray &command)
{
    if (command == "region")
        window.capture(CaptureMode::Region);
    else if (command == "screen")
        window.capture(CaptureMode::Screen);
    else if (command == "show")
        window.showWindow();
    else if (command == "quit")
        window.quit();
}

} // namespace

int main(int argc, char *argv[])
{
#ifdef Q_OS_LINUX
    // Only the start at login waits: it shows no window.
    const bool atLogin = argc > 1 && qstrcmp(argv[1], "--tray") == 0;
    if (addFcitxFallback() && atLogin)
        waitForFcitx(argc, argv, fcitxTimeoutMs);
#endif
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("shotnote"));
    QApplication::setApplicationName(QStringLiteral("shotnote"));
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    QApplication::setWindowIcon(appIcon());
    Theme::install();
    QApplication::setQuitOnLastWindowClosed(false); // keeps running without a window

    Language::apply(Language::saved());
    QApplication::setApplicationDisplayName(QStringLiteral("ShotNote"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption region(QStringLiteral("region"),
                                    QCoreApplication::translate("main", "Capture an area."));
    const QCommandLineOption screen(QStringLiteral("screen"),
                                    QCoreApplication::translate("main", "Capture the current screen."));
    const QCommandLineOption quit(QStringLiteral("quit"),
                                  QCoreApplication::translate("main", "Quit the running app."));
    // Named after a tray icon the app no longer has: existing login entries use it.
    const QCommandLineOption tray(QStringLiteral("tray"),
                                  QCoreApplication::translate("main", "Start in the background, without a window."));
    parser.addOptions({region, screen, quit, tray});
    parser.process(app);
    const QByteArray command = parser.isSet(quit) ? "quit"
        : parser.isSet(region) ? "region" : parser.isSet(screen) ? "screen"
        : parser.isSet(tray) ? "tray" : "show";

    if (sendToRunningInstance(command) || command == "quit")
        return 0;

    Dock::setIconVisible(false); // until the window opens
    ScreenCapturer capturer;
    Hotkeys hotkeys;
    MainWindow window(&capturer, &hotkeys);

    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(serverName()); // left over from a crash
    server.listen(serverName());
    QObject::connect(&server, &QLocalServer::newConnection, &window, [&] {
        QLocalSocket *socket = server.nextPendingConnection();
        QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        const auto read = [socket, &window] {
            if (socket->canReadLine())
                run(window, socket->readLine().trimmed());
        };
        QObject::connect(socket, &QLocalSocket::readyRead, &window, read);
        read();
    });

    QObject::connect(&hotkeys, &Hotkeys::regionRequested, &window,
                     [&] { window.capture(CaptureMode::Region); });
    QObject::connect(&hotkeys, &Hotkeys::screenRequested, &window,
                     [&] { window.capture(CaptureMode::Screen); });
    QStringList taken;
    for (const QKeySequence &key : hotkeys.registerAll())
        taken.append(key.toString(QKeySequence::NativeText));
    if (!taken.isEmpty()) {
#ifdef Q_OS_MACOS
        window.notify(QCoreApplication::translate(
                          "main", "Used by another program: %1. Choose other shortcuts in File > Settings.")
                          .arg(taken.join(QLatin1String(", "))), 0);
#else
        window.notify(QCoreApplication::translate(
                          "main", "Used by another program: %1. On Windows 11, check Settings > "
                                  "Accessibility > Keyboard > Print Screen.")
                          .arg(taken.join(QLatin1String(", "))), 0);
#endif
    }

    run(window, command);
    return QApplication::exec();
}
