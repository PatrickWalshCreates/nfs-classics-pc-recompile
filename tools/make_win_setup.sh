#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The players' setup program for Windows 10 and 11: the launcher (launcher/win) with its kit (tools/win_kit.py). No game
# code and no game data: the launcher builds each game on the player's PC from their own disc image or game folder.
#   tools/make_win_setup.sh   -> build/win/nfs-classics-pc-recompile-<version>-windows-setup.exe (+ .sha256)
# On 64-bit Linux with Python 3.12+, CMake, Ninja, glslangValidator and NSIS. NFSPC_BUILD_DIR: instead of build/;
# NFSPC_DEV_SETUP=1: allow uncommitted sources.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; cd "$ROOT"
VERSION="$(cat VERSION)"
BUILD="${NFSPC_BUILD_DIR:-$ROOT/build}/win"
DEPS="$BUILD/deps"; WORK="$BUILD/work"
OUT="$BUILD/nfs-classics-pc-recompile-$VERSION-windows-setup.exe"
if [ "${NFSPC_DEV_SETUP:-0}" != 1 ]; then
  [ -z "$(git status --porcelain -- runtime recomp games mac installer launcher tools windows overlay LICENSES CMakeLists.txt VERSION)" ] \
    || { echo "uncommitted changes in the kit's sources: commit them first"; exit 1; }
fi
mkdir -p "$DEPS" "$WORK"
APP="$(mktemp -d "$BUILD/app.XXXXXX")"          # a new folder every time: nothing old gets in
export ZIG_GLOBAL_CACHE_DIR="$BUILD/zig-cache"
python3 tools/win_deps.py "$DEPS"
python3 -I tools/win_kit.py "$WORK" "$DEPS" "$APP/kit"

# the launcher
"$DEPS/ziglang/zig" rc /:auto-includes gnu "/dNFSPC_VERSION_NUMBERS=${VERSION//./,},0" "/dNFSPC_VERSION_TEXT=\"$VERSION\"" \
  /fo "$WORK/launcher.res" -- launcher/win/launcher.rc
"$DEPS/ziglang/zig" c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -Wall -Wextra -municode -fno-sanitize=undefined \
  -Wl,--subsystem,windows -o "$WORK/launcher.exe" launcher/win/main.cpp "$WORK/launcher.res" \
  -lole32 -lshell32 -luuid -ldwmapi -lgdi32 -luser32
cp "$WORK/launcher.exe" "$APP/Need for Speed Classics.exe"
cp "$DEPS/webview2/webview/lib/runtimes/win-x64/native/WebView2Loader.dll" "$APP/"
cp -R launcher/ui "$APP/ui"

# no game code, no game data, no path of this computer
bad="$(find "$APP" -name 'rec_*.c' -o -name 'rec_table.c' -o -path '*/mod_*' -o -iname '*.viv' -o -iname '*.icd' -o -iname '*.qfs' -o -iname '*.iso')"
[ -z "$bad" ] || { echo "game files in the kit: $bad"; exit 1; }
want="7zr.exe|Need for Speed Classics.exe|python.exe|pythonw.exe|zig.exe|"
got="$(find "$APP" -iname '*.exe' -printf '%f\n' | LC_ALL=C sort | tr '\n' '|')"
[ "$got" = "$want" ] || { echo "programs in the kit: $got (expected: $want)"; exit 1; }
if grep -rlF -e "$BUILD" "$APP/kit/lib" "$APP/Need for Speed Classics.exe" || grep -rlF -e "$ROOT" "$APP/kit/cc/lib"; then echo "a path of this computer in these"; exit 1; fi

chmod -R u+rwX,go+rX "$APP"
makensis -V2 "-DVERSION=$VERSION" "-DAPP=$APP" "-DOUT=$OUT" launcher/win/setup.nsi
(cd "$BUILD" && sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256")
echo "app: $APP"
echo "setup: $OUT ($(du -h "$OUT" | cut -f1))"
