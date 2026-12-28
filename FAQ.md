# able-linux FAQ

## Do I need Windows or a Push?

No. Use your own Windows **Live 12 Suite** download on x86-64 Linux. The [installer](docs/LIVE.md#install) accepts the ZIP or the EXE with its matching BIN files. The desktop tests used 12.4.17. Other editions and ARM builds have no verified result here.

## Is this a Linux build from Ableton?

No. The project reuses the Windows program's machine code and supplies Windows APIs on Linux. It needs no Wine prefix or Windows VM. The resulting executable still needs the extracted Resources tree and host graphics and audio libraries. Launch it with the generated `live` script.

## Can I open my projects?

Start with the bundled demo, then try **File → Open Live Set** on a copy. You can also pass a path to the launcher. A Set that depends on external plug-ins or hardware may behave differently from the demo.

## Can I save or export?

**Authorize later** disables both. Tests reached the offline dialog and confirmed file delivery with an invalid file. Nobody submitted a real license in those tests. See the [authorization notes](docs/LIVE.md#local-files-and-offline-authorization) before spending an activation. Never post a hardware code or `.auz` file.

## Why does my MIDI clip play but my keyboard doesn't appear?

The tested clip used Drift and Live's computer keyboard input. Live reported no external MIDI ports or audio inputs. Stereo output alone doesn't establish recording or controller support.

## Can I use Wayland and PipeWire?

Yes, with XWayland and `pipewire-pulse` on the tested Hyprland desktop. Live presents Vulkan frames through X11. Check the stream named `anywin` in your mixer if playback goes to the wrong output.

## How do I update or roll back?

Run the installer from the new checkout into a fresh, visible directory. `make` doesn't change an existing installation. Keep the old launcher to switch back. Both installations can share preferences and databases, so use a separate desktop account for a clean test.

## Is it faster than Wine?

We haven't benchmarked Live against Wine or measured round-trip audio latency. See [Live's test results](docs/COMPATIBILITY.md) for what we measured.
