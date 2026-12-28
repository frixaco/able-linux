#!/bin/bash
set -eu
exe=$1
trial=$2
export HOME=/tmp/$trial LP_NUM_THREADS=2 PULSE_SERVER=unix:$(ls /tmp/pulse-*/native|head -1) ANYWIN_MENUBAR_HEIGHT=24
export DBUS_SESSION_BUS_ADDRESS=$(cat /tmp/desktop-bus) XDG_RUNTIME_DIR=/run/user/1000
mkdir "$HOME"
cp -a /tmp/h59/{.anywin,.config,.local,Documents} "$HOME/"
cd /tmp/h59/live-12-suite/Program
p="$HOME/.config/Ableton/Live 12.4/Preferences"
offset=$(wc -c <"$p/Log.txt")
if [[ $exe == Live71 ]]; then
    gdb -batch -q -x /tmp/libtrace.gdb "./$exe" >"/tmp/$trial.log" 2>&1 &
else
    "./$exe" >"/tmp/$trial.log" 2>&1 &
fi
pid=$!
click() { agent-desktop mouse-click --headed --xy "$1" >/dev/null; }
for i in {1..160}; do
    if xwininfo -root -tree | grep -q '512x479+464+211'; then break; fi
    sleep .2
done
xwininfo -root -tree |grep -q '512x479+464+211' || { tail -4 "/tmp/$trial.log"; exit 1; }
click 858,656
for i in {1..140}; do
    if tail -c +$((offset+1)) "$p/Log.txt" |grep -q StartLibraryRescan; then break; fi
    sleep .2
done
sleep 1
echo "$trial: $(grep -c 'Configure: FactoryPacks' "$p/Indexer.txt") configurations, $(tail -c +$((offset+1)) "$p/Log.txt" |grep -c StartLibraryRescan) rescans"
grep 'Places count:' "$p/Indexer.txt"|tail -1
click 335,151
sleep .4
click 358,547
sleep .6
if tail -5 "$p/Log.txt"|grep -q 'Changes will be lost'; then click 672,478; fi
wait "$pid"
