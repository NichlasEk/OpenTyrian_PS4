# OpenTyrian PS4

Fly Trent Hawkins’ ship through Tyrian in this native PlayStation 4 port of the vertical shooter. The OpenOrbis backend drives the 720p display, stereo audio and DualShock 4.

![Enemy ships and explosions over a canyon in Tyrian](docs/screenshots/canyon.png)

## Install and play

Install **OpenTyrian-PS4-0.06.pkg** on a homebrew-enabled PS4. It includes Tyrian 2.1 and Tyrian 2000 with their game data, including the fifth episode in Tyrian 2000. At startup, choose a game with **Up/Down** and press **Cross**. Version 0.06 adds a controller keyboard for naming saved games in both engines. In Cordial shadPS4, both games wrote the entered name to disk and kept it when a later edit was cancelled. Physical PS4 verification of save-slot naming is pending. [Download the all-in-one PKG](https://github.com/NichlasEk/OpenTyrian_PS4/releases/download/v0.06/OpenTyrian-PS4-0.06.pkg)

For the separate-data edition, install **OpenTyrian-PS4-0.06-runtime.pkg**. Copy the lowercase files from the matching game release into the directory below. Use **Up/Down** or the left stick to choose **Tyrian 2.1** or **Tyrian 2000** at startup and press **Cross**. If the menu asks for data, copy the files and press Cross again.

| Game | Internal storage | USB storage |
| --- | --- | --- |
| Tyrian 2.1 | `/data/opentyrian/data/` | `/mnt/usb0/opentyrian/data/` |
| Tyrian 2000 | `/data/opentyrian2000/data/` | `/mnt/usb0/opentyrian2000/data/` |

Version 0.06 keeps the existing PS4 title ID. If you switch from the 0.02 all-in-one package to the separate-data edition, place your own 2.1 files in the directory above when upgrading. Each engine keeps saves and settings under its own directory in `/data/`. Existing 2.1 saves keep their original location.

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

By default the packager writes and verifies `dist/OpenTyrian-PS4-0.06-runtime.pkg`. The launcher also recognizes existing layouts with files directly inside the game's directory on internal or USB storage. To test both versions in shadPS4, use the corresponding directories under the emulator profile's `shadPS4/data/` and launch with `bash scripts/run-shadps4.sh`.

## DualShock 4 controls

In the in-game options, open Joystick, select an action and press the desired control. The new input replaces that action’s previous bindings and is saved for the selected game. Cross and Circle continue to confirm and go back in menus. Square, Triangle, L2, R2, L3 and R3 can each be assigned independently.

Press **L3 + R3 together** to pause and open the cheats menu. **No Hits** protects shield and armor. **No Deaths** allows damage down to one point of armor. Both start off at launch. Use the D-pad to choose, Cross to toggle and Circle to resume.

A high score opens the on-screen keyboard. Use the D-pad and Cross to type, Triangle for a space, Square to erase and Options to save. Circle skips the entry if the game mode allows it.

### Test high-score entry in Episode 1

Start a fresh single-player game in Episode 1. In flight, press **L3 + R3**, move down to **Level**, leave **High Score** selected and press **Cross**. This raises cash to at least 100,000 and jumps to the episode ending. Advance the ending text with Cross. A score above the current third-place score opens the keyboard. **Options** enters the name in the regular score table. **Circle** skips the entry.

On the same Level row, Left and Right also select Tyrian, Asteroid 1 or Mines. Cross starts the selected level.

### Name a saved game in 0.06

In Full Game mode, open **Options → Save Game** from the between-level Game Menu and choose a save slot. Use the D-pad and Cross to enter up to 14 characters. Triangle inserts a space, Square erases, Options writes the save, and Circle cancels. Selecting an occupied slot starts with its existing name.

### Default controls

| Button | Action |
| --- | --- |
| D-Pad / Left Stick | Move / Menu navigation |
| Cross | Confirm in menus, fire in flight |
| Circle | Back in menus, change rear weapon mode in flight |
| L1 | Left sidekick |
| R1 | Right sidekick |
| Options | In-game menu |
| Touchpad | Pause |

## License

OpenTyrian and the PS4 port use the GNU General Public License, version 2 or later. Individual source files retain their own notices, including the DOSBox OPL emulator (LGPL-2.1-or-later) and the Mersenne Twister generator (BSD-3-Clause). [License](LICENSE) · [Third-party notices](licenses/README.md)

OpenTyrian2000 retains its upstream copyright and component notices. Original game files retain their own copyright notices. The upstream projects describe the game data as freeware. [OpenTyrian2000](https://github.com/KScl/opentyrian2000) · [OpenTyrian](https://github.com/opentyrian/opentyrian)
