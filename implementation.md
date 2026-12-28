# Implementation and recovery

Run `bash tools/prepare-runtime.sh build` from the repository root to inspect the source without installing Live. Paths below refer to that generated tree. The installer prepares its own temporary copy. Editing `build/` alone will not change the next installation.

The `anywin` submodule pins the original AnyWin revision `7d426fbbffe4546d0f925fcef544d3aa2799cf55`. The script exports that commit, applies the [runtime](patches/01-live-runtime.patch) and [test](patches/02-regression-tests.patch) patches and copies the [new probes](tests/). It does not use the submodule's working files or the historical Debian patches. When changing the pin, update the source ZIP fallback in [prepare-runtime.sh](tools/prepare-runtime.sh) too.

| Area | Mechanism and test focus |
|---|---|
| `tool/anywin.c`, `runtime/modules.c`, `modmap.h`, `modtab.h` | Compact ELF layout, explicit DLL overrides, relative search paths, child image mapping and page protections. Check `dll_basic` and `k32_memlayout`. |
| `k32_lowmem.c`, `k32_stack.c`, `k32_timer.c` | Honor high-address support, allow stack allocation beyond low memory, wait only for synchronous multimedia timer cancellation. |
| `k32_fs.c`, `sync.c`, `k32_proc.c`, `shell_exec.c`, `util.c` | Directory attributes, byte locks on restricted file handles for database access, path handling and waitable child handles. |
| `k32_fileov.c`, `k32_pipe.c`, `k32_pipex.c`, `stk_kernel.c` | Complete a socket write immediately when possible. Queue remaining bytes in order. Pending writes still post completion when immediate success notifications are skipped. Scope `CancelIo` to the issuing thread on pipe connects and stream requests. Wait for connect completion before reusing the stack. `CancelIoEx` can target other threads. Serialize closing the cancellation descriptor with cancellation. |
| `dsound.c`, `winmm.c`, `ws2_io.c`, `stk_net.c` | Stable audio device identity, output after queue drain, asynchronous datagram reads with sender address. |
| `ole32_ole.c`, `menu_bar.c`, `user32_sys.c`, `shlwapi.c`, CRT and kernel helpers | Clipboard data object, menus and desktop timing, natural order, string/numeric conversions and memory operations. |

Keep runtime behavior general. The installation-specific choices belong in `tools/live-suite.sh`. Rebuild both architectures and run the probes before relinking. [Historical probe sources](repro/probes/) include the DPI test, manifest, GDB commands and old index harness. Addresses, line numbers and `/tmp/h59` in these are historical, not stable interfaces.

## Historical Debian snapshot only

The two Linux distributions are **installer source kits**, not full repository backups. Both contain the guide as README.md. The 269-file guided kit adds only `docs/LIVE.md` to the original 268 files. The original kit was unpacked, built and pipe-tested. All common file contents were compared. Neither kit contains the entire regression suite.

For a full reconstruction use a fresh checkout at the base above. Never apply the patch over the working tree. From the fresh checkout, with `notes` set to the absolute directory containing this file:

```sh
(cd "$notes/releases" && sha256sum -c SHA256SUMS)
git apply --check "$notes/releases/tracked.patch"
git apply "$notes/releases/tracked.patch"
tar -xzf "$notes/releases/new-files.tar.gz"
git status --short
```

Verified on Windows by applying the patch to a separate `git archive HEAD` extraction and unpacking the seven new files. All 748 present tracked and untracked file contents matched, as did the five deletions. Windows tar lost executable bits on four edited test scripts. Use a Linux Git checkout for modes. The snapshot preserves 53 tracked changes and seven new files. No commits or pushes were made.
