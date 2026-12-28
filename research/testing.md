# Results on Debian 13.8, 28 December 2026

**106 passed, 10 failed, 16 skipped.** `make test` returned failure. [Final](logs/regress74), [intermediate](logs/regress73) and [previous](logs/regress60) runs had the same failing and skipped test names. This does not establish a clean upstream baseline. The [124 test logs](logs/tests/) cover cases that opened log files. Some missing prerequisites cause a skip without a log. `no_overfit` passed.

| Failure | Observed example |
|---|---|
| xkb_static | 13,328 mismatches in 80,585 comparisons |
| core_radio | MapDialogRect rounding |
| dll_tls | Delay-loaded DLL binding and exit status |
| k32_misc_gaps, ucrt_io, bcrypt | Probe compilation: missing InitializeContext2, _get_wide_winmain_command_line or BCRYPT_AES_ECB_ALG_HANDLE declarations |
| user32_rawinput | Clipped relative motion |
| gdiplus_png, gdiplus_ico | RGB16 pixel values and icon depth selection |
| win32_gaps3 | UTF-8 mbsrtowcs conversion |

Static [x64](logs/pipe74) and [x86](logs/out74) pipe probes each passed 82 checks. Before the read cancellation fix, case 8 failed twice: another thread cancelled the read, then CancelIoEx returned 1168. [Earlier connect failure](logs/pipe71red). The [unpacked original kit](logs/archive-pipe74) passed 82 checks. [DirectSound](logs/tests/dsound.log) passed 113 checks per tested variant. The full suite skipped the live server variant. A separate run with PULSE_SERVER set passed p64dyn_server, held stream and queue recovery too. Build warning: k32_fileinfo.c `name_off` may be uninitialized.

## Application tests

`fresh74` used an empty HOME with a new relink against the previously extracted 12.4 tree. `fresh73` used another empty HOME and the new `/suite.zip` install. Choose **Authorize later**. The automatic first-run demo can prompt to replace an already opened Set. Cancel that replacement if testing an explicit file. Check Instruments after setup. [Fresh ZIP screenshot](screenshots/first.png) and [other fresh profile](screenshots/music74.png) show Analog, Collision and Drift. [Database counts](logs/library.csv): each had 6 places, 98 devices and 8,295 Core Library entries. The totals differ in User Library. SQLite quick_check was unavailable without AbletonTokenizer. These are read-only row counts, not integrity checks.

The Chuck Sutton – Patience Suite demo played into `auto_null.monitor` at 44,100 Hz, signed 16-bit stereo. These measurements were transcribed from capture analysis before deleting the samples. RMS values are sample units, not dB.

| Capture | Frames | L/R peak | L/R RMS | Frames with L ≠ R |
|---|---:|---|---|---:|
| fresh74 idle | 132374 | 0 / 0 | 0 / 0 | 0 |
| fresh74 playing | 264219 | 10287 / 10494 | 2189.47 / 2299.38 | 264152 |
| fresh74 stopped | 131264 | 0 / 0 | 0 / 0 | 0 |
| fresh73 run 1 | 176033 | 11412 / 12814 | 2204.70 / 2120.07 | 170299 |
| fresh73 run 2 | 175841 | 9739 / 12685 | 2032.54 / 2172.53 | 169828 |
| fresh73 run 3 | 176490 | 10151 / 12218 | 2110.85 / 2085.92 | 170664 |

File → Exit returned 0 after all four playback runs ([Live excerpts](logs/live.txt)). Eight separate short starts with copies of an existing profile also returned 0, each with one configuration, one rescan and six places. These eight counts are from the harness output, not eight new profiles. No main crash was observed. [Helper crashes](logs/crashes.txt) are independent.
