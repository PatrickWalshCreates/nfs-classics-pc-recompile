#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The DMG from a fresh checkout, on an Apple Silicon Mac with Homebrew and Apple's Command Line Tools: what the "Mac
# installer" job of .github/workflows/build.yml does, for when GitHub has no Mac free.
#   tools/build_here.sh   -> build/dmg/nfs-classics-pc-recompile-<version>.dmg
# Installs these Homebrew formulas when they are missing: ninja cmake glslang vulkan-headers molten-vk.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; cd "$ROOT"
[ "$(uname -s) $(uname -m)" = "Darwin arm64" ] || { echo "This needs an Apple Silicon Mac."; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Apple's Command Line Tools are missing. Run: xcode-select --install"; exit 1; }
BREW=/opt/homebrew/bin/brew
[ -x "$BREW" ] || { echo "Homebrew is missing. Its one-line install is at https://brew.sh"; exit 1; }
export PATH="/opt/homebrew/bin:$PATH" HOMEBREW_NO_AUTO_UPDATE=1
for f in ninja cmake glslang vulkan-headers molten-vk; do
  "$BREW" list "$f" >/dev/null 2>&1 || { echo "Installing $f"; "$BREW" install -q "$f"; }
done
V="$(sed -n 's/^SDL_VER=//p' tools/build_deps.sh)"
S="build/deps/src/SDL3-$V.tar.gz"
if [ ! -f "$S" ]; then
  echo "Downloading SDL3 $V"
  mkdir -p "$(dirname "$S")"
  curl -fsSL -o "$S.part" "https://github.com/libsdl-org/SDL/releases/download/release-$V/SDL3-$V.tar.gz" && mv "$S.part" "$S"
fi
echo "Building the libraries"
tools/build_deps.sh
echo "Building the DMG"
tools/make_dmg.sh
