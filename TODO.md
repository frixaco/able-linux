# Which Linux build can replace Live on Windows?

Compare [Push-based Live](https://github.com/velkajelka/linux-native-ableton) and [able-linux](README.md) against official Windows Live on the same dual-boot PC. The primary performance measure is **the largest workload that plays without glitches at a measured latency**. A fast build that loses work is out.

## First session: establish a fair baseline

- [ ] Leave the working Linux installation and profile alone. Use separate installation directories, isolated accounts and copies of Sets. Keep installers, licenses, projects, raw recordings and profiles outside Git. Never authorize a disposable profile.
- [ ] Target Live 12.4.17 Suite on all three systems. Verify the actual engine builds, including the Push update. Record versions, revisions, OS, drivers, CPU, RX 9070 XT, power settings, audio backend and routing. Flag mismatches before comparing numbers.
- [ ] Use the same wired audio interface, 48 kHz, sample library, plug-in versions and project files. Start at 256 samples where supported. Record the actual buffer and measured latency, not just the setting in Live.
- [ ] Open the same demo and a representative production Set. Check for missing devices or samples, verify both output channels and record helper crashes separately from editor exits. A missing instrument invalidates a CPU comparison.
- [ ] Run a first Drift workload on all three builds. Repeat each measurement at least three times, report medians and keep cold starts separate from warm runs. Record what blocked any missing result.

## Audio load and latency

- [ ] Prepare identical Sets for 100 streaming audio tracks, 100 Drift instances, 50 Wavetable instances, 100 effects chains, one heavy serial chain, an automated Arrangement and a large sample library. Keep the same notes, presets, routing and active voices.
- [ ] Sweep 64, 128, 256, 512 and 1,024 samples where supported. Increase load until playback breaks, then confirm the highest clean load over 30 minutes. Count audible glitches and backend underruns separately. Record Live's meter, total process CPU, memory, temperature and throttling.
- [ ] Measure MIDI-to-sound, monitored input-to-output and physical audio round-trip latency with a loopback cable. Report milliseconds and jitter. At 48 kHz a 256-sample buffer lasts 5.33 ms, which is only one buffer, not the round trip.
- [ ] Check whether either build exposes no capture or MIDI ports. Mark unavailable paths as unsupported, never as zero latency. See [known limits](known-issues.md).

## Audio correctness and project compatibility

- [ ] Where authorized, render the same deterministic Set twice on Windows first. Disable dither, randomized modulation and normalization. Match sample rate, range and bit depth on Linux. Compare repeatability, sample offsets, null residuals, peaks, RMS, spectrum, automation timing, gaps and missing audio.
- [ ] For each workflow below, record **pass, partial, fail, unsupported or untested** for each build. Keep published claims separate from observed results. Prioritize real projects and Serum 2.

| Workflow | Windows | Push-based | able-linux |
| --- | --- | --- | --- |
| Editor, demo, Core Library and instrument browser | | | |
| MIDI editing, Session and Arrangement playback, WAV drops | | | |
| Authorization, save, quit, reopen and verify edits | | | |
| WAV and MP3 export, audio integrity | | | |
| Recording, monitoring and external MIDI | | | |
| Serum 2: scan, load, play, automate, recall preset and state | | | |
| Linux VST3, Windows VST3 with or without a bridge, VST2 | | | |
| Max for Live, video export, high DPI and multiple monitors | | | |
| Crash recovery and project integrity | | | |

Only the owner can choose to authorize an intended installation. Until then, leave license-dependent checks untested. Follow the [save and reopen procedure](roadmap.md) with a disposable Set containing a Drift clip and imported WAV.

## Responsiveness and reliability

- [ ] Time startup, Set loading, browser searches, preset changes and plug-in windows. Measure scrolling, zooming, MIDI editing and input response. Report median and 99th-percentile frame times, GPU use and VRAM.
- [ ] Run 50 launch/exit cycles, 50 Set open/close cycles, 100 authorized save/reopen cycles and four hours of continuous playback. Repeat sample imports, preset changes, plug-in loads, audio reconnects, suspend/resume and recovery on copies only.
- [ ] Track crashes, hangs, orphan processes, memory growth and lost edits. Stop on corruption and preserve the failing copy privately.

## Decide which build to use

**Production requires verified saving, reopening, exporting and correct audio. Reproducible project corruption disqualifies a build.** If neither qualifies, keep Windows for production and list the blockers.

- [ ] Score each category out of 10 against the Windows baseline: audio performance 25%, feature and plug-in compatibility 25%, stability 20%, latency 15%, UI responsiveness 10%, installation and maintenance 5%. Leave the total provisional if evidence is missing.
- [ ] Report the measurements, unsupported workflows and trade-offs alongside the score. Test the hypothesis that raw DSP performance is similar but audio delivery and desktop integration differ. Don't assume a winner from the architecture.
