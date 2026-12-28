# Next experiments for Live on Linux

Start with the [tested builds](README.md) and [known limits](known-issues.md). Use copies of Sets. Keep all license data, profiles and media outside the repository.

1. **Owner-only milestone:** If the owner chooses to [authorize the installed build](docs/LIVE.md#local-files-and-offline-authorization), save a disposable Set containing a Drift clip and imported WAV. Quit, reopen, check the notes and sample, export stereo audio and inspect both channels. Check authorization again after reboot. Do not spend a seat on an experimental profile.
2. **AddOns:** Reproduce the helper crash in isolation. Compare SSPI A/W table availability, package lookup and credential acquisition with Windows, with and without a provider. Confirm the failing call at the matching build offset before changing any contract.
3. **Plug-ins and devices:** Verify discovery in the scanner and loading in Live separately. Start with a redistributable test VST3. Check editor input, MIDI, rendered audio, presets, automation and crash isolation; check saved state after authorization. Test Max devices, Operator, Wavetable and Simpler individually. Keep application-specific bundle lists in the installer and Win32 fixes general.
4. **Studio use:** Repeat search, preview, preset drag and fresh/warm starts. Implement input and external MIDI before testing recording, monitoring and controllers. Defer latency tuning. Later compare wired and wireless routing, count underruns over 30 minutes and test 44.1/48/96 kHz with 64–512 sample buffers where available.

## Regression checks

Start from the repository root with a fresh `build` directory. The [preparation script](tools/prepare-runtime.sh) refuses an existing destination. These checks do not require Live. Live uses only the x86-64 runtime. For both runtimes and the focused probes on Arch, check for `lib32-glibc`, `lib32-gcc-libs`, `mingw-w64-gcc`, `xorg-server-xvfb`, `xorg-xprop`, `xdotool` and Xlib headers. Check the prepared `tests/run.sh` for other tools. A missing tool can silently reduce coverage.

```sh
bash tools/prepare-runtime.sh build
cd build
make -j"$(nproc)"
test -f build/libanywin32.o
tests/no_overfit.sh
tests/k32_pipe_overlapped.sh
tests/dsound.sh
tests/x11_resize.sh
tests/win32_shell_misc.sh
tests/win32_shell_ole.sh
make test
```

The OLE probe needs a display to create its target window. Check that Xdnd actually ran. For hardware presentation, use a GPU-backed X display and the same DXVK DLLs as Live; see `tests/d3d11_dxvk.sh` in the prepared tree. Xvfb alone does not validate hardware presentation.

Compare like environments. [Debian](testing.md) recorded 106 passes, 10 failures and 16 skips. [Omarchy before the final suffix fix](omarchy-12.4.17/live-file-checks.txt) recorded 112 passes, two failures and 20 skips. The `k32_more` root-directory attribute failure also occurred on the [unmodified snapshot](omarchy-12.4.17/live-12.4.17-checks.txt). After the fix the dialog and OLE probes passed 60 and 71 checks respectively on **each** architecture. Separate x64 Vulkan and Direct3D 11 checks passed. No full post-fix suite or Live versus Wine benchmark is recorded.
