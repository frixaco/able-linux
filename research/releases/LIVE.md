# Live 12 Suite on Linux

This experimental build of [AnyWin](https://github.com/gringoestrangeiro/anywin) relinks the Windows version of Live into an x86-64 Linux ELF. It uses AnyWin's Win32 implementations and DXVK. It needs no Wine, Push firmware or Windows installation. It is not an official Ableton port.

## Install

Use a Linux desktop with X11 or XWayland, a Vulkan driver and PulseAudio or PipeWire with `pipewire-pulse`. Allow 20 GB of free space for extraction, linking and the first library scan. On Debian 13, install these packages:

```sh
sudo apt install build-essential binutils ca-certificates curl unzip cabextract liblzma5 libbz2-1.0 zlib1g libpulse0 libvulkan1 libxcb1 libx11-6 libgl1
```

Run these commands as your desktop user from the extracted source directory. Use your original Windows Suite ZIP. You can also pass the installer EXE if all its BIN files are beside it.

```sh
bash tools/live-suite.sh ~/Downloads/ableton_live_suite_12.4_64.zip
~/live-12-suite/live
```

Use the actual ZIP filename. The installer downloads and checks pinned versions of innoextract and DXVK. It takes Live, the Core Library, Max, devices, helper programs and the Microsoft runtime from your download. It prints the launcher path when ready. A second argument selects a new installation directory. Avoid hidden directories such as `.local`: the indexer can skip the Core Library there. Existing directories are never replaced.

Start without a Set the first time. Live sets up the Core Library and opens its demo automatically. The scan can stay at 100% for several minutes. Wait for it to finish, then check **Instruments** for Analog, Collision and Drift. To open an existing Set, close Live, then pass its `.als` filename to the launcher. Test on a copy. Keep the installed files private.

## Test limits

Live 12.4 opened the editor and played the Suite demo through a virtual stereo output at 44.1 kHz. The official offline dialog displayed a hardware code. **Authorization was not completed.** Choosing **Authorize later** disables saving and exporting. Follow [Ableton's offline instructions](https://help.ableton.com/hc/en-us/articles/360000573444-Authorizing-Live-Offline) on the machine you intend to use. Activation can use a license seat.

On Debian 13 with Xvfb, two fresh profiles each registered six places, 98 devices and 8,295 Core Library entries. Both displayed instruments in the browser. The ZIP installation played the Chuck Sutton demo and exited through File → Exit three times in a row. Eight shorter launches with existing profile data also exited normally. Earlier builds sometimes showed an empty browser or crashed on exit. These runs do not rule out intermittent failures.

The AddOns helper can crash independently of the editor. Online add-ons and Add Folder do not work. Learn View needs WebView2. The demo loads Max externals, but some optional extensions are missing. Physical audio, MIDI, third-party plug-ins and a hardware GPU remain unverified. This is a test build, not a production workstation.
