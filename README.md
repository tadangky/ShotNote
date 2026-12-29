# ShotNote

**English** | [Tiếng Việt](README.vi.md)

A screenshot and annotation tool for Windows, macOS and Linux, written in C++17 with Qt 6 Widgets.
Press `Print Screen`, drag over an area, then mark it up with arrows, circles and notes.

![A screenshot marked up with an arrow, a circle, a note, numbers, a highlight and a pixelated email address](docs/images/editor.png)

## Features

- **Capture** an area or a whole screen, at once with a shortcut or after a delay.
- **Annotate on the spot**: a small toolbar appears next to the selected area, which you can still move and resize.
- **Annotate** with arrows, lines, rectangles, ellipses, pen, highlighter, text notes and numbered markers.
- **Pixelate** or **crop** parts of the image.
- **Undo and redo** every edit, including crops. Annotations stay editable: move, resize, recolor or delete them.
- **Save** as PNG or JPEG, **copy** to the clipboard, and **open** or **paste** existing images.
- **Runs in the background**, without a tray icon, and can start with the computer.
- **English and Vietnamese** interface, and shortcuts you can change.

![Selecting part of the screen, with its size in pixels and the tools to mark it up](docs/images/select-area.png)

## Platform status

| Platform | Status |
| --- | --- |
| Windows 10 | Built and tested |
| Windows 11 | Not tested yet |
| Linux, X11 | Built and tested on Ubuntu 24.04 (GNOME, NVIDIA, two screens) |
| Linux, Wayland | The window opens in a GNOME test session; capturing is not tested yet |
| macOS | Code is in place, but not built or tested yet |

On Linux, `scripts/app.sh package` currently leaves out Qt's Wayland platform plugin, so use that copy
on X11 only. The AppImage includes the plugin.

## Usage

| Task | How |
| --- | --- |
| Capture an area | `PrintScreen` or `Ctrl+PrintScreen` (Windows, from anywhere), `⌘⇧2` (macOS, from anywhere) or `Ctrl+N` |
| Capture the screen with the pointer | `Ctrl+Shift+PrintScreen` (Windows, from anywhere), `⌘⇧1` (macOS, from anywhere) or `Ctrl+Shift+N` |
| Settings: shortcuts and language | `Ctrl+,` |
| Undo / Redo | `Ctrl+Z` / `Ctrl+Y` or `Ctrl+Shift+Z` |
| Save / Copy / Paste image | `Ctrl+S` / `Ctrl+C` / `Ctrl+V` |
| Finish a note | `Ctrl+Enter`, `Esc`, or click outside it |
| Zoom | `Ctrl` + mouse wheel, `Ctrl+0` (actual size), `Ctrl+9` (fit to window) |

#### Capturing an area

After you drag over an area, it stays on the screen with a toolbar next to it.

| Task | How |
| --- | --- |
| Change the area | Drag its round handles to resize it, or its inside with the Select tool (`V`) to move it |
| Start again | Drag outside the area, as long as nothing is drawn |
| Draw | Choose a tool; the keys below work here too |
| Change thickness or text size | Turn the mouse wheel, or use the number field |
| Copy and close | The **Copy** button, `Enter` or `Ctrl+C` |
| Save to a file and close | `Ctrl+S` |
| Continue in the app's window | `Ctrl+O`; the annotations stay editable |
| Close without copying | `Esc` |

#### Capturing the whole screen

With the shortcut, the picture is copied at once: paste it with `Ctrl+V` in any program. A small copy appears in the
lower right corner of the screen for 6 seconds, or as long as the pointer is on it, without taking the focus. Click it to
open the picture in the app. If it is gone, open the app and press `Ctrl+V`. When started from the app's own window, the
picture opens there directly, and is copied as well.

On Linux with Wayland the picture of the whole screen opens in the app instead, without being copied, because Wayland
does not let a program in the background place a window or use the clipboard.

While selecting an area, click without dragging to take the whole screen, or press `Esc` to cancel.

| Key | Tool | Key | Tool |
| --- | --- | --- | --- |
| `V` | Select and move | `H` | Highlighter |
| `A` | Arrow | `T` | Text note |
| `L` | Line | `N` | Numbered marker |
| `R` | Rectangle | `M` | Pixelate |
| `E` | Ellipse | `C` | Select and crop |
| `P` | Pen | | |

Hold `Shift` while drawing for circles, squares and 45° lines.

To crop, press `C` and drag over the area to keep. Drag its handles to resize it or its inside to move it, then
press `Enter`, double-click it or use the **Crop** button. `Esc` drops the area. Until you crop, saving and
copying still use the whole image.

To start over, use Edit > Restore original image. It removes all annotations and crops in one step, and `Ctrl+Z`
brings them back.

Drag a toolbar by its dotted handle to move it to another side of the window or let it float. View > Reset
toolbars puts them all back, including hidden ones. The positions are not saved when the app quits.

Closing the window asks whether to save an unsaved image, then leaves the app running in the background, ready
for the shortcuts. There is no tray icon: start the app again to open the window. To stop the app, use
File > Quit (`Ctrl+Q`) or run `shotnote --quit`.

> **Sensitive data:** pixelating averages whole blocks, so the original pixels are not in the exported
> image, but large text can still be guessed. Crop out passwords and similar data instead.

### Shortcuts and language

File > Settings (`Ctrl+,`) changes the language at once, without a restart. On Windows and macOS it also changes the
shortcuts that work from anywhere: click a field and press the new keys, or clear it to switch that shortcut off.
Letters, digits and similar keys need `Ctrl`, `Alt` or the Windows key; on macOS `⌘`, `⌥` or `⌃`. A shortcut that
another program holds is refused. On macOS, avoid `⌘⇧3` to `⌘⇧6`: the system's own screenshot tool keeps them.
On macOS the Ctrl shortcuts in this README use `⌘` instead.
**Default shortcuts** brings back the ones listed above.

### Print Screen on Windows

This applies while `PrintScreen` is one of the shortcuts in the settings.

The key works while the app is running, including in the background. During that time
`PrintScreen` no longer copies the screen to the clipboard; `Alt+PrintScreen` is unchanged. If Windows opens
its own snipping tool instead, turn off its Print Screen option in Settings > Accessibility > Keyboard
(Windows 10: Settings > Ease of Access > Keyboard), then restart the app.

### Shortcuts on Linux

The app registers global shortcuts on Windows and macOS only. On Linux, bind a key to one of these commands in the
system settings. If the app is already running, the command is passed to it.

```sh
shotnote --region   # select an area
shotnote --screen   # take the screen with the pointer
```

On Linux with GNOME (Ubuntu's default), a script can bind `Print Screen` to area selection. Run it as your
normal user, without `sudo`:

```sh
scripts/app.sh shortcut on    # Print Screen selects an area with ShotNote
scripts/app.sh shortcut off   # give the key back to GNOME's screenshot tool
```

It starts the copy in `build`, so run `shortcut on` again after moving the source folder, and `shortcut off`
before deleting it. `Shift+PrintScreen` and `Alt+PrintScreen` keep their GNOME functions.

macOS also needs the Screen Recording permission for the app. File > Settings shows whether it is allowed and
opens the right page of System Settings; restart the app after turning it on.

### Start with the computer

Turn on **Start with the computer** in the File menu. It is off by default, needs no admin
rights, and starts the app in the background. It applies to the current user and to the copy of the app you
turned it on from, so turn it on again after moving the app, and turn it off before deleting it.

| System | Stored in |
| --- | --- |
| Windows | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `shotnote` |
| macOS | `~/Library/LaunchAgents/io.github.tadangky.shotnote.plist` |
| Linux | `~/.config/autostart/shotnote.desktop` |

## Building

You need Qt 6.5 or newer (Widgets, Network, Linguist Tools, plus DBus on Linux) and CMake 3.21 or newer.

```sh
git clone https://github.com/tadangky/ShotNote.git
cd ShotNote
```

| Task | Windows | Linux, macOS |
| --- | --- | --- |
| Download Qt and the build tools, once | `scripts\app.cmd setup` | `scripts/app.sh setup` |
| Build | `scripts\app.cmd build` | `scripts/app.sh build` |
| Run, building first if needed | `scripts\app.cmd run` | `scripts/app.sh run` |
| Run and select an area | `scripts\app.cmd run --region` | `scripts/app.sh run --region` |
| Run the tests | `scripts\app.cmd test` | `scripts/app.sh test` |
| Create a standalone copy in `dist` (macOS: `dist/ShotNote-<version>`) | `scripts\app.cmd package` | `scripts/app.sh package` |
| Create an installer in `dist` | `scripts\app.cmd installer` | |
| Create an AppImage in `dist` | | `scripts/app.sh appimage` (Linux) |
| Delete `build` and `dist` | `scripts\app.cmd clean` | `scripts/app.sh clean` |

- The scripts use the newest Qt in `C:\Qt` or `~/Qt`, then Homebrew or the system Qt. Set `QT_DIR` to choose
  another kit and `BUILD_TYPE=Debug` for a debug build.
- MSVC kits need a Developer PowerShell.
- `run` does not rebuild an existing build. Run `build` after changing the code.
- Only one copy of the app runs at a time. If the installed copy or an AppImage is running, `run` stops and shows where
  it is. Quit that copy with `run --quit`, then use `run` again.
- `build`, `test`, `package`, `installer` and `appimage` close the app running from `build` first. The app asks about an unsaved image,
  and the script never forces it to close without asking you. Start it again afterwards with `run`.
- Run `clean` after changing `QT_DIR` or `WITH_PORTAL`.

### Installing Qt and the build tools

`build` never downloads anything. On a computer without Qt, run `setup` once. It uses
[aqtinstall](https://github.com/miurahr/aqtinstall) to download the official Qt packages, needs no Qt account,
and skips what is already there.

| System | What `setup` does |
| --- | --- |
| Windows | Downloads Qt, MinGW, CMake and Ninja into `C:\Qt`. Needs no admin rights or Python. |
| Linux (x86_64) | Downloads Qt into `~/Qt`. It first lists the system packages to install with `sudo apt`, if any are missing. |
| macOS | Runs `brew install qt cmake ninja`. Not tested yet. |

- Set `QT_ROOT` to use another folder than `C:\Qt` or `~/Qt`. Set it for the other commands too.
- `setup` installs Qt 6.10.3, because aqtinstall 3.3.0 cannot install Qt 6.11 or newer on Windows. The versions
  are at the top of `scripts/app.ps1` and `scripts/app.sh`; keep both the same.
- The Qt Online Installer works too. On Windows, select a MinGW 64-bit kit, and MinGW, CMake and Ninja under Tools.
- Linux distributions with Qt 6.5 or newer can use their own packages instead. On Debian or Ubuntu these are
  `build-essential cmake ninja-build qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools
  libgl1-mesa-dev`. Ubuntu 24.04 only has Qt 6.4, which is too old, so use `setup` there.

### Windows installer

`scripts\app.cmd installer` needs [Inno Setup 6](https://jrsoftware.org/isdl.php) and creates
`dist\ShotNote-Setup-<version>.exe`. The version comes from `project()` in `CMakeLists.txt`, so raise it there
before a release.

- It installs for the current user, without admin rights, into `%LocalAppData%\Programs\ShotNote`. Running a
  newer installer upgrades the installed copy.
- Installing and uninstalling ask the running app to quit first, so an unsaved image is not lost.
- Uninstalling also removes the "Start with the computer" entry of the installed copy.
- The installer is not signed, so Windows SmartScreen may warn about an unknown publisher.
- Do not change `AppId` in `installer/shotnote.iss`: Windows uses it to recognize the installed copy.

### Linux AppImage

`scripts/app.sh appimage` creates `dist/ShotNote-<version>-x86_64.AppImage`, one file of about 33 MB that contains
Qt. Users only need to make it executable:

```sh
chmod +x ShotNote-1.0.1-x86_64.AppImage
./ShotNote-1.0.1-x86_64.AppImage
```

- The command downloads [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy), its Qt plugin and the AppImage
  runtime into `build/appimage`, in fixed versions with checked SHA-256 sums. It needs `curl`.
- The file runs on systems with the same or a newer glibc than the computer that built it. Built on Ubuntu 24.04, it
  needs glibc 2.38 or newer. To support older systems, build it on the oldest one you want to support.
- If the system has no FUSE, start it with `--appimage-extract-and-run`.
- Keep the file in one place, such as `~/Applications`, before turning on "Start with the computer" or a shortcut.
- `scripts/app.sh shortcut` is for the copy in `build`. For the AppImage, bind Print Screen in the system settings to
  `<path>/ShotNote-1.0.1-x86_64.AppImage --region`.
- If the command fails, the full log is in `build/appimage/log.txt`.

### Typing with Fcitx or IBus on Linux

The official Qt packages, and so the AppImage, include a plugin for IBus but none for Fcitx. When `QT_IM_MODULE` asks
for Fcitx, the app tries that plugin first and then reaches Fcitx 5 through its IBus support.

- This needs Fcitx 5 with its IBus frontend, which the `fcitx5-modules` package has on Debian and Ubuntu, and a build
  with Qt 6.7 or newer. Fcitx 4 has no such support.
- When it starts at login, the app waits up to 10 seconds for Fcitx.
- If only plain letters appear, start Fcitx first, then quit ShotNote with File > Quit and start it again.

## Development

| Folder in `src` | Contents |
| --- | --- |
| `capture` | Taking the picture, choosing an area with its toolbar, the preview in the corner |
| `editor` | The image, its annotations and the canvas to draw on |
| `ui` | Colors, sizes and icons, shared by all parts |
| `app` | The main window, settings, shortcuts, language and starting at login |

`capture` and `app` use `editor` and `ui`, and only `app` uses `capture`. Include headers with their folder, such as
`#include "editor/canvas.h"`.

| Part | Role |
| --- | --- |
| `Document` | Original image, annotations and undo history. The original pixels are never changed. |
| `Canvas` | Shows the document and turns mouse and keyboard input into undoable edits. |
| `ScreenCapturer` | `QScreen::grabWindow` on Windows, macOS and X11. |
| `PortalCapture` | xdg-desktop-portal on Wayland. Built with `WITH_PORTAL`, on by default on Linux only. |
| `RegionSelector` | One overlay per screen, so a selection cannot span two screens. Annotating there uses the same `Document` and `Canvas` as the window. |
| `RegionBar` | The toolbar next to the selected area. |
| `CapturePreview` | The small picture in the corner after a capture of the whole screen. |
| `Hotkeys`, `Autostart` | Global shortcuts and starting at login. |
| `SettingsDialog`, `Language` | Choosing shortcuts and language. `MainWindow` rebuilds its menus and bars when the language changes. |
| `inputmethod` | Makes Fcitx work with the official Qt packages on Linux. |
| `Theme` | Flat light and dark look on Windows and Linux. Change the colors in `ui/theme.cpp`, not in the widgets. |

The tests run without a display. To test a real capture, run `test_shotnote capturesRealScreen` on a
desktop. Set `SHOT_DIR=<folder>` while testing to save pictures of the window.

After changing visible text, run `cmake --build build --target update_translations` and translate the new
entries in `translations/shotnote_vi.ts`.

## License

The source code is available under the [MIT License](LICENSE). Packages also contain the Qt libraries, which
have their own license (LGPLv3 for the modules used here).
