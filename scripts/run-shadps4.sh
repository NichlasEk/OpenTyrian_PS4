#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
emu=${SHADPS4_BIN:-$root/../RobduxPs4/cordial/build/emulator-fd-build/shadps4}
app=${1:-$root/out/ps4/app/eboot.bin}

[[ -x "$emu" ]] || { echo "Missing shadps4 binary: $emu" >&2; exit 1; }
[[ -f "$app" ]] || { echo "Missing PS4 executable: $app" >&2; exit 1; }
app=$(realpath "$app")

profile=${OPENTYRIAN_EMULATOR_PROFILE:-$root/out/ps4/xdg}
mkdir -p "$profile/shadPS4"
for file in config.json users.json; do
  if [[ ! -f "$profile/shadPS4/$file" && -f "${XDG_DATA_HOME:-$HOME/.local/share}/shadPS4/$file" ]]; then
    cp "${XDG_DATA_HOME:-$HOME/.local/share}/shadPS4/$file" "$profile/shadPS4/"
  fi
done

export XDG_DATA_HOME="$profile"
if [[ -n "${WAYLAND_DISPLAY:-}" ]]; then
  export SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-wayland}
else
  export SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-x11}
  export DISPLAY=${DISPLAY:-:1}
fi

timeout_sec=${OPENTYRIAN_EMULATOR_TIMEOUT:-0}
limit=()
if [[ "$timeout_sec" != "0" ]]; then
  limit=(timeout -k 3 "$timeout_sec")
fi

exec systemd-run --user --scope -q -p MemoryMax=4G -p MemorySwapMax=0 \
  "${limit[@]}" "$emu" -g "$app" -f false
