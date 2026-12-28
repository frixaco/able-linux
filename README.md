# able-linux · Ableton Live 12 Suite on Linux

**Run Live from your own Windows Suite installer on x86-64 Linux.** No Wine, Windows installation or Push firmware required. This is an independent experiment, not an official Ableton release.

On Arch Linux we opened a 15-track Set, played the demo in stereo, wrote a MIDI clip with Drift and dragged a WAV into Session View. **Authorization, saving Sets and exporting audio are still unverified.** Use copies of your projects.

![Live 12.4.17 on Omarchy with the Chuck Sutton demo in Arrangement View and the Instruments browser open](research/omarchy-12.4.17/live-12.4.17-instruments.png)

[Installation and troubleshooting](docs/LIVE.md) · [Compatibility](docs/COMPATIBILITY.md) · [Screenshots and measurements](research/omarchy-12.4.17/README.md) · [FAQ](FAQ.md)

## Try the demo

You need your original Live 12 Suite Windows ZIP, about 20 GB free, X11 or XWayland, Vulkan and PulseAudio or PipeWire with `pipewire-pulse`. Install the [build dependencies](docs/LIVE.md#install) first. Run these commands as your desktop user, adjusting the ZIP filename if needed:

```sh
git clone https://github.com/frixaco/able-linux.git
cd able-linux
bash tools/live-suite.sh ~/Downloads/ableton_live_suite_12.4.17_64.zip ~/live-12-suite-12.4.17
~/live-12-suite-12.4.17/live
```

Choose a new, visible destination directory. The installer refuses to overwrite an existing one, and Live can skip the Core Library inside hidden folders.

On first launch choose **Authorize later**, wait for the library scan to finish, then press Space in the demo. If the meters move but you hear nothing, check [audio routing](docs/LIVE.md#troubleshooting). This mode disables saving and exporting.

## What works today

| Workflow | Live 12.4.17 on Omarchy |
| --- | --- |
| Browse instruments | Two fresh profiles each indexed 98 devices and 8,295 Core Library entries. |
| Write MIDI | Played Drift from the computer keyboard and repeated a [four-note clip](research/omarchy-12.4.17/live-12.4.17-clip.png) across [four bars](research/omarchy-12.4.17/live-12.4.17-arrangement.png). |
| Import samples | Added a folder that survived restart. [Dropping a WAV](research/omarchy-12.4.17/live-drop-waveform.png) created a track and waveform without changing the original file. |
| Play audio | Stereo output at 44.1 and 48 kHz. Latency hasn't been measured. |
| Record and use controllers | Live detected no audio input or external MIDI ports. Third-party plug-ins remain unverified. |

The AddOns helper crashed and restarted on all three demo runs, even though the editor exited cleanly. See the [known issues](research/known-issues.md) and [next experiments](research/roadmap.md) before relying on a workflow.

## How it works

The [installer](tools/live-suite.sh) extracts Live, its devices, helpers and Core Library. It builds this checkout's modified AnyWin relinker and Win32 runtime, then turns the Windows executable and its dependencies into a Linux ELF. The original x86-64 instructions run directly. DXVK translates Direct3D to Vulkan, and DirectSound sends audio through the PulseAudio interface.

Getting from a launchable editor to a playable Set took fixes to the indexer's pipes, audio buffering, XWayland resizing, file dialogs and drag-and-drop. The [research record](research/README.md) connects each failure to its fix and test evidence. The [build walkthrough](research/architecture.md) traces the installer from the ZIP to the running editor.

## License and credits

This project builds on AnyWin. Keep the [Apache 2.0 license](LICENSE) and [attribution notice](NOTICE) with the code. Ableton Live, its library and third-party components retain their own licenses. This repository does not provide Live or a license. Keep your installer, generated installation and authorization files private.
