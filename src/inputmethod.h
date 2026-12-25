#pragma once

// Qt's own packages have no Fcitx plugin, so with QT_IM_MODULE=fcitx nothing but
// plain letters can be typed. Fcitx 5 also speaks the IBus protocol, and that
// plugin is there: this adds it as the second choice, reached through the portal
// because the direct way needs ibus-daemon.
// Works through environment variables: call it before creating QApplication.
// Returns whether the user has Fcitx.
bool addFcitxFallback();

// Qt chooses the input method once, when it starts. At login the app may be
// faster than Fcitx, so this waits for it, at most timeoutMs.
void waitForFcitx(int &argc, char **argv, int timeoutMs);
