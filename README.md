# OpenTyrian PS4

Fly Trent Hawkins’ ship through Tyrian in this native PlayStation 4 port of the vertical shooter. The OpenOrbis backend drives the 720p display, stereo audio and DualShock 4.

![Enemy ships and explosions over a canyon in Tyrian](docs/screenshots/canyon.png)

## Install and play

Install **OpenTyrian-PS4-0.03.pkg** on a homebrew-enabled PS4. It includes Tyrian 2.1 and Tyrian 2000 with their game data, including the fifth episode in Tyrian 2000. At startup, choose a game with **Up/Down** and press **Cross**. This package has been confirmed working on a physical PS4. [Download the all-in-one PKG](https://github.com/NichlasEk/OpenTyrian_PS4/releases/download/v0.03/OpenTyrian-PS4-0.03.pkg)

For the separate-data edition, install **OpenTyrian-PS4-0.03-runtime.pkg**. Copy the lowercase files from the matching game release into the directory below. Use **Up/Down** or the left stick to choose **Tyrian 2.1** or **Tyrian 2000** at startup and press **Cross**. If the menu asks for data, copy the files and press Cross again.

| Game | Internal storage | USB storage |
| --- | --- | --- |
| Tyrian 2.1 | `/data/opentyrian/data/` | `/mnt/usb0/opentyrian/data/` |
| Tyrian 2000 | `/data/opentyrian2000/data/` | `/mnt/usb0/opentyrian2000/data/` |

Version 0.03 uses the same PS4 title ID as 0.02. If you switch from the 0.02 all-in-one package to the separate-data edition, place your own 2.1 files in the directory above when upgrading. Each engine keeps saves and settings under its own directory in `/data/`. Existing 2.1 saves keep their original location.

![Tyrian title screen](docs/screenshots/title.png)

![Arcade demo over ice and rock](docs/screenshots/ice.png)

All three screenshots were captured from the PS4 build running in shadPS4.

## Repository Layout

- `opentyrian/` — Vendored upstream OpenTyrian C99 source tree.
- `opentyrian2000/` — OpenTyrian2000 engine, pinned as a Git submodule.
- `ps4/` — Native OpenOrbis platform layer:
  - `startup.c`, `libc_threading.h`, `link.x` — PS4 bootstrap, musl allocator locking, FreeBSD `CLOCK_MONOTONIC` wrapper, data path discovery, and OpenOrbis linker script.
  - `orbis_video.c` — Triple-buffered 1280×720 `BGRA8888` scanout via `sceVideoOut`.
  - `orbis_audio.c` — Dedicated `scePthread` audio mixer feeding 48 kHz stereo S16 PCM to `sceAudioOut` + S8→S16 SFX resampler.
  - `orbis_input.c` — DualShock 4 input via `scePad`.
  - `assets/icon0.png` — 512×512 PS4 home screen icon.
- `scripts/` — Build (`build-ps4.sh`), PKG packaging & verification (`package-ps4.py`), and `shadps4` runner (`run-shadps4.sh`).

## Prerequisites

- Linux x86-64
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, default `/opt/openorbis/OpenOrbis/PS4Toolchain`)
- Clang / LLD (`clang`, `ld.lld`, `readelf`)
- Python 3 + OpenOrbis `create-fself`, `create-gp4`, `PkgTool.Core`
- Optional: `shadps4` for local desktop testing

## Build, Test & Package

Initialize the second engine and build the runtime package:

```bash
git submodule update --init
bash scripts/build-ps4.sh
python3 scripts/package-ps4.py
```

For a private all-in-one build, pass `--with-data opentyrian/data --with-data-2000 /path/to/tyrian2000` to the packager. Both original file sets are checked against their manifests. The output filename ends in `-dual-local.pkg`.

By default the packager writes and verifies `dist/OpenTyrian-PS4-0.03-runtime.pkg`. The launcher also recognizes existing layouts with files directly inside the game's directory on internal or USB storage. To test both versions in shadPS4, use the corresponding directories under the emulator profile's `shadPS4/data/` and launch with `bash scripts/run-shadps4.sh`.

## DualShock 4 Controls

| Button | Action |
| --- | --- |
| D-Pad / Left Stick | Move / Menu navigation |
| Cross / Square / R2 | Confirm in menus, fire in flight |
| Circle / Triangle | Back in menus, change rear weapon mode in flight |
| L1 / L2 | Left sidekick |
| R1 | Right sidekick |
| Options | In-game menu |
| Touchpad | Pause |

## License

OpenTyrian and the PS4 port use the GNU General Public License, version 2 or later. Individual source files retain their own notices, including the DOSBox OPL emulator (LGPL-2.1-or-later) and the Mersenne Twister generator (BSD-3-Clause). [License](LICENSE) · [Third-party notices](licenses/README.md)

OpenTyrian2000 retains its upstream copyright and component notices. Original game files retain their own copyright notices. The upstream projects describe the game data as freeware. [OpenTyrian2000](https://github.com/KScl/opentyrian2000) · [OpenTyrian](https://github.com/opentyrian/opentyrian)
