#!/usr/bin/env bash
# Sync the player and the WebAssembly core's corresponding source archive.
set -euo pipefail
mkdir -p build
SRC=$(mktemp -d "$PWD/build/corresponding.XXXXXX")
trap 'rm -rf "$SRC"' EXIT
mkdir -p "$SRC"/{emulator,player/fonts,pcsx/frontend/libpicofe,ports}
if [[ -f web/emu/source.tar.gz && "${REGENERATE:-0}" != 1 ]]; then
  tar -C "$SRC" -xzf web/emu/source.tar.gz ./pcsx ./ports
else
  # Only needed to recreate the bundled third-party sources from scratch.
  git -C .tools/pcsx archive e18c57469424764a191275868fa292da5899cb42 | tar -xf - -C "$SRC/pcsx"
  git -C .tools/pcsx/frontend/libpicofe archive a2697389e76744cfa0c56c13a172845c45ede719 | tar -xf - -C "$SRC/pcsx/frontend/libpicofe"
  cp .tools/emsdk/upstream/emscripten/cache/ports/zlib.4.tar.gz "$SRC/ports/"
fi
cp emulator/{bridge.c,build.sh} "$SRC/emulator"
cp emulator/README.md web/emu/COPYING.txt "$SRC"
cp web/{index.html,player.css,player.mjs,console.mjs,pigeon.png,symbols.svg} "$SRC/player"
cp web/fonts/* "$SRC/player/fonts/"
tar -C "$SRC" --mtime=2026-01-01 --sort=name --owner=0 --group=0 --mode='u+rwX,go+rX,go-w' \
  -cf - . | gzip -9n > build/pcsx-source.tar.gz
mv build/pcsx-source.tar.gz web/emu/source.tar.gz
