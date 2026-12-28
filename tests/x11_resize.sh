#!/bin/bash
# Advertise an EWMH window manager without support for programmatic move/resize.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
work=${1:-$root/build}/tests/x11_resize
for tool in xvfb-run xprop; do
    command -v "$tool" >/dev/null || { echo "SKIP (no $tool)"; exit 77; }
done
mkdir -p "$work"
cc -O2 -Wall -I"$root/runtime" "$root/tests/x11_resize.c" "$root/tests/itrace_stub.c" \
    "$root/runtime/x11.c" "$root/runtime/keys.c" -o "$work/probe" -pthread
# Keep the root properties when xprop disconnects before the probe starts.
timeout 10 xvfb-run -a -s '-screen 0 800x600x24 -noreset' sh -ec '
    xprop -root -f _NET_SUPPORTING_WM_CHECK 32x -set _NET_SUPPORTING_WM_CHECK 1
    xprop -root -f _NET_SUPPORTED 32a -set _NET_SUPPORTED _NET_WM_MOVERESIZE
    exec "$1"
' sh "$work/probe"
