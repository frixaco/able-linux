#!/bin/bash
# shlwapi, ole32, user32 and imm32 exports that a self-unpacking DLL resolves with GetProcAddress at
# attach time: PathFindFileName, PathRemoveFileSpec, PathFileExists, OleInitialize, RegisterDragDrop /
# RevokeDragDrop, ReleaseStgMedium, CreateIconFromResourceEx, ClipCursor with an empty rectangle and
# ImmGetCompositionFont (see tests/win32_shell_ole_probe.c). Built for x86-64 and, when the toolchain and
# libanywin32.o exist, x86.
# Usage: tests/win32_shell_ole.sh [build-dir]
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
build=${1:-$root/build}
case $build in /*) ;; *) build=$PWD/$build ;; esac
bin=$build/anywin
work=$build/win32_shell_ole
[ -x "$bin" ] || { echo "win32_shell_ole: run make first" >&2; exit 2; }
command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1 || { echo "win32_shell_ole: SKIP (no mingw)"; exit 77; }
rm -rf "$work"
mkdir -p "$work"
if command -v xvfb-run >/dev/null && command -v xdotool >/dev/null && pkg-config --exists x11; then
    cc -O2 -Wall "$root/tests/x11_drop_source.c" -o "$work/send" $(pkg-config --cflags --libs x11) || exit 1
else
    echo 'win32_shell_ole: Xdnd SKIP (needs xvfb-run, xdotool and Xlib headers)'
fi
fails=0
run() { # run ARCH RUNTIME
    local d=$work/$1 home
    mkdir -p "$d"
    $1-w64-mingw32-gcc -O1 -Wall -o "$d/probe.exe" "$root/tests/win32_shell_ole_probe.c" \
        -lshlwapi -lole32 -luser32 -lgdi32 -limm32 -lshell32 || return 1
    "$bin" "$d/probe.exe" -o "$d/probe" -r "$2" >"$d/relink.log" 2>&1 || { cat "$d/relink.log"; return 1; }
    if grep -q "not implemented" "$d/relink.log"; then
        grep "not implemented" "$d/relink.log"
        return 1
    fi
    home=$(mktemp -d "$d/home.XXXXXX")
    (
        cd "$d" || exit 1
        export HOME=$home
        if [ -x ../send ]; then
            timeout 30 xvfb-run -a bash -ec '
                ANYWIN_BACKEND=x11 TEST_XDND=1 ./probe & pid=$!
                id=$(xdotool search --sync --onlyvisible --name "anywin drop ready" | head -1)
                for bad in file://remote/tmp/music file:///tmp/bad%00name file:///tmp/bad%2 file:///tmp/%E0%80%80; do
                    rc=0
                    ../send "$id" 83 71 "$bad" || rc=$?
                    test "$rc" = 1
                done
                ../send "$id" 83 71 "$(printf "%b" "# files\r\nfile:///tmp/%C3%89t%C3%A9%201.wav\r\nfile://localhost/tmp/A+B%252\r\n")"
                wait "$pid"
            '
        else
            timeout 60 ./probe
        fi
    ) >"$d/run.log" 2>&1
    local rc=$?
    if [ $rc -ne 0 ] || ! grep -q '^done fails=0$' "$d/run.log"; then
        sed 's/^/  /' "$d/run.log"
        return 1
    fi
    echo "win32_shell_ole: $1 ok ($(grep -c '^ok ' "$d/run.log") checks)"
}
run x86_64 "$build/libanywin.o" || { echo "win32_shell_ole: x86_64 FAILED"; fails=1; }
if [ -f "$build/libanywin32.o" ] && command -v i686-w64-mingw32-gcc >/dev/null 2>&1; then
    run i686 "$build/libanywin32.o" || { echo "win32_shell_ole: i686 FAILED"; fails=1; }
else
    echo "win32_shell_ole: i686 SKIP (no libanywin32.o or no i686 mingw)"
fi
exit $fails
