<div align="center">

<img src="resources/shotnote.png" width="96" alt="ShotNote icon">

# ShotNote

Take a screenshot, drag over an area and mark it up right where it is.<br>
Arrows, circles, notes, numbers, pixelation — then paste it anywhere.

![Version](https://img.shields.io/badge/version-1.0.2-1E88E5)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52)
![MIT License](https://img.shields.io/badge/license-MIT-blue)
![Windows](https://img.shields.io/badge/Windows-10-0078D6)
![macOS](https://img.shields.io/badge/macOS-15-555555)
![Linux](https://img.shields.io/badge/Linux-Ubuntu_24.04-E95420)

[Download](#download) · [Usage](#usage) · [Shortcuts](#shortcuts) · [FAQ](#faq) · [Building](#building) · [Tiếng Việt](README.vi.md)

![A screenshot marked up with an arrow, a circle, a note, numbers, a highlight and a pixelated email address](docs/images/editor.png)

</div>

## Quick and in place

| | |
| --- | --- |
| **One key to capture** | `Print Screen` on Windows, `⌘⇧2` on macOS. The app waits in the background for it. |
| **Draw on the screen** | After you drag, a toolbar appears **next to the area**: draw, copy and close without opening a window. |
| **Everything stays editable** | Annotations can still be **moved, resized and recolored**, and every step can be undone, crops included. |

## Download

| System | File | Status |
| --- | --- | --- |
| Windows 10 | [**ShotNote-Setup-1.0.2.exe**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-Setup-1.0.2.exe) (installer, no admin rights) | Tested |
| Windows 11 | [**ShotNote-Setup-1.0.2.exe**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-Setup-1.0.2.exe) | Not tested yet |
| macOS 15, Apple Silicon | [**ShotNote-1.0.1-macOS.zip**](https://github.com/tadangky/ShotNote/releases/download/v1.0.1/ShotNote-1.0.1-macOS.zip) (unzip, drag `shotnote.app` into Applications) | Tested |
| Linux, X11 | [**ShotNote-1.0.2-x86_64.AppImage**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-1.0.2-x86_64.AppImage) (one file, Qt included) | Tested on Ubuntu 24.04 (GNOME, NVIDIA, two screens) |
| Linux, Wayland | [**ShotNote-1.0.2-x86_64.AppImage**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-1.0.2-x86_64.AppImage) | Taking the picture works on Ubuntu 24.04 (GNOME, NVIDIA) once GNOME allows it, see the [FAQ](#faq); other desktops are not tested |

All versions are on the [Releases](https://github.com/tadangky/ShotNote/releases) page. macOS stays at 1.0.1, because
1.0.2 only changes Linux. To make a package yourself, see [Building](#building).

Found a bug? Please report it under [Issues](https://github.com/tadangky/ShotNote/issues).

## Usage

### Capturing an area

1. Press `PrintScreen` (Windows), `⌘⇧2` (macOS), or `Ctrl+N` in the app's window.
2. **Drag** over an area. Click without dragging to take the whole screen, or press `Esc` to cancel.
3. The area stays on the screen with a **toolbar** next to it. Draw on it right there.
4. Press **Copy** (or `Enter`) and paste it into any program with `Ctrl+V`.

![Selecting part of the screen, with its size in pixels and the tools to mark it up](docs/images/select-area.png)

Drag the round handles to resize the area, or its inside with the Select tool (`V`) to move it. As long as nothing is
drawn, drag outside it to start again. To continue in the app's window, press `Ctrl+O`: the annotations stay editable.

### Capturing the whole screen

1. Press `Ctrl+Shift+PrintScreen` (Windows), `⌘⇧1` (macOS), or `Ctrl+Shift+N` in the app's window.
2. The picture is **copied at once**: paste it with `Ctrl+V`.
3. A small copy appears in the lower right corner for 6 seconds, or as long as the pointer is on it, without taking the
   focus. Click it to open the picture in the app. If it is gone, open the app and press `Ctrl+V`.

When started from the app's own window, the picture opens there directly, and is copied as well.

On Linux with Wayland the picture of the whole screen opens in the app instead, without being copied, because Wayland
does not let a program in the background place a window or use the clipboard.

### Editing in the app's window

- **Crop:** press `C` and drag over the area to keep. Drag its handles to resize it or its inside to move it, then press
  `Enter`, double-click it or use the **Crop** button. `Esc` drops the area. Until you crop, saving and copying still
  use the whole image.
- **Start over:** Edit > **Restore original image** removes all annotations and crops in one step, and `Ctrl+Z` brings
  them back.
- **Move the toolbars:** drag a toolbar by its dotted handle to another side of the window or let it float. View >
  **Reset toolbars** puts them all back, including hidden ones. The positions are not saved when the app quits.
- **Open an existing image:** File > Open, or paste one with `Ctrl+V`.

> **Sensitive data:** pixelating averages whole blocks, so the original pixels are not in the exported
> image, but large text can still be guessed. Crop out passwords and similar data instead.

### Running in the background

Closing the window asks whether to save an unsaved image, then leaves the app **running in the background**, ready for
the shortcuts. There is no tray icon, and on macOS the app also leaves the Dock while no window is open.

- **Open the window again:** start the app again.
- **Stop the app:** File > **Quit** (`Ctrl+Q`), or run `shotnote --quit`.
- **Start with the computer:** see [below](#start-with-the-computer).

### First start on macOS

1. Unzip **ShotNote-1.0.1-macOS.zip** and drag **shotnote.app** into the **Applications** folder.
2. The app is not signed by Apple, so macOS blocks it the first time. In **System Settings > Privacy & Security**, click
   **Open Anyway**, or right-click the app and choose **Open**.
3. On the first capture, macOS asks for the **Screen Recording** permission. Turn ShotNote on in the list, then **quit
   and start the app again**. File > Settings shows whether the permission is on, with a button that opens the right
   page of System Settings.

### Start with the computer

Turn on **Start with the computer** in the File menu. It is off by default, needs no admin rights, and starts the app in
the background (`shotnote --tray`). It applies to the current user and to the copy of the app you turned it on from, so
turn it on again after moving the app, and turn it off before deleting it.

| System | Stored in |
| --- | --- |
| Windows | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `shotnote` |
| macOS | `~/Library/LaunchAgents/io.github.tadangky.shotnote.plist` |
| Linux | `~/.config/autostart/shotnote.desktop` |

## Features

- **Capture** an area or a whole screen, at once with a shortcut or after a delay.
- **Annotate on the spot**: a small toolbar appears next to the selected area, which you can still move and resize.
- **Annotate** with arrows, lines, rectangles, ellipses, pen, highlighter, text notes and numbered markers.
- **Pixelate** or **crop** parts of the image.
- **Undo and redo** every edit, including crops. Annotations stay editable: move, resize, recolor or delete them.
- **Save** as PNG or JPEG, **copy** to the clipboard, and **open** or **paste** existing images.
- **Runs in the background**, without a tray icon, and can start with the computer.
- **English and Vietnamese** interface, light and dark look, and shortcuts you can change.

## Shortcuts

On macOS, use `⌘` where this README says `Ctrl`.

| Key | Action |
| --- | --- |
| `PrintScreen` / `Ctrl+PrintScreen` (Windows), `⌘⇧2` (macOS) | Capture an area, from anywhere |
| `Ctrl+Shift+PrintScreen` (Windows), `⌘⇧1` (macOS) | Capture the screen with the pointer, from anywhere |
| `Ctrl+N` / `Ctrl+Shift+N` | Capture an area / the screen, from the app's window |
| `Ctrl+,` | Settings: shortcuts and language |
| `Ctrl+Z` / `Ctrl+Y` or `Ctrl+Shift+Z` | Undo / Redo |
| `Ctrl+S` / `Ctrl+C` / `Ctrl+V` | Save / Copy / Paste image |
| `Ctrl+Enter`, `Esc`, or click outside it | Finish a note |
| `Ctrl` + mouse wheel, `Ctrl+0`, `Ctrl+9` | Zoom, actual size, fit to window |

**While an area is selected:**

| Key | Action |
| --- | --- |
| The **Copy** button, `Enter` or `Ctrl+C` | Copy and close |
| `Ctrl+S` | Save to a file and close |
| `Ctrl+O` | Continue in the app's window |
| Mouse wheel | Change thickness or text size |
| `Esc` | Close without copying |

**Tool keys**, in the window and on a selected area. Hold `Shift` while drawing for circles, squares and 45° lines.

| Key | Tool | Key | Tool |
| --- | --- | --- | --- |
| `V` | Select and move | `H` | Highlighter |
| `A` | Arrow | `T` | Text note |
| `L` | Line | `N` | Numbered marker |
| `R` | Rectangle | `M` | Pixelate |
| `E` | Ellipse | `C` | Select and crop |
| `P` | Pen | | |

### Changing the shortcuts

File > **Settings** (`Ctrl+,`) changes the language at once, without a restart. On Windows and macOS it also changes the
shortcuts that work from anywhere: click a field and press the new keys, or clear it to switch that shortcut off.
**Default shortcuts** brings back the ones listed above.

- Letters, digits and similar keys need `Ctrl`, `Alt` or the Windows key; on macOS `⌘`, `⌥` or `⌃`.
- A shortcut that another program holds is refused.
- On macOS, avoid `⌘⇧3` to `⌘⇧6`: the system's own screenshot tool keeps them.

### Print Screen on Windows

This applies while `PrintScreen` is one of the shortcuts in the settings. The key works while the app is running,
including in the background. The area selection appears at once, without the delay; if the current image has unsaved
annotations, the app asks when you open the new one. During that time `PrintScreen` no longer copies the screen to the
clipboard; `Alt+PrintScreen` is unchanged.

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
before deleting it. `Shift+PrintScreen` and `Alt+PrintScreen` keep their GNOME functions. For the AppImage, bind a key
in the system settings to `<path>/ShotNote-1.0.2-x86_64.AppImage --region`.

## FAQ

<details>
<summary><b>Print Screen opens the Windows snipping tool instead?</b></summary>

Turn off its Print Screen option in Settings > Accessibility > Keyboard (Windows 10: Settings > Ease of Access >
Keyboard), then restart ShotNote.

</details>

<details>
<summary><b>macOS: the Screen Recording permission is on, but capturing still fails?</b></summary>

macOS applies a new permission only when the app starts again: quit it with File > Quit and open it again. If that does
not help, remove ShotNote from the list in System Settings > Privacy & Security > Screen Recording (the `−` button),
open the app again and grant the permission once more.

</details>

<details>
<summary><b>Linux, Wayland: GNOME's own screenshot tool opens instead?</b></summary>

GNOME asks for the screenshot permission only while the app has the focus, so a capture from the background is refused.
ShotNote then opens GNOME's tool: take the picture there and it opens in ShotNote. GNOME also keeps a copy in its
Screenshots folder. To allow ShotNote to take pictures silently when it was started at login, run this once:

```bash
gdbus call --session --dest org.freedesktop.impl.portal.PermissionStore \
  --object-path /org/freedesktop/impl/portal/PermissionStore \
  --method org.freedesktop.impl.portal.PermissionStore.SetPermission \
  screenshot true screenshot shotnote "['yes']"
```

Use `"['no']"` to take the permission back. The name `shotnote` comes from the login entry; a copy started another way
may have a different one, or none. In that case "Allow" in GNOME's question covers every program without a known name.

The short flash is GNOME's sign that it took a picture. ShotNote cannot turn it off; an X11 session ("Ubuntu on Xorg" on
the login screen) has none.

</details>

<details>
<summary><b>Linux: typing with Fcitx or IBus does not work?</b></summary>

The official Qt packages, and so the AppImage, include a plugin for IBus but none for Fcitx. When `QT_IM_MODULE` asks
for Fcitx, the app tries that plugin first and then reaches Fcitx 5 through its IBus support.

- This needs Fcitx 5 with its IBus frontend, which the `fcitx5-modules` package has on Debian and Ubuntu, and a build
  with Qt 6.7 or newer. Fcitx 4 has no such support.
- When it starts at login, the app waits up to 10 seconds for Fcitx.
- If only plain letters appear, start Fcitx first, then quit ShotNote with File > Quit and start it again.

</details>

<details>
<summary><b>How do I uninstall ShotNote?</b></summary>

First turn off **Start with the computer** in the File menu, then quit the app.

- **Windows:** uninstall it in Settings > Apps. This also removes the "Start with the computer" entry.
- **macOS:** move **shotnote.app** to the Trash.
- **Linux:** delete the AppImage.

</details>

## What's new

**1.0.2** (30/12/2026)

- Linux, Wayland: capturing works on GNOME. When GNOME refuses a capture from the background, its own screenshot tool
  opens and the picture goes to ShotNote. The [FAQ](#faq) tells how to allow captures without that step.
- No changes for Windows, macOS and X11.

**1.0.1** (29/12/2026)

- Annotate on the selected area, with a toolbar next to it; whole-screen captures are copied at once and shown in a
  small preview in the corner.
- A Settings window for shortcuts and language, applied without a restart.
- macOS: global shortcuts (`⌘⇧2`, `⌘⇧1` by default), help with the Screen Recording permission, no Dock icon while
  running in the background, and an app icon.
- Linux: AppImage packages, Vietnamese typing with Fcitx 5, and a Print Screen binding for GNOME.
- Restore the original image, reset the toolbars, and move them again.
- A `setup` command that downloads Qt and the build tools.

**1.0.0** (24/12/2026)

- First release: capture an area or the whole screen, annotate, pixelate, crop, undo.
- Light and dark look, English and Vietnamese.
- A Windows installer built with Inno Setup.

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
- `build`, `test`, `package`, `installer` and `appimage` close the app running from `build` first. The app asks about an
  unsaved image, and the script never forces it to close without asking you. Start it again afterwards with `run`.
- Run `clean` after changing `QT_DIR` or `WITH_PORTAL`.
- On Linux, `scripts/app.sh package` currently leaves out Qt's Wayland platform plugin, so use that copy on X11 only.
  The AppImage includes the plugin.

### Installing Qt and the build tools

`build` never downloads anything. On a computer without Qt, run `setup` once. It uses
[aqtinstall](https://github.com/miurahr/aqtinstall) to download the official Qt packages, needs no Qt account,
and skips what is already there.

| System | What `setup` does |
| --- | --- |
| Windows | Downloads Qt, MinGW, CMake and Ninja into `C:\Qt`. Needs no admin rights or Python. |
| Linux (x86_64) | Downloads Qt into `~/Qt`. It first lists the system packages to install with `sudo apt`, if any are missing. |
| macOS | Runs `brew install qt cmake ninja`. |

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

### macOS package

`scripts/app.sh package` creates `dist/ShotNote-<version>/shotnote.app`, with Qt included.

- After each `build` and `package`, the app is signed ad hoc by its bundle id, `io.github.tadangky.shotnote`. A new
  build therefore keeps the Screen Recording permission. This is not an Apple signature, so macOS still asks on the
  first start.
- The icon `resources/shotnote.icns` is drawn by `appIconImage()` in `src/ui/icons.cpp`; make it again when that
  drawing changes.

### Linux AppImage

`scripts/app.sh appimage` creates `dist/ShotNote-<version>-x86_64.AppImage`, one file of about 33 MB that contains
Qt. Users only need to make it executable:

```sh
chmod +x ShotNote-1.0.2-x86_64.AppImage
./ShotNote-1.0.2-x86_64.AppImage
```

- The command downloads [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy), its Qt plugin and the AppImage
  runtime into `build/appimage`, in fixed versions with checked SHA-256 sums. It needs `curl`.
- The file runs on systems with the same or a newer glibc than the computer that built it. Built on Ubuntu 24.04, it
  needs glibc 2.38 or newer. To support older systems, build it on the oldest one you want to support.
- If the system has no FUSE, start it with `--appimage-extract-and-run`.
- Keep the file in one place, such as `~/Applications`, before turning on "Start with the computer" or a shortcut.
- `scripts/app.sh shortcut` is for the copy in `build`. For the AppImage, bind a key as in
  [Shortcuts on Linux](#shortcuts-on-linux).
- If the command fails, the full log is in `build/appimage/log.txt`.

### Development

| Folder in `src` | Contents |
| --- | --- |
| `capture` | Taking the picture, choosing an area with its toolbar, the preview in the corner |
| `editor` | The image, its annotations and the canvas to draw on |
| `ui` | Colors, sizes and icons, shared by all parts |
| `app` | The main window, settings, shortcuts, language, starting at login, and the macOS permission and Dock |

`capture` and `app` use `editor` and `ui`, and only `app` uses `capture`. Include headers with their folder, such as
`#include "editor/canvas.h"`.

| Part | Role |
| --- | --- |
| `Document` | Original image, annotations and undo history. The original pixels are never changed. |
| `Canvas` | Shows the document and turns mouse and keyboard input into undoable edits. |
| `ScreenCapturer` | `QScreen::grabWindow` on Windows, macOS and X11. |
| `PortalCapture` | xdg-desktop-portal on Wayland; falls back to the desktop's own screenshot tool when refused. Built with `WITH_PORTAL`, on by default on Linux only. |
| `RegionSelector` | One overlay per screen, so a selection cannot span two screens. Annotating there uses the same `Document` and `Canvas` as the window. |
| `RegionBar` | The toolbar next to the selected area. |
| `CapturePreview` | The small picture in the corner after a capture of the whole screen. |
| `Hotkeys`, `Autostart` | Global shortcuts (`RegisterHotKey` on Windows, `RegisterEventHotKey` on macOS) and starting at login. |
| `Permissions`, `Dock` | The macOS Screen Recording permission, and the Dock icon while running in the background. |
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

## Tiếng Việt

ShotNote là ứng dụng chụp màn hình và chú thích cho Windows, macOS và Linux. Bấm một phím, kéo chọn vùng rồi vẽ mũi
tên, khoanh tròn, ghi chú, đánh số và làm mờ ngay tại chỗ. Hướng dẫn đầy đủ bằng tiếng Việt ở [README.vi.md](README.vi.md).
