# PCSX ReARMed browser runtime

The WebAssembly program is the libretro PCSX ReARMed core with a small
C frontend. Source for this build is distributed under GNU GPL version 2
or later. See `COPYING.txt` and the individual copyright notices in the
source files. The PlayStation game in the ISO is a separate work.

This archive includes the following inputs.

* libretro/pcsx_rearmed e18c57469424764a191275868fa292da5899cb42, unmodified
* notaz/libpicofe a2697389e76744cfa0c56c13a172845c45ede719, unmodified
* zlib 1.4 as downloaded by the Emscripten port
* The libretro bridge, build script and player sources

Use a Linux build environment with GNU Make, Python 3, Git and Bash.
Install and activate Emscripten SDK 7.0.5 and source emsdk_env.sh. From
the directory containing this README, run

    CORE="$PWD/pcsx" OUT="$PWD/out" bash emulator/build.sh

This produces psx.wasm and psx.mjs. The first build may fetch the
Emscripten zlib port. For an offline build, the corresponding zlib source
archive is included in ports. The upstream build may emit Git version
warnings outside a checkout. They affect the version string only.
This build uses HLE, the interpreter and software GPU without threads.
It contains no Sony firmware.

The JS and CSS under player are provided in source form. For use with
the separate game, copy the two runtime files and COPYING.txt into
player/emu, place LeakyPigeon.iso next to index.html, and serve player
from a static HTTP server with the application/wasm MIME type.
