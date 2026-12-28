# able-linux · Ableton Live 12 Suite on Linux

**Live 12.4.17 runs on Omarchy without Wine, Windows or Push firmware.** We opened Sets, played stereo audio, created MIDI clips with Drift and imported samples. We have not authorized the Linux build, saved a Set or exported audio. Keep Windows available for production work.

[Findings](findings.md) · [Architecture](architecture.md) · [Test results](testing.md) · [Omarchy screenshots and measurements](omarchy-12.4.17/README.md) · [Known issues](known-issues.md) · [Next experiments](roadmap.md)

![Live 12.4.17 on Omarchy with the Chuck Sutton demo in Arrangement View and the Instruments browser open](omarchy-12.4.17/live-12.4.17-instruments.png)

This independent experiment uses the official Windows Suite installer. [Install and troubleshoot](docs/LIVE.md) · [Compatibility](docs/COMPATIBILITY.md) · [FAQ](FAQ.md)

## What we verified on 28–29 December 2026

| Build | Environment | Evidence |
| --- | --- | --- |
| 12.4 | Debian 13.8 in Docker on Windows, Xvfb, Mesa software Vulkan, virtual PulseAudio sink | [Four stereo playback runs, 12 normal editor exits](testing.md). The [AddOns helper crashed on 9 of those 12 starts](logs/crashes.txt). |
| 12.4.7 | Existing Windows installation | [Import audit](logs/live-12-windows-imports.csv) only. No Linux compatibility result. |
| 12.4.17 | Omarchy 4.6.3, Hyprland/XWayland and a separate GPU-backed test display, RX 9070 XT (RADV), PipeWire-Pulse | [Three stereo demo runs and clean exits](omarchy-12.4.17/live-12.4.17-checks.txt). AddOns restarted on all three. The owner heard clean playback on wireless earbuds. |

Each Linux environment had two fresh profiles with **98 devices and 8,295 Core Library entries** each. We also checked visible Instruments results. Counts alone missed earlier empty browsers. [Open Live Set](omarchy-12.4.17/live-set-loaded.png) loaded a 15-track copy of the demo on Omarchy. An [added folder](omarchy-12.4.17/live-installed-browser.png) survived restart. [Dragging a WAV from Folio](omarchy-12.4.17/live-drop-waveform.png) created a clip with a waveform and left the source intact.

## Why the installer is enough

The [reference project](https://github.com/velkajelka/linux-native-ableton) used a Linux executable from Push firmware. The Windows media did not provide a Linux desktop executable. Instead, [our modified AnyWin runtime and relinker](architecture.md) reuse the x86-64 instructions, resolve Windows imports and relocations ahead of time, and supply Win32 behavior in C. There is no CPU emulator or run-time PE loader.

[The installer](tools/live-suite.sh) downloads a pinned extractor (stock innoextract 1.9 failed) and DXVK 3.2.1. It takes Program, Resources and the Visual C++ runtime from the owner's ZIP. Partial extraction previously omitted MIDI Remote Scripts and broke Python startup. Keep the resource tree beside the executable. DXVK translates Direct3D to Vulkan; DirectSound reaches PipeWire through the PulseAudio interface. **Live uses dynamic host libraries** for this path, unlike the static compatibility probes.

| Relink result | [12.4](logs/zip-relink.log) | 12.4.17 installed build |
| --- | ---: | ---: |
| Main ELF size, bytes | 472,990,904 | 492,823,808 |
| ELF program headers | 23 | 24 |
| Bundled DLLs | 774 | 774 |
| Imports including dependencies | 71,741 | 71,771 |
| Unimplemented imports | 442 | 450 |

These are measurements of particular builds. Check `relink.log` and `readelf -h Program/Live` in a new installation. A stub count tells us neither which functions executed nor which features work.

## What fixed the blockers

| Symptom | Finding and fix |
| --- | --- |
| Startup crashes or `ENOEXEC` | The explicit `msvcp140.dll` override supplies the real C++ runtime. `--compact` groups DLL segments and restores page protections. The installer checks that the ELF program headers fit in 4 KiB. High-address-aware allocation avoids exhausting the low address space. [Implementation map](implementation.md) |
| Helpers or devices failed to load | Relink Index, AddOns, Plugin Scanner and Web Connector as separate embedded programs. Keep `soxr.dll` reachable from Index and preserve Max's sibling DLL search paths. Waitable child handles and asynchronous UDP receive also mattered. [Build layout](architecture.md) |
| Locked database, missing folders or Undo errors | Preserve directory write access, use a separate locking descriptor for restricted regular-file handles and stop mapping an empty Windows name to the Unix root. Setting `TEMP` alone did not fix the empty path. |
| Browser showed “No Content” | Writable overlapped pipes can finish immediately. Queue partial writes in order and notify the completion port for pending writes. Configuration improved from 1/6 to 6/6 starts with copies of one profile. A hidden install path was a separate risk. [Evidence and limits](findings.md) |
| Crash on exit | A pending pipe connect could outlive its stack-backed `OVERLAPPED`. Scope `CancelIo` to the issuer, allow cross-thread `CancelIoEx` and finish cancellation before stack reuse. The [pipe probe](logs/pipe74) passed 82 checks per architecture after the stream-read fix. This does not explain every earlier crash. |
| Moving meters but silent speakers | Keep the DirectSound device ID stable. A one-frame PulseAudio prebuffer lets playback resume after a drained queue. Only synchronous multimedia timer cancellation waits for callbacks. [DirectSound checks and PCM measurements](testing.md) |
| Resize loop or tiny welcome dialog | The launcher sets a 24-pixel menu band. Separately, `runtime/x11.c` now checks for `_NET_MOVERESIZE_WINDOW` and falls back to `ConfigureWindow`. The [clipped 320 × 240 frame](omarchy-12.4.17/dxvk-original.png) became [400 × 300](omarchy-12.4.17/dxvk-patched.png); the dialog reached 512 × 479. |
| Open and Add Folder returned `0x80040154` | Live requested `IFileDialog` on `CLSID_FileOpenDialog`. The [runtime patch](patches/01-live-runtime.patch) implements COM file dialogs in `runtime/comdlg32.c` that return shell items from desktop choosers. The selected literal suffix takes precedence on save, avoiding `.alp.txt` for a text file. |
| Drops never reached Live | Xdnd v5 delivers local file URIs as copy-only OLE `CF_HDROP` data in `runtime/ole32_ole.c` on the window's thread. A Wayland source worked through XWayland. This does not establish native Wayland drop support. |

## How to reproduce and recover

**Already running Live?** Keep using your existing launcher. Updating this repository does not update an installed copy. Test new builds in a separate Linux account and a new visible directory to protect your preferences and database.

For a fresh installation, follow the [Linux prerequisites](docs/LIVE.md#install) and use your own Windows Suite ZIP:

```sh
git clone https://github.com/frixaco/able-linux.git
cd able-linux
bash tools/live-suite.sh ~/Downloads/ableton_live_suite_12.4.17_64.zip ~/live-12-suite-12.4.17
~/live-12-suite-12.4.17/live
```

The installer initializes the pinned `anywin` Git submodule automatically. The [preparation script](tools/prepare-runtime.sh) exports that revision to a fresh directory and applies our [runtime](patches/01-live-runtime.patch) and [test](patches/02-regression-tests.patch) patches there. The submodule stays unmodified. You can run the [runtime tests](roadmap.md#regression-checks) without installing Live.

The [Debian Docker recipe](repro/docker.md), [experimental probes](repro/probes/), [original status](logs/git-status.txt), [diff summary](logs/changes.txt) and [VM proposal](omarchy-setup.md) describe the earlier PC workspace. The original container and temporary profiles are gone. The Windows merge combined the source and research directories; this Linux Git history starts from their combined snapshot.

- The tested 12.4.17 ZIP was 4,460,291,350 bytes, SHA-256 `b59fcfe5559f61fdc7b5bf0b83417da5325abe215fe2f7aa85dc58ea362b8769`. The original 12.4 ZIP was 4,447,970,709 bytes, SHA-256 `740f268bcc6b2e495978eb1683f4580f45a9acb1dd9c924965d685b24614951b`. It was [missing before cleanup](cleanup.md); the cause is unknown.
- The [12.4 source kits](releases/) omit most tests and predate the Omarchy fixes. The [current build](implementation.md) includes both the early fixes and the [Omarchy changes](omarchy-12.4.17/live-12.4.17.patch). Do not apply the archived patches again.
- From the repository root run `sha256sum -c SHA256SUMS` and `(cd omarchy-12.4.17 && sha256sum -c SHA256SUMS)`. The public history omits private thread links and replaces personal paths. The guide archive has normalized ownership; the scratch inventory records its original hash. Keep installers, generated binaries, projects, raw recordings, profiles and authorization material out of Git. AnyWin's [license](LICENSE) and [notice](NOTICE) do not grant redistribution rights to Ableton's files.
