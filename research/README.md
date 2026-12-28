# Ableton Live 12 Suite on Linux | PC research record

**Experimental, local only. 28 December 2026.** The Windows Suite 12.4 ZIP was the only Ableton input required. The editor ran on Linux, displayed Core Library instruments and played the Suite demo. No Wine, Push image, existing Windows installation or activation was required for those tests. The AddOns process still crashes. This is not an official port or a production workstation.

## Authoritative files

- [Working repository](../) at `C:\Users\Example\stuff\code\able-linux`, branch `live-linux`. **Use this checkout for development.** Its changes are uncommitted. [Status](logs/git-status.txt) and [diff statistics](logs/changes.txt).
- **Original media missing before cleanup.** The [historical ZIP location](file:///D:/ableton_live_suite_12.4_64.zip) was `D:\ableton_live_suite_12.4_64.zip`, 4,447,970,709 bytes. SHA-256 `740f268bcc6b2e495978eb1683f4580f45a9acb1dd9c924965d685b24614951b`. Both it and the adjacent extracted directory disappeared for unknown reasons. The 12.4.17 download is a different, untested version. No downloads were modified. Obtain the official 12.4 media to repeat these exact results.
- [Source release with guide](releases/anywin-live74-with-guide.tar.gz) for Linux. [Installation guide](releases/LIVE.md) · [SHA-256 checksums](releases/SHA256SUMS). No Ableton software, license, project or recorded audio is in the release. Keep installed files private.

## Start here

Read [findings](findings.md), [architecture](architecture.md), [implementation and recovery](implementation.md), [tests](testing.md), [known issues](known-issues.md) and [next experiments](roadmap.md). For replication use the [Debian Docker recipe](repro/docker.md). [Omarchy setup](omarchy-setup.md) is proposed only. See the [cleanup record](cleanup.md) before looking for old paths. All Docker paths in the evidence refer to the removed test environment.

![Live demo playing, Instruments selected, saving and exporting disabled](screenshots/music74.png)
