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

usage() {
    cat <<'EOF'
Usage: scripts/app.sh <command>

  setup              Download Qt into QT_ROOT if it is missing. Needs no Qt
                     account. On macOS it uses Homebrew instead
  build              Configure and compile into build/ (default)
                     Closes the running app; it asks about an unsaved image first
  run [options]      Start the app, building it first if needed
                     Options go to the app: --region, --screen
  test               Build and run the tests
  package            Build and create a standalone copy in dist/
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
        [ -x "$exe" ] || do_build
        exec "$exe" "$@"
        ;;
    test)
        do_build
        ctest --test-dir "$build" --output-on-failure
        ;;
    package)
        do_build
        cmake --install "$build" --prefix "$dist"
        echo "Package: $dist"
        ;;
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
