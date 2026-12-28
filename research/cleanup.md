# Preservation and scoped cleanup | 28 December 2026

**Missing original media.** The initial PC check read and hashed `D:\ableton_live_suite_12.4_64.zip` and listed the preexisting EXE and four BINs in the adjacent directory. Both paths disappeared before project cleanup. The pre-delete guard stopped before `docker stop` or any removal of inventoried scratch. Cause unknown. Docker had read-only 9p mounts, not copies. The Windows Recycle Bin and available drive searches did not locate the original. No D: shadow copy was available. The separate `Downloads\ableton_live_suite_12.4.17_64.zip` (4,460,291,350 bytes) was later [tested on Omarchy](omarchy-12.4.17/README.md). No user download or Windows installation was modified.

## Recovery checks

- [Media scan](logs/media-scan.txt): checked container filesystem, tmpfs, inputs, repo, shared memory, filenames and exact media sizes. Both mounts returned ENOENT. ZIP hits were Splice resources. No installer EXE or BIN, original ZIP or recoverable open media handle. Rechecked descriptors under the owning UIDs after root could not read the Linux user's handles. All 87 descriptors across eight processes were accounted for. Only PulseAudio's 64 MiB memory buffer was marked deleted.
- The extracted Program and Resources trees were generated test installations, not installer media. Six Sets outside Resources matched the supplied default or demo by SHA-256. Documents contained only desktop metadata. Eight other WAV files were test tones. No unique user project or authorization file was found. No license dialogs, profiles, raw application logs, audio captures or proprietary binaries were copied to the notes.
- [Source restore](implementation.md) matched 748 files. The final Docker runtime, tool and tests matched the PC. [Historical differences](repro/history/) are comparisons **from** the current checkout **to** earlier experimental copies, for reference only. [Debug inputs](repro/probes/) and [import inventory](logs/live-12-windows-imports.csv) preserved. The executable probes were rebuildable outputs.
- Verified [release checksums](releases/SHA256SUMS) on Windows and Linux and all 143 [Docker export hashes](logs/docker-sha256.txt) relative to this directory, including 124 regression logs. The guide matches both READMEs and the guided archive's docs/LIVE.md. Screenshots and probe sources matched the [scratch manifest](logs/scratch-inventory.csv) before removal. Only selected application log lines were retained.

## Removed and retained

Checked PC threads, processes, Docker mounts, image and cache ownership. No Live or build job was active. Scoped the prune to `docker stop` then `docker rm` by full ID for `live-linux` (`6f0f1cc3afc8…`). It had four read-only binds, no project volume, no dedicated network, no custom image and no project build cache. No global prune: the container had no labels, and pruning all stopped containers would delete unrelated databases.

| Measure | Result |
|---|---|
| Docker writable layer, `docker inspect --size` | 46,752,002,048 bytes removed (43.54 GiB). `docker system df` containers: 46.75 GB → 40.96 kB. Do not add the overlapping image figure. |
| `/work` tmpfs, `df -B1` | 8,816,484,352 bytes in use before stop. Volatile, not additional disk recovery. |
| Windows scratch | 96 verified files, 47,487,397 bytes gross. Zero inventoried paths left. The notes and preserved copies occupy about 7.2 MB. |
| Windows host | Docker VHDX length remained 90,728,038,400 bytes. C: free changed from 104,749,658,112 to 105,215,123,456 immediately, then fluctuated. No attributable physical disk gain claimed. No WSL shutdown or disk compaction. |

The two PostgreSQL containers, two volumes (115.1 MB), all four networks, three images including the generic Debian base and 12 unrelated or ambiguous build cache entries (235.8 MB) remained. The working tree still had 60 status entries and the identical tracked patch digest. No publication or Git operation changed the checkout during cleanup. The original 184-entry manifest and the later [Omarchy manifest](omarchy-12.4.17/SHA256SUMS) cover separate records.
