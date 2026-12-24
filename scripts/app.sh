#!/usr/bin/env bash
# Builds and runs the app on Linux and macOS. Run "scripts/app.sh help" for usage.
# Works with bash 3.2, the version macOS ships.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="$root/build"
dist="$root/dist"

usage() {
    cat <<'EOF'
Usage: scripts/app.sh <command>

  build              Configure and compile into build/ (default)
  run [options]      Start the app, building it first if needed
                     Options go to the app: --region, --screen
  test               Build and run the tests
  package            Build and create a standalone copy in dist/
  clean              Delete build/ and dist/

Environment:
  QT_DIR             Qt kit, e.g. ~/Qt/6.12.0/gcc_64 or ~/Qt/6.12.0/macos
                     (default: newest in ~/Qt, then Homebrew or system Qt)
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
    newest="$(ls -d "$HOME"/Qt/6.*/"$kit" 2>/dev/null | sort -t. -k2,2n -k3,3n | tail -n 1 || true)"
    if [ -n "$newest" ]; then
        echo "$newest"
    elif [ "$kit" = macos ] && command -v brew >/dev/null; then
        brew --prefix qt 2>/dev/null || true
    fi
}

# The Qt installer puts CMake and Ninja in Tools, outside PATH.
use_qt_tools() {
    local tools="$HOME/Qt/Tools"
    PATH="$PATH:$tools/CMake/bin:$tools/CMake/CMake.app/Contents/bin:$tools/Ninja"
    export PATH
    command -v cmake >/dev/null || die "cmake was not found. Install CMake 3.21 or newer."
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
    cmake "$@"
    cmake --build "$build" --parallel "$jobs"
}

command="${1:-build}"
[ $# -eq 0 ] || shift

case "$command" in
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
    help | -h | --help) usage ;;
    *)
        usage >&2
        die "unknown command: $command"
        ;;
esac
