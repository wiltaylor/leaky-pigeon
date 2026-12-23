# Building Leaky Pigeon 3D

## Play without building

The checked-in `web/` tree is ready to serve. `just run` opens the player on a loopback HTTP server, normally on port 8077. If that port is occupied, it chooses a free one. A recent browser with WebAssembly SIMD, Canvas 2D and Web Audio is required. Use a key press or tap to start audio.

## Disc

The reference development environment is x86-64 Linux. Install Bash, GNU Make 4.3 or later, CMake 3.21 or later, Ninja, ImageMagick 7, Git, curl, unzip, tar, gzip, coreutils and Python 3 with venv and pip or uv. For native emulator tests you also need a C compiler, zlib development files and a Chromium browser. The setup script uses uv and Python 3.12 when available.

```sh
./tools/setup.sh --tests
make -j4 disc
make release
```

The script verifies the Linux PSn00bSDK archive and puts the SDK and Python environment in `.tools/`. To use an existing SDK set the environment variable `SDK` to the directory containing `lib/libpsn00b/cmake/sdk.cmake`. The browser test uses `CHROME`, then the Chrome installation at `/opt/google/chrome/chrome`, then Playwright Chromium. The script downloads Chromium locally if needed.

* `src/main.c` polls port 1 and runs the game once per NTSC field.
* `src/game.c` simulates movement and collisions in sixteenths of a centimetre in a coordinate system moving with the bird. It also handles pickups, deliveries, scoring, deadlines, the mayor and the idle demo.
* `tools/models.py` builds indexed polygon meshes, fixed-point sine tables and the eight pedal positions. `src/models.c` transforms vertices in triples on the PlayStation GTE. `src/scene.c` positions the camera and controls the articulated wings and head. `src/traffic.c` draws vehicles, pickups, hazards and shadows.
* `src/city.c` projects the curved road, storefronts, palms and buildings. The engine divides nearby textured surfaces into smaller polygons to limit affine distortion.
* `src/gpu.c` sorts the models into 1,536 depth buckets, combines them with the backdrop and HUD, and double-buffers the GPU command lists. `src/cues.c` projects the aiming and steering markers, and `src/ui.c` draws the menus and newspapers.
* `tools/cast.py`, `tools/streets.py`, `tools/lettering.py`, `tools/title.py` and `tools/skies.py` compile the artwork into the texture banks in `build/art`.
* `tools/audio.py` synthesizes the instruments and effects and encodes them as ADPCM. `src/sound.c` sequences the music across 12 SPU voices and reserves another 12 for effects.
* `CMakeLists.txt` links the assets into the executable. The SDK invokes mkpsxiso with `disc/iso.xml` to create a Mode 2 BIN and CUE in `build/psx/`.
* `tools/disc.py` exports a 2048-byte-per-sector ISO from the data track. The copy in `web/` is used for both emulation and downloading.
* `tools/player.py` bundles the WebAssembly core, the ISO, the player and the emulator source into a single offline HTML file. `make source` also creates the project source ZIP. All release downloads and their SHA-256 checksums are written to `release/`.

Use `make trial` to write `build/trial.iso` while keeping the current web player and release ISO intact. Run `make disc` to export the normal copies again.

The build stages the three disc files under `build/psx/track/` with the release timestamps. A fresh checkout with the same toolchain and inputs can reproduce the published ISO and raw disc byte for byte.

## Browser emulator

The site loads the compiled PCSX ReARMed core in `web/emu/`. `emulator/bridge.c` provides its libretro frontend, including disc loading, digital controller input, framebuffer conversion and stereo samples. The player in `web/console.mjs` and `web/player.mjs` handles the browser APIs. The project includes all the core sources in `web/emu/source.tar.gz`.

To rebuild the emulator, run the following from the repository root.

```sh
./tools/setup.sh --emulator
make emulator
make release
```

This configuration uses Emscripten 7.0.5 with a software GPU, the CPU interpreter and high-level BIOS emulation. See [emulator build notes](../emulator/README.md). The assembly and linking steps take place locally. The player needs no server-side emulator or proxy.

## Verification

```sh
make test
```

The host-side rule tests link `src/game.c` with stubbed graphics and sound. To add sanitizers, run `make -B rules SANITIZE=-fsanitize=address,undefined`. The disc tests parse the ISO, read the boot file and check the EXE entry point and load bounds. They also compare all sector payloads and packaged downloads.

The campaign runner boots the ISO in native PCSX ReARMed. It observes the emulated RAM through the linker map to steer using only controller input. It records the inputs in `build/campaign/run.json` and captures screens, including all three front pages. It reports model triangles, field timing and GPU command list usage, and checks for overflows. The WebAssembly test replays those same inputs in Chromium and compares the images. The player test separately exercises real-time input, audio, touch, fullscreen, restart, disc download and offline operation.

Optional compatibility checks are available.

```sh
PLAYWRIGHT_BROWSERS_PATH="$PWD/.tools/browsers" .tools/venv/bin/python -m playwright install firefox webkit
make test-web

./tools/setup.sh --redux
make test-redux

DUCKSTATION=/path/to/duckstation-qt make test-duck
```

The browser engines require their normal system libraries. The [PCSX-Redux CLI](https://pcsx-redux.consoledev.net/cli_flags/) checks use FFmpeg, the extracted AppImage, OpenBIOS, a 2 MB memory configuration and Lua controller input. Set `REDUX` to override the extracted AppImage root. The optional DuckStation check requires Xvfb, an OpenGL driver and DuckStation with its resources. It uses a separate display and temporary settings under `build/`. It will use the PCSX-Redux copy of OpenBIOS unless `OPENBIOS` points to another copy.

## GitHub Pages

GitHub Pages serves the root of the `gh-pages` branch. This branch is just the contents of `web/`. All URLs inside the player are relative, so it can be hosted in a subdirectory. To update an existing deployment after committing the tested web build, run the following from the repository root.

```sh
git push origin main
git subtree push --prefix=web origin gh-pages
```

Keep the emulator source archive and license alongside the deployed runtime. See [GitHub's guide to configuring a Pages source](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site).
