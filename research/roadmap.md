# Next experiments

1. Reproduce the AddOns failure with an isolated SSPI client. Check both interface variants and package lookup with and without a provider against Windows. Separate table availability from credential acquisition. Preserve verification and existing contracts until reviewed.
2. Repeat fresh and warm starts, playback and File → Exit. Record helper and parent status separately. Test search, preview, drag, custom folders, Wavetable, Operator, Drift, Simpler and Max devices. Trace the folder dialog independently of indexing.
3. Use the [Omarchy plan](omarchy-setup.md) on a real GPU. Record driver, renderer, display and audio routing. Compare a hardware device with the virtual baseline. Test 44.1/48/96 kHz and 64/128/256/512 samples where supported. Check input, monitoring, recording, MIDI and 30 minutes of playback with underrun counts.
4. Test owner-supplied third-party VST3 devices separately. Only the owner should authorize on the intended machine. Then test save, reopen and export on copies. Never put credentials or projects into the source kits.
5. Triage the ten baseline failures and skipped toolchains separately. Rebuild both runtimes and compare complete suite results on each change. No speed comparison with Wine was performed here.
