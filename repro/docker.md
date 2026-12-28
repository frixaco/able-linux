# Recreate the Debian lab on the PC

The commands below use the [original full-source layout](https://github.com/frixaco/able-linux/tree/49183661460199a94be1ca2f7e9e1024ac97f1a3) for the 12.4 experiment. For the current patch-based layout use the [runtime checks](../roadmap.md#regression-checks) or [installer guide](../docs/LIVE.md).

Docker Desktop, WSL2 x86-64, Debian 13.8. The tag was `debian:trixie-slim`, digest `debian@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979`. [Package versions](../logs/packages.tsv), [apt commands from history](apt.sh), [environment](../logs/environment.txt). The test used Mesa llvmpipe CPU rendering and a virtual stereo sink. Allow extra storage for multiple builds and profiles. `/work` is volatile and disappears on stop.

## Historical launch, PowerShell

```powershell
docker run -d --name live-linux --init --tmpfs /work:rw,exec,size=10500m --shm-size 384m --mount 'type=bind,src=C:\Users\Example\stuff\code\able-linux,dst=/source,readonly' --mount 'type=bind,src=C:\Users\Example\.amp\in\live-linux,dst=/inputs,readonly' --mount 'type=bind,src=D:\ableton_live_suite_12.4_64,dst=/installer,readonly' --mount 'type=bind,src=D:\ableton_live_suite_12.4_64.zip,dst=/suite.zip,readonly' -e DISPLAY=:91 -e DEBIAN_FRONTEND=noninteractive -w /work debian:trixie-slim tail -f /dev/null
```

The `/inputs` scratch folder was removed. The `/installer` mount served earlier EXE/BIN trials. Neither is needed for ZIP installation. The original ZIP was missing before cleanup. Restore the official 12.4 ZIP or update the bind source to its verified location first. We tested 12.4.17 [on Omarchy](../docs/LIVE.md), not in this container. Use this equivalent recipe for a new run from this directory. The steps consolidate the recorded commands, not a second clean-room installation.

```powershell
docker run -d --name live-linux --init --tmpfs /work:rw,exec,size=10500m --shm-size 384m --mount 'type=bind,src=C:\Users\Example\stuff\code\able-linux,dst=/source,readonly' --mount 'type=bind,src=D:\ableton_live_suite_12.4_64.zip,dst=/suite.zip,readonly' -e DISPLAY=:91 -e DEBIAN_FRONTEND=noninteractive -w /work debian:trixie-slim tail -f /dev/null
docker cp ./apt.sh live-linux:/tmp/apt.sh
docker exec live-linux bash -ec 'apt-get update; bash -e /tmp/apt.sh; useradd -m -u 1000 -s /bin/bash linux; install -d -o linux -g linux /work/src; install -d -m 700 -o linux -g linux /run/user/1000'
docker cp "$HOME\AppData\Local\mise\installs\npm-agent-desktop\latest\node_modules\agent-desktop\bin\agent-desktop-linux-x64" live-linux:/usr/local/bin/agent-desktop
docker exec live-linux chmod +x /usr/local/bin/agent-desktop
docker exec -u linux live-linux bash -ec 'cp -r /source/{runtime,tests,tool,tools,Makefile,todo.exe} /work/src/; chmod +x /work/src/tests/*.sh; agent-desktop --version'
docker exec -d -u linux live-linux Xvfb :91 -screen 0 1440x900x24 -nolisten tcp -noreset
docker exec -u linux live-linux bash -ec 'pulseaudio --start --exit-idle-time=-1; pactl list short sinks; xdpyinfo | head -5; vulkaninfo --summary; dbus-daemon --session --fork --print-address=1 > /tmp/desktop-bus'
```

The recorded agent-desktop was 1.4.1. Check its digest against the environment log before use. No access to the host desktop is necessary.

## Build and test from PowerShell

```powershell
docker exec -u linux -w /work/src live-linux bash -ec 'make -j12; file build/libanywin{,32}.o; bash tests/k32_pipe_overlapped.sh; i686-w64-mingw32-gcc -O1 -Wall -o /tmp/p74.exe tests/k32_pipe_overlapped_probe.c; build/anywin /tmp/p74.exe -o /tmp/p74; /tmp/p74'
docker exec -u linux -w /work/src live-linux bash -c 'make test > /tmp/regress74 2>&1; rc=$?; tail /tmp/regress74; exit $rc'
docker exec -u linux -w /work/src live-linux bash -ec 'export PULSE_SERVER=unix:$(ls /tmp/pulse-*/native | head -1); bash tests/dsound.sh'
docker exec -u linux -e HOME=/tmp/fresh73 live-linux bash -ec 'mkdir "$HOME"; bash /source/tools/live-suite.sh /suite.zip > /tmp/install73.log 2>&1; tail /tmp/install73.log'
```

Run the installer only once per new destination. The final suite ran in `/tmp/src74` to avoid overwriting `/work/src` while its earlier suite ran. The runtime, tests and relinker matched. The isolated tree had older generated coverage statistics. The coverage file in the PC repo is authoritative.

## Launch and observe

Open two shells with `docker exec -it -u linux live-linux bash`. Set this environment in each. Use a clean HOME for another first launch. The launcher sets ANYWIN_MENUBAR_HEIGHT itself.

```bash
export HOME=/tmp/fresh73 DISPLAY=:91 LP_NUM_THREADS=2 XDG_RUNTIME_DIR=/run/user/1000
export DBUS_SESSION_BUS_ADDRESS=$(cat /tmp/desktop-bus) PULSE_SERVER=unix:$(ls /tmp/pulse-*/native | head -1)
app=/tmp/fresh73/live-12-suite
p="$HOME/.config/Ableton/Live 12.4/Preferences"
```

First shell: `"$app/live"; echo $?`. For an explicit demo launch after exit: `"$app/live" "$app"/Resources/Core*/Lessons/Demo*/*Suite*.als; echo $?`. Second shell:

```bash
xwininfo -root -tree
agent-desktop screenshot --screen 0 /tmp/screen.png
grep -E 'StartLibraryRescan|GlobalExit\(\): End|Sample Rate:' "$p/Log.txt"
grep -E 'Configure: FactoryPacks|Places count|Devices:' "$p/Indexer.txt"
pactl list short sink-inputs
timeout 4 parec -d auto_null.monitor --format=s16le --rate=44100 --channels=2 > /tmp/playing.raw
```

Timeout 124 is expected for a bounded capture. Inspect the UI before each `agent-desktop mouse-click --headed --xy X,Y`. At 1440×900 with the 800×644 editor at +320+138, historical clicks were Authorize later 858,656, Instruments 358,367, Play 881,179, Stop 904,179, File 335,151, Exit 358,547. Only discard a disposable demo. Do not automate authorization. Compare idle, playing and stopped samples. Delete raw audio after measurement.

```bash
python3 - <<'PY'
import array, math
a = array.array('h', open('/tmp/playing.raw','rb').read())
print(len(a)//2, [(max(map(abs,x)), math.sqrt(sum(v*v for v in x)/len(x))) for x in (a[::2],a[1::2])], sum(l!=r for l,r in zip(a[::2],a[1::2])))
PY
```

After normal exit, use Python sqlite3 in read-only URI mode on `$HOME/.local/share/Ableton/Live Database/Live-files-12300.db`. Count places, devices and files separately. The following query produced the Core Library column of [library.csv](../logs/library.csv):

```sql
SELECT count(*) FROM places JOIN files ON files.place_id=places.file_id WHERE places.name='Core Library';
```

The eight short runs used a separate `xvfb-run -a -s '-screen 0 1440x900x24 -noreset'` session looping `timeout 60 bash /tmp/index-check.sh Live74 cycle74-$i` for i=1..8. The [archived harness](probes/index-check.sh) needs a disposable initialized template and rebuilt executable at its historical paths. It copies profile data, so never use the owner's real profile. Preserve only sanitized results before removing the exact test container.
