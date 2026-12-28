# able-linux

- The target is Ableton Live 12 Suite on x86-64 Linux. Use [the installer guide](docs/LIVE.md) and [the research record](README.md). The archived source kits predate the current fixes. Never reapply their patches to this tree.
- Run `bash tools/prepare-runtime.sh build` from the repository root. Runtime paths and build commands below refer to that generated directory. Keep changes in `patches/` and new probes in `tests/` at the root. Verify them with a fresh reconstruction because the installer never reads an existing build directory.
- Keep Live-specific bundling, DLL search paths and launch settings in `tools/live-suite.sh`. Implement general Win32 behavior in `runtime/`. Name files for the API area and never branch on application names.
- Keep the installer, generated installations, Sets, profiles, raw recordings, hardware codes and authorization files private. Never authorize a test profile. Use copies of Sets and a fresh visible install directory.
- Report results by Live build and environment. Distinguish a clean editor exit from a helper restart, playback from recording, and opening a Set from saving it. Keep the README and [compatibility record](docs/COMPATIBILITY.md) aligned with the evidence.

## Runtime invariants

- Keep static ELF output as the default without Wine, a prefix or a runtime PE loader. Preserve section garbage collection and the roots for embedded images, exports and initialization chains.
- Build both x86-64 and x86 after runtime changes. Use pointer-sized layouts and exact stdcall argument sizes. Check `runtime/SCOPED_SRCS32_EXCLUDE` and `runtime/SCOPED_SRCS32` for architecture-specific sources.
- Each new capability needs a regression probe under `tests/`. Run `make`, check `build/libanywin32.o`, run `tests/no_overfit.sh`, the [focused probes](roadmap.md#regression-checks) and `make test`. Report skips. A new runtime reaches Live only after reinstalling from the changed checkout.
- Keep `build*/` and executables out of Git except the existing `todo.exe` test fixture. Run `make coverage` locally when API coverage changes. The sample corpus does not measure Live compatibility.
- Preserve correctness before optimizing. Target lower memory, CPU and disk use than Wine. For performance-sensitive changes, claims and milestones, compare identical binaries on the same hardware over multiple runs. Report medians, machine, revision, RSS/PSS across processes, idle and active CPU, disk footprint, startup and measurement gaps. Never extrapolate probe numbers to Live.

## Dynamic exceptions

Keep host dependencies minimal. Before adding one, document the static alternative tried, why it failed, measured cost and removal plan. These are runtime probe results, not Live measurements.

| Path | Host dependency and reason | Measurement and remaining work |
| --- | --- | --- |
| Live graphics | DXVK needs Vulkan, glibc and XCB to reach the GPU driver and present on X11. Static Vulkan cannot initialize. | The x86-64 probe measured 3.4 MB RSS and 0.8 MB PSS for the dynamic libraries. Revisit XCB if drivers accept the runtime's own connection. |
| Audio | `libpulse-simple` connects to PulseAudio or PipeWire-Pulse. Static builds have no audio device. | Separate cost unmeasured. A static audio path would remove this dependency. |
| OpenGL | GLX needs Xlib and the host GL driver. | Separate cost unmeasured. Avoid loading a second libc. |
| Optional Steam bridge | Only `--steam` loads the host client. Keep it out of Live. | The earlier bridge measured 27,488 kB RSS and 15,782 kB PSS for the client. No static client exists. |
