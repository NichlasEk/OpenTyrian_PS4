# OpenTyrian PS4

Native PlayStation 4 port of [OpenTyrian](https://github.com/opentyrian/opentyrian) built with the OpenOrbis PS4 Toolchain.

## Overview

OpenTyrian is an open-source C99 port of the classic DOS vertical-scrolling shoot 'em up *Tyrian* (1995). This repository aims to run OpenTyrian natively on PS4 (`eboot.bin` / `.pkg`) using OpenOrbis, reusing battle-tested platform, build, packaging, and emulator-testing patterns from earlier PS4 ports.

## Repository Layout

- `opentyrian/` — Upstream OpenTyrian C99 source tree.
- `ps4/` *(planned)* — PS4 linker script (`link.x`), OpenOrbis platform layer (video, audio, DualShock 4 pad, startup, filesystem/saves), and PKG metadata/assets.
- `scripts/` *(planned)* — Build, PKG packaging, and `shadps4` test runner scripts.

## Prerequisites

- Linux x86-64
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, e.g. `/opt/openorbis/OpenOrbis/PS4Toolchain`)
- Clang / LLD (`clang`, `ld.lld`, `llvm-ar`, `llvm-objdump`)
- OpenOrbis `create-fself` and `PkgTool` (for `.pkg` generation)
- Optional: `shadps4` for local desktop smoke-testing

## Game Data

Tyrian 2.1 data files are not committed to this repository (see `.gitignore`). Place the Tyrian 2.1 data files in `data/` (or `opentyrian/data/` for local Linux testing); on PS4 the port will look in `/app0/data` and `/data/opentyrian`.

## License

OpenTyrian is licensed under the GNU General Public License v2.0 (see `opentyrian/COPYING`).
