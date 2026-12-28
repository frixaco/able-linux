# Omarchy 4.6.3: physical PC and proposed VM

**Use the [current guide](../docs/LIVE.md) on a physical PC.** We tested Live 12.4.17 on an Arch dual boot with Hyprland, XWayland, Radeon Vulkan and PipeWire-Pulse. The Windows volume is not required. The [test results](omarchy-12.4.17/README.md) came from this hardware, not VMware.

For isolated GUI tests we used a separate headless labwc session with GLES2 and access to the Radeon render node. Its XWayland could present Vulkan frames. The runner's virtual display could not. Check access to `/dev/dri` inside a sandbox, use the compositor's assigned display, and do not reuse a desktop display number. Use disposable homes for automation, not the owner's profile.

## Historical VMware proposal, untested

Check the [release notes](https://github.com/omacom/omarchy/releases/tag/v4.6.3) and verify the [ISO](https://iso.omarchy.org/omarchy-4.6.3-x86.iso) against the publisher before installation. The proposed commands below use the older 12.4 kit.

For VMware Workstation Pro: Other Linux 6.x 64-bit or newer, UEFI, Secure Boot off, 8 vCPUs, 16–32 GB RAM, 100 GB dynamic disk, 3D acceleration, USB 3.x, NAT, Hyprland and XWayland. **VMware acceleration does not guarantee Vulkan.** Check the actual device. Software Vulkan is useful only for functional tests. If the shell displays a black screen, review [8113](https://github.com/omacom/omarchy/issues/8113) and [7835](https://github.com/omacom/omarchy/issues/7835). The reported `hl.env("QT_QUICK_BACKEND", "software")` workaround concerns Qt Quick, not Live's Vulkan driver. It is unverified here.

Suggested packages and preflight in the desktop session. Check current package availability first. Install the correct vendor Vulkan driver for hardware, or `vulkan-swrast` for a CPU fallback. `open-vm-tools` applies only to VMware. Do not replace an existing audio server without reviewing the conflict.

```sh
sudo pacman -Syu --needed base-devel git curl unzip cabextract libpulse pipewire-pulse vulkan-tools vulkan-icd-loader xorg-xwayland libx11 libxcb alsa-utils pavucontrol gdb strace
vulkaninfo --summary
echo "$DISPLAY"
wpctl status
pactl info
df -h "$HOME"
```

Allow 20 GB free for the build and first scan. Copy the guided kit and original ZIP privately into Downloads. Use a regular desktop account:

```sh
cd ~/Downloads
tar xzf anywin-live74-with-guide.tar.gz
cd anywin-live
bash tools/live-suite.sh ~/Downloads/ableton_live_suite_12.4_64.zip
~/live-12-suite/live
```

Start without a Set. Choose Authorize later. Allow several minutes at 100%. Follow [testing](testing.md) and [roadmap](roadmap.md). No SSH service or activation is required for these checks.
