# Live 12.4.17 compatibility limits

## Saving and export need an owner test

We used **Authorize later**. The chooser saved offline instructions twice and an invalid `.auz` reached Live's licensing handler by drag and drop. Neither check proves authorization, Set saving, export or license persistence. Ctrl+O treats the file as a Set. Follow the [offline steps and precautions](docs/LIVE.md#local-files-and-offline-authorization) only on the owner's intended installation. Offline authorization disables Packs downloads and updates in the Browser.

## AddOns crashes separately from the editor

The helper read address `0x18` and raised `0xc0000005` at [offset `0x5f8fcc` on 12.4](logs/crashes.txt) and `0x7a024c` on a 12.4.17 run. Count editor exits and helper restarts separately. **Add Folder is a different feature**: it now works through a local file chooser, including after restart.

A missing OpenSSL provider can make both SSPI interface functions in `runtime/secur32.c` return null. This is a hypothesis for the crash. The [DLL regression](patches/02-regression-tests.patch) expects a null `InitSecurityInterfaceW` without that provider. The Schannel test uses a stub provider. Neither a successful relink nor that test proves real HTTPS works. Preserve certificate verification.

Learn View has the WebView2 loader DLL but lacks the browser runtime. Close the panel for now. Installing a Linux browser does not provide that Windows runtime to the relinked program.

## Bundled devices and Windows plug-ins load differently

Drift played notes on Omarchy. Cabinet loaded in the Debian experiments. Max 9.1.4 initialized and an earlier run attached 91 externals. Some optional modules including `polybuffer`, `gl3` and `rnbopatcher` were missing. Neither device counts nor opening the demo establish full Max for Live support.

The Splice extension reported an unbundled `SpliceAbletonLive.vst3` (module not found, error 126). `LoadLibrary` in `runtime/modules.c` resolves built-ins and embedded code. Copying a Windows `.vst3` into a folder does not make it executable. [The relinker](patches/01-live-runtime.patch) passes DLL search paths and applicable system overrides to child programs, not arbitrary parent bundles. The separate Plugin Scanner and Live both need access to a plug-in's code and dependencies. Relinking the scanner alone does not prove a scan works.

**Serum 2 was not tested.** Its [Windows x64 VST3 demo](https://xferrecords.com/products/serum-2) is a candidate for a short scan, editor, preset and audio test before licensing. [An owned license](https://support.xferrecords.com/article/46-serum2-machine-authorization) offers offline machine authorization. [Active Splice Rent-to-Own](https://support.splice.com/en/articles/10553623-serum-2-faq) also requires Splice Desktop at least every three days. This is separate from Live's bundled Splice extension. No plug-in activation path has been verified here.

## Playback does not establish recording or latency

DirectSound capture (`runtime/dsound.c`) and WinMM MIDI (`runtime/winmm_midi.c`) expose no devices in the [prepared source](implementation.md). Live's computer keyboard is independent of hardware MIDI. The [relink log](logs/relink74.log) lists `AvSetMmThreadCharacteristicsA/W` and `AvSetMmThreadPriority` as unimplemented. Live reported that audio threads could not join the Pro Audio scheduling class. We have no evidence that this explains any perceived lag.

At 48 kHz the [two 12-second demo samples](omarchy-12.4.17/live-12.4.17-checks.txt) each contained four silent 10 ms blocks, at both 1,024 and 4,096 samples. A 440 Hz tone ran for ten seconds without silent blocks at either setting. We cannot attribute the demo gaps to buffer size or call them underruns. The owner reported clean wireless playback. End-to-end latency, 96 kHz, small buffers and sustained sessions remain unmeasured.
