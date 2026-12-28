# Ableton Live 12 Suite compatibility

**Partial support.** The strongest result is Live 12.4.17 on Omarchy 4.6.3 (Arch Linux), with a Radeon RX 9070 XT, RADV, XWayland and PipeWire-Pulse. Tests used Hyprland and a separate GPU-backed XWayland display. [Setup instructions](LIVE.md) · [Test record](../research/omarchy-12.4.17/README.md)

## Live 12.4.17 on Arch

| Area | Observed result | Limit |
| --- | --- | --- |
| Editor | [Opened a 15-track demo Set](../research/omarchy-12.4.17/live-set-loaded.png). Three demo runs exited normally. | AddOns crashed and restarted on all three. Learn View needs WebView2. |
| Library | Two fresh profiles each indexed 98 devices and 8,295 entries. Instruments appeared in the browser. | Indexing a device doesn't prove it plays. Some Max extensions were missing. |
| Audio | [Stereo playback](../research/omarchy-12.4.17/live-12.4.17-checks.txt) at 44.1 kHz and short checks at 48 kHz. | No input device. Recording, monitoring and latency remain untested. |
| MIDI | Drift played from the computer keyboard. Four bars at 120 BPM produced 16 note attacks. | No external MIDI ports appeared. |
| Files | [Open Set, Add Folder and WAV drops](../research/omarchy-12.4.17/live-file-checks.txt) worked. The sample folder survived a restart. | Local file copies over XWayland only. |
| Licensing | Live saved offline instructions and rejected an invalid authorization file. | No real activation, Set save, reopen of a saved edit or audio export tested. |
| Plug-ins | The installer includes the scanner. | Third-party discovery, loading, playback and state recall remain unverified. |

## Other versions

Live 12.4 on Debian 13 in Docker used Xvfb, software Vulkan and a virtual PulseAudio sink. [Four playback runs and twelve normal editor exits](../research/testing.md) established a baseline. Those runs did not exercise physical audio hardware. The 12.4.7 [Windows import inventory](../research/logs/live-12-windows-imports.csv) contains no Linux run.

See [known issues](../research/known-issues.md) for failure details and the [roadmap](../research/roadmap.md) for the next tests.
