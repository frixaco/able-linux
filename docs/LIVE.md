# Install Ableton Live 12 Suite on Linux

Use your own Windows Suite installer on x86-64 Linux. The `able-linux` build script extracts Live and the Core Library, builds the runtime and creates a launcher. You don't need Wine, Push firmware or a Windows installation.

**Use this checkout for 12.4.17.** The [research record](../README.md) explains which fixes are in this build, where the evidence lives and what remains untested. The older 12.4 source kits predate the XWayland and file-dialog fixes.

## Install

Use a Linux desktop with X11 or XWayland, a Vulkan driver and PulseAudio or PipeWire with `pipewire-pulse`. Allow 20 GB of free space for extraction, linking and the first library scan. On Debian 13, install these packages:

```sh
sudo apt install git build-essential binutils ca-certificates curl unzip cabextract liblzma5 libbz2-1.0 zlib1g libpulse0 libvulkan1 libxcb1 libx11-6 libgl1
```

On Arch or Omarchy, run the build in your desktop session. Keep the Vulkan driver for your GPU and `pipewire-pulse` if you're using PipeWire. Install any missing build and extraction tools:

```sh
sudo pacman -S --needed git base-devel curl unzip cabextract
```

Run these commands as your desktop user from the `able-linux` directory. The installer initializes the pinned AnyWin submodule on first use. If you downloaded the `able-linux` source ZIP instead, it fetches the same revision into temporary storage. Use your original Windows Suite ZIP. You can also pass the installer EXE if all its BIN files are beside it.

```sh
bash tools/live-suite.sh ~/Downloads/ableton_live_suite_12.4.17_64.zip ~/live-12-suite-12.4.17
~/live-12-suite-12.4.17/live
```

Use the actual ZIP filename. The installer downloads and checks pinned versions of innoextract and DXVK. It takes Live, the Core Library, Max, devices, helper programs and the Microsoft runtime from your download. It prints the launcher path when ready. A second argument selects a new installation directory. Avoid hidden directories such as `.local`: the indexer can skip the Core Library there. Existing directories are never replaced.

Start without a Set the first time. Live sets up the Core Library and opens its demo automatically. The scan can stay at 100% for several minutes. Wait for it to finish, then check **Instruments** for Analog, Collision and Drift. Use **File → Open Live Set** (Ctrl+O) on a copy of a Set. Keep the installed files private.

For a playback check, choose **Authorize later** and press Space once the demo opens. To play it again after the first run, quit Live and run:

```sh
~/live-12-suite-12.4.17/live "$HOME/live-12-suite-12.4.17/Resources/Core Library/Lessons/Demo Songs/Chuck Sutton - Patience (Live 12 Suite Demo).als"
```

If Learn View asks for WebView2, close that panel. For sound, check **Settings → Audio → MME/DirectX → Anywin Audio Output DX** and the output assigned to `anywin` in the desktop mixer.

## Troubleshooting

- **No sound on headphones:** While Live plays, check `wpctl status` and `pactl list sink-inputs`. In the Bluetooth test the stream stayed on HDMI until the earbuds reconnected. Both channels then followed the A2DP stereo output without a configuration change. An active meter alone doesn't prove sound reached the output.
- **Empty browser:** Check for `Configure: FactoryPacks` in `~/.config/Ableton/Live 12.4.17/Preferences/Indexer.txt` and verify actual Instruments results after the scan. The first statistics can show zero devices. The database is under `~/.local/share/Ableton/Live Database/`. Do not edit it to populate the browser.
- **Crash or restart:** Check `Log.txt` beside `Indexer.txt` for the editor's `GlobalExit(): End (0)` separately from AddOns restart messages. The installation's `relink.log` lists build-time warnings. Keep all raw logs private.
- **Testing a new build:** Keep the previous installation intact. Use a disposable Linux account and a new visible destination. Two installations under one account can share preferences and databases. Never authorize a test profile. You can also [build and test just the runtime](../roadmap.md#regression-checks) without installing or launching Live.

## Local files and offline authorization

Use **Add Folder** under Places to index a sample directory, or drag a local WAV from Folio into the empty area in Session View. The X11/XWayland drop target accepts local files as copies. Open, folder and save dialogs use Zenity or KDialog if available. With neither installed, a desktop session with Python 3, PyGObject and GTK 3 can use the system file picker through the desktop portal. Omarchy opened Folio here. Without a chooser, you can still launch Live with an `.als` path as above.

**Authorization, saving Sets and exporting audio have not been verified.** Choosing **Authorize later** disables saving and exporting. If you choose to spend a license authorization, follow [Ableton's offline instructions](https://help.ableton.com/hc/en-us/articles/360000573444-Authorizing-Live-Offline) from the Linux installation you plan to use. Choose **No Internet on this computer**, enter the displayed hardware code in your Ableton account and drag the downloaded `.auz` from Folio onto the authorization dialog. Ctrl+O tries to open it as a Set. Keep the code, file and saved instructions private. Ableton disables Packs downloads and updates in Live's Browser when authorized offline.

## Test limits

On Omarchy 4.6.3, Live 12.4.17 opened under Hyprland/XWayland with DXVK 3.2.1 on a Radeon RX 9070 XT (RADV). On a separate GPU-backed XWayland display, two fresh profiles indexed 98 devices and 8,295 Core Library entries each. Three launches, including one with the demo filename, produced distinct stereo channels at 44.1 kHz on the onboard analog PipeWire output and exited through File → Quit with status 0. Drift produced notes from Live's computer keyboard on a new MIDI track. Short 48 kHz playback checks also produced stereo output. The owner heard clean playback on wireless earbuds. Latency was not measured.

A fourth launch with networking isolated retained the 48 kHz setting. In a blank Set, a four-note Drift clip played in Session View. Copying it into Arrangement View and duplicating it across four bars at 120 BPM produced 16 note attacks, about half a second apart, with silence before and after.

With networking isolated, **Open Live Set** loaded a copy of the 15-track demo. **Add Folder** indexed a WAV that remained visible after a restart. Dragging a WAV with a space and an accented character in its name from Folio created an audio track and clip with a waveform. The source file stayed intact. Two launches saved identical offline instructions. Live rejected a deliberately invalid `.auz` dropped on the welcome dialog with “Failed to process .auz file.” This checks delivery only. No license was submitted.

Live 12.4 opened the editor and played the Suite demo through a virtual stereo output at 44.1 kHz. The official offline dialog displayed a hardware code.

On Debian 13 with Xvfb, two fresh profiles each registered six places, 98 devices and 8,295 Core Library entries. Both displayed instruments in the browser. The ZIP installation played the Chuck Sutton demo and exited through File → Exit three times in a row. Eight shorter launches with existing profile data also exited normally. Earlier builds sometimes showed an empty browser or crashed on exit. These runs do not rule out intermittent failures.

The AddOns helper crashed and restarted independently of the editor on all three 12.4.17 demo runs. Learn View needs WebView2. The demo loads Max externals, but some optional extensions are missing. Live reported no audio input and no external MIDI ports. Recording, hardware MIDI, third-party plug-ins, saving and exporting remain unverified. This is a test build, not a production workstation.
