#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
sdk=${OO_PS4_TOOLCHAIN:-/opt/openorbis/OpenOrbis/PS4Toolchain}
export OO_PS4_TOOLCHAIN="$sdk"

if [[ ! -d "$sdk" ]]; then
  echo "Missing OpenOrbis PS4 Toolchain at: $sdk" >&2
  exit 1
fi

out="$root/out/ps4"
obj="$out/obj"
app="$out/app"
mkdir -p "$obj/tyrian" "$obj/ps4" "$app/sce_module"

cflags=(
  --target=x86_64-pc-freebsd12-elf
  --sysroot="$sdk"
  -isystem "$sdk/include"
  -I"$sdk/include/SDL2"
  -march=btver2
  -fPIC
  -O2
  -Wall
  -Wextra
  -Wno-missing-field-initializers
  -Wno-unused-parameter
)

tyrian_defs=(
  -std=iso9899:1999
  -DTARGET_UNIX
  -DTYRIAN_DIR='"/app0/data"'
  -DOPENTYRIAN_VERSION='"ps4-native"'
  -DNDEBUG
)

ps4_defs=(
  -std=gnu11
  -D__ORBIS__
)

# Resolve each engine's internal references before linking the shared Orbis
# backend. The forks export hundreds of identically named functions and globals.
engine_objs=()
for engine in opentyrian opentyrian2000; do
  sources="$root/$engine/src"
  [[ -f "$sources/opentyr.c" ]] || { echo "Initialize the $engine source tree (git submodule update --init)" >&2; exit 1; }
  mkdir -p "$obj/$engine"
  patched="$obj/$engine/src"
  mkdir -p "$patched"
  cp "$sources"/{game_menu,joystick,mainint,varz,tyrian2}.c "$patched/"
  patch --batch --fuzz=0 -d "$patched" -p0 < "$root/ps4/patches/$engine.patch"
  objects=()
  for src in "$sources"/*.c; do
    o="$obj/$engine/$(basename "$src" .c).o"
    if [[ -f "$patched/${src##*/}" ]]; then src="$patched/${src##*/}"; fi
    clang "${cflags[@]}" -include "$root/ps4/game_options.h" "${tyrian_defs[@]}" -Dmain="${engine}_main" -I"$sources" -c "$src" -o "$o"
    objects+=("$o")
  done
  ld.lld -r "${objects[@]}" -o "$obj/$engine.all.o"
  llvm-objcopy --keep-global-symbol="${engine}_main" "$obj/$engine.all.o" "$obj/$engine.o"
  engine_objs+=("$obj/$engine.o")
done

echo "==> Compiling native Orbis PS4 backend..."
ps4_objs=()
for src in "$root"/ps4/*.c; do
  name=$(basename "$src" .c)
  o="$obj/ps4/$name.o"
  ps4_objs+=("$o")
  clang "${cflags[@]}" "${ps4_defs[@]}" -I"$root/ps4" -c "$src" -o "$o"
done

echo "==> Linking OpenTyrian PS4 ELF (native Orbis, no libSDL2)..."
ld.lld -m elf_x86_64 -pie -T "$root/ps4/link.x" --eh-frame-hdr \
  -L"$sdk/lib" \
  --wrap=_exit \
  --wrap=clock_gettime \
  --wrap=malloc \
  --wrap=calloc \
  --wrap=realloc \
  --wrap=free \
  "$sdk/lib/crt1.o" \
  "${engine_objs[@]}" \
  "${ps4_objs[@]}" \
  -lc -lm -lkernel \
  -lSceVideoOut -lSceAudioOut -lScePad -lSceUserService -lSceSysmodule -lSceSystemService \
  -o "$out/opentyrian.elf"

echo "==> Creating eboot.bin via create-fself..."
"$sdk/bin/linux/create-fself" \
  -in "$out/opentyrian.elf" \
  -out "$out/opentyrian.oelf" \
  --eboot "$app/eboot.bin" \
  --paid 0x3800000000000011

cp "$sdk/samples/graphics/sce_module/"{libc,libSceFios2}.prx "$app/sce_module/"

if [[ -f "$root/opentyrian/data/tyrian1.lvl" ]]; then
  mkdir -p "$app/data"
  cp -u "$root"/opentyrian/data/* "$app/data/"
  echo "==> Staged Tyrian 2.1 data files into $app/data/"
elif [[ -f "$root/data/tyrian1.lvl" ]]; then
  mkdir -p "$app/data"
  cp -u "$root"/data/* "$app/data/"
  echo "==> Staged Tyrian 2.1 data files into $app/data/"
fi

echo "==> Done! Output: $app/eboot.bin"
