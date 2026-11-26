# OpenTyrian PS4

Native PlayStation 4 port of [OpenTyrian](https://github.com/opentyrian/opentyrian) built with the OpenOrbis PS4 Toolchain — **no `libSDL2.a`**, using a thin native Orbis backend on top of `sceVideoOut`, `sceAudioOut`, and `scePad`.

## Repository Layout

- `opentyrian/` — Vendored upstream OpenTyrian C99 source tree (unmodified).
- `ps4/` — Native OpenOrbis platform layer:
  - `startup.c`, `libc_threading.h`, `link.x` — PS4 bootstrap, musl allocator locking, FreeBSD `CLOCK_MONOTONIC` wrapper, data path discovery, and OpenOrbis linker script.
  - `orbis_video.c` — Triple-buffered 1280×720 `BGRA8888` scanout via `sceVideoOut`.
  - `orbis_audio.c` — Dedicated `scePthread` audio mixer feeding 48 kHz stereo S16 PCM to `sceAudioOut` + S8→S16 SFX resampler.
  - `orbis_input.c` — DualShock 4 input via `scePad` (both `SDL_Joystick` and synthetic menu keys).
  - `assets/icon0.png` — 512×512 PS4 home screen icon derived from OpenTyrian's GPL icon.
- `scripts/` — Build (`build-ps4.sh`), PKG packaging & verification (`package-ps4.py`), and `shadps4` runner (`run-shadps4.sh`).

## Prerequisites

- Linux x86-64
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, default `/opt/openorbis/OpenOrbis/PS4Toolchain`)
- Clang / LLD (`clang`, `ld.lld`, `readelf`)
- Python 3 + OpenOrbis `create-fself`, `create-gp4`, `PkgTool.Core`
- Optional: `shadps4` for local desktop testing

## Build, Test & Package

```bash
# 1. Compile OpenTyrian + native Orbis backend -> out/ps4/app/eboot.bin
bash scripts/build-ps4.sh

# 2. Test locally in shadps4
bash scripts/run-shadps4.sh

# 3. Build a clean runtime-only PS4 PKG -> dist/OpenTyrian-PS4-0.01.pkg
python3 scripts/package-ps4.py

# 4. (Optional) Build a self-contained local test PKG with Tyrian 2.1 data in /app0/data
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
| Square / R2 | Fire |
| Cross / Triangle | Confirm (Menu) / Toggle Rear Mode (In-game) |
| Circle / Options | Back / Menu |
| L1 / R1 | Left / Right Sidekick |
| Touchpad | Pause |

## License

OpenTyrian is licensed under the GNU General Public License v2.0 (see `opentyrian/COPYING`).
