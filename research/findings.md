# What the installer supplied

The [reference project](https://github.com/velkajelka/linux-native-ableton) used Push resources. This experiment uses [AnyWin](https://github.com/gringoestrangeiro/anywin) to reuse the desktop Windows code. The local Windows installation was a comparison target only. The [import inventory](logs/live-12-windows-imports.csv) records 4,547 direct and 124 delayed rows for 12.4, versus 4,560 and 124 for 12.4.7. Only the **12.4 ZIP** completed the Linux verification described here. These counts differ from relink totals that include dependencies.

The pinned extractor read the Suite media, including the Microsoft redistributable. DXVK was the other downloaded component. The resulting application needs its resource tree and Linux multimedia drivers. A copied ELF alone is insufficient. The [install log](logs/install73.log) confirms both download checks. The [relink log](logs/zip-relink.log) records 71,741 imports, 442 unimplemented and 774 DLLs for the main image. A stub count does not tell which calls executed.

## Library and shutdown

Earlier runs sometimes indexed devices without registering places. A historical comparison reported configuration on 1 of 6 starts before changes to overlapped pipe writes and 6 of 6 afterwards. The [failing write probe](logs/pipe69red) demonstrates wrong immediate completion and missing completion packets. Timing alone does not isolate every browser failure. Two independent empty homes later showed actual Instruments results, as well as matching database counts. Do not use the first Indexer statistics as final counts. It initially reported zero devices during setup.

Earlier shutdown faults coincided with a pending stack OVERLAPPED and cancellation. [Debug excerpts](logs/pipe-trace.txt) show the request and thread exit. They do not prove that every crash had one cause. Cross-thread cancellation was reproduced with an isolated probe and corrected. Twelve main-process exits completed after the fixes. AddOns failures occurred in parallel, including on two of three ZIP launches.

The owner was never authenticated. The earlier offline dialog displayed a hardware code. Neither the code nor authorization material was retained here. Sources: initial experiments, verification and handoff notes.
