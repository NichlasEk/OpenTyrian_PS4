# OpenTyrian PS4

Fly Trent Hawkins’ ship through Tyrian in this native PlayStation 4 port of the vertical shooter. The OpenOrbis backend drives the 720p display, stereo audio and DualShock 4.

![Enemy ships and explosions over a canyon in Tyrian](docs/screenshots/canyon.png)

## Install and play

Install **OpenTyrian-PS4-0.02.pkg** on a homebrew-enabled PS4. It includes the Tyrian 2.1 game data for all four episodes. Launch **OpenTyrian** and press **Cross** to select **Start New Game**. [Download the all-in-one PKG](https://github.com/NichlasEk/OpenTyrian_PS4/releases/download/v0.02/OpenTyrian-PS4-0.02.pkg)

![Tyrian title screen](docs/screenshots/title.png)

![Arcade demo over ice and rock](docs/screenshots/ice.png)

All three screenshots were captured from the PS4 build running in shadPS4.

## Repository Layout

- `opentyrian/` — Vendored upstream OpenTyrian C99 source tree.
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

Place the lowercase Tyrian 2.1 files in `opentyrian/data/` before building. The packager checks each bundled file against the data shipped in the upstream release. [Upstream release](https://github.com/opentyrian/opentyrian/releases/tag/v2.1.20260913)

```bash
# 1. Compile OpenTyrian + native Orbis backend -> out/ps4/app/eboot.bin
bash scripts/build-ps4.sh

# 2. Test locally with Tyrian 2.1 files in opentyrian/data/ before building
SHADPS4_BIN=/path/to/shadps4 bash scripts/run-shadps4.sh

# 3. Build and verify dist/OpenTyrian-PS4-0.02.pkg
python3 scripts/package-ps4.py --with-data opentyrian/data
```

## Game Data & Saves

Tyrian 2.1 data files are not committed to git. On PS4, OpenTyrian searches for `tyrian1.lvl` in:
1. `/app0/data`
2. `/data/opentyrian/data`
3. `/data/opentyrian`
4. `/mnt/usb0/opentyrian/data`
5. `/mnt/usb0/opentyrian`

Config and save files (`opentyrian.cfg`, `tyrian.cfg`, `tyrian.sav`) are stored in `/data/opentyrian/`.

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

Tyrian 2.1 was developed by Eclipse Software, published by Epic MegaGames and released as freeware by Jason Emery. The bundled game files retain their original notices. The package includes the freeware notice distributed by OpenTyrian under `/app0/licenses/Tyrian.txt`. Original pixel artwork by Daniel Cook. [Tyrian freeware notice](licenses/Tyrian.txt) · [Upstream release](https://github.com/opentyrian/opentyrian/releases/tag/v2.1.20260913) · [Artist’s notes](https://lostgarden.com/2007/04/05/free-game-graphics-tyrian-ships-and-tiles/)
