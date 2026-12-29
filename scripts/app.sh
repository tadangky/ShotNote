#!/usr/bin/env bash
# Builds and runs the app on Linux and macOS. Run "scripts/app.sh help" for usage.
# Works with bash 3.2, the version macOS ships.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="$root/build"
dist="$root/dist"
qt_root="${QT_ROOT:-$HOME/Qt}"

# What "setup" downloads. The same versions as in app.ps1.
qt_version=6.10.3
aqt_version=3.3.0

# What "appimage" downloads. Change a checksum together with its version.
linuxdeploy_version=1-alpha-20251107-1
linuxdeploy_hash=c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
qt_plugin_version=1-alpha-20250213-1
qt_plugin_hash=15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724
runtime_version=20251108
runtime_hash=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d

usage() {
    cat <<'EOF'
Usage: scripts/app.sh <command>

  setup              Download Qt into QT_ROOT if it is missing. Needs no Qt
                     account. On macOS it uses Homebrew instead
  build              Configure and compile into build/ (default)
                     Closes the running app; it asks about an unsaved image first
  run [options]      Start the app, building it first if needed
                     Options go to the app: --region, --screen, --quit
                     Stops if another copy is running, such as an AppImage
  test               Build and run the tests
  package            Build and create a standalone copy in dist/, on macOS in
                     dist/ShotNote-<version>/
  appimage           Linux: build and create dist/ShotNote-<version>-x86_64.AppImage,
                     one file that runs without installing Qt
  clean              Delete build/ and dist/
  shortcut on|off    Linux with GNOME: make Print Screen select an area, or
                     give the key back to GNOME

Environment:
  QT_DIR             Qt kit, e.g. ~/Qt/6.12.0/gcc_64 or ~/Qt/6.12.0/macos
                     (default: newest in QT_ROOT, then Homebrew or system Qt)
  QT_ROOT            Folder with the Qt kits (default: ~/Qt)
  BUILD_TYPE         Release (default) or Debug
EOF
}

die() {
    echo "Error: $*" >&2
    exit 1
}

case "$(uname -s)" in
    Linux)
        kit=gcc_64
        exe="$build/shotnote"
        jobs="$(nproc)"
        ;;
    Darwin)
        kit=macos
        exe="$build/shotnote.app/Contents/MacOS/shotnote"
        jobs="$(sysctl -n hw.ncpu)"
        ;;
    *) die "this script is for Linux and macOS. On Windows use scripts\\app.cmd." ;;
esac

# Prints the Qt folder, or nothing to let CMake look for a system Qt.
find_qt() {
    if [ -n "${QT_DIR:-}" ]; then
        [ -d "$QT_DIR/lib/cmake/Qt6" ] || die "QT_DIR is not a Qt 6 kit: $QT_DIR"
        echo "$QT_DIR"
        return
    fi
    local newest
    newest="$(ls -d "$qt_root"/6.*/"$kit" 2>/dev/null | sort -t. -k2,2n -k3,3n | tail -n 1 || true)"
    if [ -n "$newest" ]; then
        echo "$newest"
    elif [ "$kit" = macos ] && command -v brew >/dev/null; then
        brew --prefix qt 2>/dev/null || true
    fi
}

# The Qt installer puts CMake and Ninja in Tools, outside PATH.
use_qt_tools() {
    local tools="$qt_root/Tools"
    PATH="$PATH:$tools/CMake/bin:$tools/CMake/CMake.app/Contents/bin:$tools/Ninja"
    export PATH
    command -v cmake >/dev/null || die "cmake was not found. Install CMake 3.21 or newer."
}

# Fails for a kit whose download was interrupted.
kit_is_complete() {
    [ -f "$1/lib/cmake/Qt6Widgets/Qt6WidgetsConfig.cmake" ] \
        && [ -f "$1/lib/cmake/Qt6LinguistTools/Qt6LinguistToolsConfig.cmake" ]
}

# Names what must come from the system. Installing it needs root, so that is left to the user.
check_system_packages() {
    local missing="" package
    command -v g++ >/dev/null || missing="$missing build-essential"
    command -v cmake >/dev/null || missing="$missing cmake"
    command -v ninja >/dev/null || missing="$missing ninja-build"
    python3 -c "import ensurepip" 2>/dev/null || missing="$missing python3-venv"
    if command -v dpkg-query >/dev/null; then
        for package in libgl1-mesa-dev libxcb-cursor0 libxkbcommon-x11-0 libxcb-icccm4 libxcb-keysyms1; do
            case "$(dpkg-query -W -f='${Status}' "$package" 2>/dev/null || true)" in
                *"ok installed"*) ;;
                *) missing="$missing $package" ;;
            esac
        done
        [ -z "$missing" ] || die "install these packages, then run setup again:
  sudo apt install$missing"
    fi
    [ -z "$missing" ] || die "install the packages that match these Debian ones, then run setup again:$missing"
}

# Downloads with aqtinstall, an open source installer for the official Qt packages.
do_setup() {
    if [ "$kit" = macos ]; then
        command -v brew >/dev/null || die "Homebrew was not found. Install it from https://brew.sh first."
        brew install qt cmake ninja
        return
    fi
    [ "$(uname -m)" = x86_64 ] || die "setup supports x86_64 only. Install Qt 6.5 or newer from your system packages."
    check_system_packages
    local qt folder
    qt=""
    for folder in "$qt_root"/6.*/"$kit"; do
        if kit_is_complete "$folder"; then
            qt="$folder"
        fi
    done
    if [ -z "$qt" ]; then
        echo "Downloading Qt $qt_version to $qt_root"
        mkdir -p "$qt_root"
        setup_temp="$(mktemp -d)"
        trap 'rm -rf "$setup_temp"' EXIT
        python3 -m venv "$setup_temp/venv"
        "$setup_temp/venv/bin/python" -m pip install --quiet --disable-pip-version-check "aqtinstall==$aqt_version"
        # aqt writes its log to the current folder.
        (cd "$setup_temp" && venv/bin/python -m aqt install-qt -O "$(cd "$qt_root" && pwd)" \
            linux desktop "$qt_version" linux_gcc_64)
        qt="$qt_root/$qt_version/$kit"
        kit_is_complete "$qt" || die "the download is incomplete: $qt"
    fi
    local lost
    lost="$(ldd "$qt/plugins/platforms/libqxcb.so" | grep "not found" || true)"
    [ -z "$lost" ] || die "Qt cannot open windows until these system libraries are installed:
$lost"
    echo "Ready to build with Qt: $(find_qt)"
}

# Prints the process ids of the app started from build/.
running_app() {
    [ -d "$build" ] || return 0
    local pid path real
    real="$(cd "$(dirname "$exe")" 2>/dev/null && pwd -P || true)/shotnote"
    for pid in $(pgrep -u "$(id -u)" -x shotnote 2>/dev/null || true); do
        if [ -d /proc ]; then
            path="$(readlink "/proc/$pid/exe" || true)"
            path="${path% (deleted)}" # rebuilt or removed while running
        else
            path="$(ps -o comm= -p "$pid" || true)"
        fi
        if [ "$path" = "$exe" ] || [ "$path" = "$real" ]; then
            echo "$pid"
        fi
    done
}

# Prints where the app runs from when that is not build/, e.g. an AppImage started at login.
other_app() {
    local link path real image
    real="$(cd "$(dirname "$exe")" 2>/dev/null && pwd -P || true)/shotnote"
    if [ -d /proc ]; then
        for link in /proc/[0-9]*/exe; do
            path="$(readlink "$link" 2>/dev/null || true)"
            path="${path% (deleted)}"
            case "$path" in
                "$exe" | "$real") ;;
                */shotnote)
                    # An AppImage runs from a temporary folder and keeps its own path here.
                    image="$(tr '\0' '\n' 2>/dev/null <"${link%exe}environ" | sed -n 's/^APPIMAGE=//p' || true)"
                    echo "${image:-$path}"
                    return
                    ;;
            esac
        done
    else
        ps -x -o comm= | grep '/shotnote$' | grep -vxF -e "$exe" -e "$real" | head -n 1 || true
    fi
}

# Only one copy runs at a time: a second one hands over to it, so the new build would not be seen.
check_other_app() {
    local argument other
    for argument in "$@"; do
        case "$argument" in
            --quit | -h | --help | --help-all | -v | --version) return 0 ;;
        esac
    done
    other="$(other_app)"
    [ -z "$other" ] || die "another copy of the app is running, so this build would not start:
  $other
Quit it with File > Quit or: scripts/app.sh run --quit"
}

wait_app_closed() {
    local tries=$(($1 * 5))
    while [ -n "$(running_app)" ] && [ "$tries" -gt 0 ]; do
        sleep 0.2
        tries=$((tries - 1))
    done
}

# Lets the app quit by itself, so it can ask about an unsaved image.
close_app() {
    [ -n "$(running_app)" ] || return 0
    echo "Closing the running app. If it asks about an unsaved image, answer there."
    if [ -x "$exe" ]; then
        # Only passes the command on, so it needs no display, e.g. over SSH.
        if [ "$kit" = gcc_64 ]; then
            QT_QPA_PLATFORM=offscreen "$exe" --quit || true
        else
            "$exe" --quit || true
        fi
        wait_app_closed 15
    fi
    [ -n "$(running_app)" ] || return 0
    local answer=n
    if [ -t 0 ]; then
        read -r -p "The app is still open. Force it to close and lose the unsaved image? [y/N] " answer || true
    fi
    if [ "$answer" = y ] || [ "$answer" = Y ]; then
        kill -9 $(running_app) 2>/dev/null || true
        wait_app_closed 5
    fi
    [ -z "$(running_app)" ] || die "the app is still running. Quit it with File > Quit, then try again."
}

do_build() {
    use_qt_tools
    local qt
    qt="$(find_qt)"
    echo "Qt: ${qt:-system} (${BUILD_TYPE:-Release})"
    set -- -S "$root" -B "$build" "-DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Release}"
    if [ -n "$qt" ]; then
        set -- "$@" "-DCMAKE_PREFIX_PATH=$qt"
    fi
    # CMake refuses to change the generator of an existing build folder.
    if [ ! -f "$build/CMakeCache.txt" ] && command -v ninja >/dev/null; then
        set -- "$@" -G Ninja
    fi
    if ! cmake "$@"; then
        [ -n "$qt" ] || die "there is no Qt in $qt_root. If the system Qt is missing or older than 6.5, run: scripts/app.sh setup"
        exit 1
    fi
    close_app
    cmake --build "$build" --parallel "$jobs"
    sign_app "$build/shotnote.app"
}

# macOS: signs the app so that the system knows it by its bundle id. The default
# signature names only this exact build, so each new build would lose the Screen
# Recording permission. Not a real signature: Gatekeeper still asks on first open.
sign_app() {
    [ "$(uname -s)" = Darwin ] || return 0
    codesign --force --sign - \
        --requirements '=designated => identifier "io.github.tadangky.shotnote"' "$1" \
        || die "the app could not be signed: $1"
}

# Downloads $1 to $2 unless it is there already, and checks that its SHA-256 is $3.
fetch() {
    if ! echo "$3  $2" | sha256sum --check --status 2>/dev/null; then
        echo "Downloading $1"
        curl --fail --location --silent --show-error --output "$2" "$1" || die "the download failed: $1"
        echo "$3  $2" | sha256sum --check --status || die "the checksum does not match: $1"
    fi
    chmod +x "$2"
}

# The version in project() of CMakeLists.txt, as the last configure saw it.
app_version() {
    local version
    version="$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt" 2>/dev/null || true)"
    [ -n "$version" ] || die "the app version was not found in $build/CMakeCache.txt"
    echo "$version"
}

# Packs the app with linuxdeploy, an open source tool that collects the libraries it needs.
do_appimage() {
    [ "$(uname -s)" = Linux ] || die "an AppImage can only be built on Linux."
    [ "$(uname -m)" = x86_64 ] || die "appimage supports x86_64 only."
    command -v curl >/dev/null || die "curl was not found. Install it first."
    do_build

    local qt qmake version tools appdir output plugins plugin wayland broken
    qt="$(find_qt)"
    if [ -n "$qt" ]; then
        qmake="$qt/bin/qmake"
    else
        qmake="$(command -v qmake6 || true)"
    fi
    [ -x "$qmake" ] || die "qmake was not found. It is part of the Qt development packages."
    version="$(app_version)"

    local github=https://github.com
    tools="$build/appimage/tools"
    mkdir -p "$tools" "$dist"
    fetch "$github/linuxdeploy/linuxdeploy/releases/download/$linuxdeploy_version/linuxdeploy-x86_64.AppImage" \
        "$tools/linuxdeploy-x86_64.AppImage" "$linuxdeploy_hash"
    fetch "$github/linuxdeploy/linuxdeploy-plugin-qt/releases/download/$qt_plugin_version/linuxdeploy-plugin-qt-x86_64.AppImage" \
        "$tools/linuxdeploy-plugin-qt-x86_64.AppImage" "$qt_plugin_hash"
    fetch "$github/AppImage/type2-runtime/releases/download/$runtime_version/runtime-x86_64" \
        "$tools/runtime-x86_64" "$runtime_hash"

    # The file names of the Wayland plugins differ between Qt versions.
    wayland=""
    plugins="$("$qmake" -query QT_INSTALL_PLUGINS)"
    for plugin in "$plugins"/platforms/libqwayland*.so; do
        [ ! -f "$plugin" ] || wayland="$wayland${wayland:+;}$(basename "$plugin")"
    done
    [ -n "$wayland" ] || echo "Warning: this Qt has no Wayland plugin, so the AppImage will need X11 or XWayland."

    appdir="$build/appimage/AppDir"
    output="$dist/ShotNote-$version-x86_64.AppImage"
    rm -rf "$appdir"
    # linuxdeploy does not find what the Wayland plugin loads: without a shell plugin no window opens.
    set --
    if [ -n "$wayland" ]; then
        mkdir -p "$appdir/usr/plugins"
        for plugin in "$plugins"/wayland-*; do
            [ -d "$plugin" ] || continue
            cp -R "$plugin" "$appdir/usr/plugins/"
            set -- "$@" --deploy-deps-only "$appdir/usr/plugins/$(basename "$plugin")"
        done
        [ -d "$appdir/usr/plugins/wayland-shell-integration" ] || die "no Wayland shell plugins in $plugins"
    fi
    # NO_STRIP: the bundled strip cannot read the libraries of newer distributions.
    # LD_LIBRARY_PATH: otherwise an older system Qt gets mixed in.
    # APPIMAGE_EXTRACT_AND_RUN: the tools are AppImages too, and this way need no FUSE.
    (
        export QMAKE="$qmake" NO_STRIP=1 APPIMAGE_EXTRACT_AND_RUN=1
        LD_LIBRARY_PATH="$("$qmake" -query QT_INSTALL_LIBS)${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        export LD_LIBRARY_PATH
        export LDAI_OUTPUT="$output" LDAI_RUNTIME_FILE="$tools/runtime-x86_64" LINUXDEPLOY_OUTPUT_VERSION="$version"
        if [ -n "$wayland" ]; then
            export EXTRA_PLATFORM_PLUGINS="$wayland"
        fi
        "$tools/linuxdeploy-x86_64.AppImage" --appdir "$appdir" --executable "$exe" \
            --desktop-file "$root/resources/shotnote.desktop" --icon-file "$root/resources/shotnote.png" \
            "$@" --plugin qt --output appimage
    ) >"$build/appimage/log.txt" 2>&1 || {
        tail -n 20 "$build/appimage/log.txt" >&2
        die "linuxdeploy failed. The full log is in $build/appimage/log.txt"
    }
    [ -z "$wayland" ] || [ -n "$(ls "$appdir"/usr/plugins/platforms/libqwayland*.so 2>/dev/null)" ] \
        || die "the Wayland plugin was not packed. See $build/appimage/log.txt"
    # The app would only fail when it starts, and only on the kind of session that needs the plugin.
    broken="$(find "$appdir/usr/bin" "$appdir/usr/plugins/platforms" "$appdir"/usr/plugins/wayland-* -type f \
        -exec ldd -r {} \; 2>&1 | grep -E "undefined symbol|not found" || true)"
    if [ -n "$broken" ]; then
        rm -f "$output"
        die "the packed libraries do not fit together:
$broken"
    fi
    echo "AppImage: $output ($(du -h "$output" | cut -f1))"
}

# The Print Screen key on GNOME. The settings belong to the current user.
media_keys=org.gnome.settings-daemon.plugins.media-keys
bindings_dir=/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings
our_binding="$bindings_dir/shotnote/"
# Which GNOME shortcuts gave up the key, so that "off" can restore them.
taken_keys="${XDG_STATE_HOME:-$HOME/.local/state}/shotnote/print-screen-taken"

# These edit a list as gsettings prints it, such as ['a', 'b'].
list_add() {
    case "$1" in
        *"'$2'"*) echo "$1" ;;
        "[]" | "@as []") echo "['$2']" ;;
        *) echo "${1%]}, '$2']" ;;
    esac
}

list_remove() {
    local list="$1" item="'$2'"
    list="${list//"$item, "/}"
    list="${list//", $item"/}"
    echo "${list//"$item"/}"
}

need_gnome() {
    [ "$(uname -s)" = Linux ] || die "this command is for Linux only."
    case "${XDG_CURRENT_DESKTOP:-}" in
        *GNOME*) ;;
        *) die "this is not a GNOME session. Bind Print Screen in your system settings to:
  $exe --region" ;;
    esac
    command -v gsettings >/dev/null || die "gsettings was not found."
}

shortcut_on() {
    need_gnome
    case "$exe" in
        *[\'\"\\]*) die "the path must not contain quotes or backslashes: $exe" ;;
    esac
    [ -x "$exe" ] || do_build

    local bindings path binding schema key value
    bindings="$(gsettings get "$media_keys" custom-keybindings)"
    for path in $(echo "$bindings" | grep -o "/[^']*" || true); do
        [ "$path" != "$our_binding" ] || continue
        binding="$(gsettings get "$media_keys.custom-keybinding:$path" binding)"
        [ "$binding" != "'Print'" ] || die "Print Screen is already used by your custom shortcut \
$(gsettings get "$media_keys.custom-keybinding:$path" name). Remove it in Settings > Keyboard first."
    done

    # GNOME 42 and newer use the first one, older versions the second.
    while read -r schema key; do
        value="$(gsettings get "$schema" "$key" 2>/dev/null || true)"
        case "$value" in
            "["*"'Print'"*)
                mkdir -p "$(dirname "$taken_keys")"
                echo "$schema $key" >>"$taken_keys"
                gsettings set "$schema" "$key" "$(list_remove "$value" Print)"
                ;;
        esac
    done <<EOF
org.gnome.shell.keybindings show-screenshot-ui
$media_keys screenshot
EOF

    gsettings set "$media_keys.custom-keybinding:$our_binding" name "'ShotNote'"
    gsettings set "$media_keys.custom-keybinding:$our_binding" command "\"'$exe' --region\""
    gsettings set "$media_keys.custom-keybinding:$our_binding" binding "'Print'"
    gsettings set "$media_keys" custom-keybindings "$(list_add "$bindings" "$our_binding")"
    echo "Print Screen now runs: $exe --region"
}

shortcut_off() {
    need_gnome
    local bindings schema key
    bindings="$(gsettings get "$media_keys" custom-keybindings)"
    gsettings set "$media_keys" custom-keybindings "$(list_remove "$bindings" "$our_binding")"
    gsettings reset-recursively "$media_keys.custom-keybinding:$our_binding"
    if [ -f "$taken_keys" ]; then
        while read -r schema key; do
            gsettings set "$schema" "$key" "$(list_add "$(gsettings get "$schema" "$key")" Print)"
        done <"$taken_keys"
        rm "$taken_keys"
    fi
    echo "Print Screen no longer starts ShotNote."
}

command="${1:-build}"
[ $# -eq 0 ] || shift

case "$command" in
    setup) do_setup ;;
    build) do_build ;;
    run)
        check_other_app "$@"
        [ -x "$exe" ] || do_build
        exec "$exe" "$@"
        ;;
    test)
        do_build
        ctest --test-dir "$build" --output-on-failure
        ;;
    package)
        do_build
        package="$dist"
        if [ "$(uname -s)" = Darwin ]; then
            package="$dist/ShotNote-$(app_version)"
            # A new folder every time, so no files of an older build stay in it.
            rm -rf "$package"
        fi
        cmake --install "$build" --prefix "$package"
        sign_app "$package/shotnote.app"
        echo "Package: $package"
        ;;
    appimage) do_appimage ;;
    clean) rm -rf "$build" "$dist" ;;
    shortcut)
        case "${1:-}" in
            on) shortcut_on ;;
            off) shortcut_off ;;
            *) die "use: scripts/app.sh shortcut on|off" ;;
        esac
        ;;
    help | -h | --help) usage ;;
    *)
        usage >&2
        die "unknown command: $command"
        ;;
esac
