#!/usr/bin/env bash
set -eu
ROOT="$PWD"
APP="${REDUX:-$ROOT/.tools/redux/squashfs-root}"
BIOS="$APP/usr/share/pcsx-redux/resources/openbios.bin"
FILE="$(realpath "${1:-web/LeakyPigeon.iso}")"
OUTPUT="$ROOT/build/redux-$(basename "$FILE")"
mkdir -p "$OUTPUT"
cd "$OUTPUT"
LD_LIBRARY_PATH="$APP/usr/lib" timeout 65 "$APP/AppRun" -cli -portable -testmode -softgpu \
  -noupdate -no-webserver -no-gdb -2mb -iso "$FILE" -bios "$BIOS" -run \
  -dofile "$ROOT/tests/redux.lua" > log.txt 2>&1
tail -15 log.txt
for x in title street leak; do
    ffmpeg -loglevel error -y -f rawvideo -pixel_format bgr555le -video_size 320x240 \
        -i "$x.bgr555" -vf scale=640:480:flags=neighbor -frames:v 1 "$x.png"
done
