#!/usr/bin/env bash
# Build the browser frontend from source. Run from the project root.
set -e
ROOT="$(pwd)"
export EMSDK_QUIET=1
if [ -f .tools/emsdk/emsdk_env.sh ]; then
  source .tools/emsdk/emsdk_env.sh
fi
CORE="${CORE:-$ROOT/.tools/pcsx}"
OUT="${OUT:-$ROOT/web/emu}"
mkdir -p "$OUT"
# Keep the core's two revision strings and build time stable in a source
# tarball, even when there is no .git directory or the parent is a project.
export SOURCE_DATE_EPOCH=1797984000
echo '#define REV "e18c574"' > "$CORE/include/revision.h"
emmake make -C "$CORE" -f Makefile.libretro -o include/revision.h -W frontend/main.c -j8 \
  platform=emscripten HAVE_CHD=0 'GIT_VERSION=" e18c574"'
# The core makefile names its static archive .bc. clang recognizes .a.
cp "$CORE/pcsx_rearmed_libretro_emscripten.bc" "$CORE/pcsx.a"
emcc -O3 -msimd128 -sUSE_ZLIB=1 -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createPSX \
  -sENVIRONMENT=web,worker -sEXPORTED_RUNTIME_METHODS=FS,ccall,HEAPU8,HEAP16 \
  -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=2097152 -sFILESYSTEM=1 -sALLOW_MEMORY_GROWTH=0 \
  -I"$CORE/deps/libretro-common/include" emulator/bridge.c \
  "$CORE/pcsx.a" -o "$OUT/psx.mjs"
cp "$CORE/COPYING" "$OUT/COPYING.txt"
