# Leaky Pigeon 3D

**[Play in your browser](https://wiltaylor.github.io/leaky-pigeon/)** · [Download the PS1 ISO](https://github.com/wiltaylor/leaky-pigeon/releases/latest/download/LeakyPigeon.iso) · [All downloads](https://github.com/wiltaylor/leaky-pigeon/releases/latest)

Mayor Crumb banned feeding pigeons. Now someone has to tell the press where all the bread went.

[![Footage from the PlayStation disc. Fly over City Hall, deliver a secret, splat a cyclist at Sunset Pier and chase the mayor on Neon Mile.](docs/gameplay.webp)](https://wiltaylor.github.io/leaky-pigeon/)

Fly behind a pigeon through City Hall, Sunset Pier and Neon Mile. Bank around corners, grab yellow files, deliver them to the **PRESS** van and poop on passing cyclists. Each route has two quotas and a deadline. Get the story on the front page of *The Daily Coo* and catch the mayor on his getaway bike.

<a href="docs/leak1.png"><img src="docs/leak1.png" width="32%" alt="A headline breaks at City Hall"></a>
<a href="docs/splat2.png"><img src="docs/splat2.png" width="32%" alt="A cyclist gets splatted on Sunset Pier"></a>
<a href="docs/umbrella.png"><img src="docs/umbrella.png" width="32%" alt="The mayor deploys his umbrella on Neon Mile"></a>

**First flight** — Press Enter to start. Steer left towards the yellow file. Once it lands on your back, cross to the right and hold C in the press van’s lane. Line up with a cyclist and hold Space. Leave the [title screen](docs/title.png) idle for 12 seconds to watch a demo.

## Play locally

With [just](https://github.com/casey/just) and Python 3 installed, run the following in a terminal.

```sh
git clone https://github.com/wiltaylor/leaky-pigeon.git
cd leaky-pigeon
just run
```

This opens the game in your default browser. Leave the terminal running and press Ctrl+C when finished. The prebuilt disc, WebAssembly emulator, fonts and sounds are included. For a local server without opening a browser, use `just serve` or `python3 tools/lan.py --port 8077`.

To play on another device on your Wi-Fi, use `just lan` on Linux and open the printed URL. The server accepts requests from the selected subnet only. To set the host address, subnet and port yourself, use a command such as `just lan 192.168.1.10/24 8765`. Your firewall and wireless network need to allow the connection.

## Controls

| Action | PS1 controller | Keyboard |
| --- | --- | --- |
| Steer left or right | Left or Right | ← or →, A or D |
| Climb or dive | Up or Down | ↑ or ↓, W or S |
| Poop or confirm | Cross | Space or X |
| Leak a file or go back | Circle | C or Z |
| Start or pause | Start | Enter |
| Flight School at the title | Select | Backspace or Right Shift |

The web player also supports touch and standard gamepads. Click or tap the game screen to start or pause. Use **H** for controls, **M** for mute and **F** for fullscreen.

* Fly forward automatically. Follow the yellow arrows to align with a file. Green brackets mean you’re on course. The D-pad and left analog stick both work.
* Match the van’s lane and hold Circle to toss the folder. A new headline runs along the bottom of the screen. If the van leaves, keep the file for the next one.
* Hold Cross for repeat shots. Tap when the brackets around a helmet turn green for 250 extra points. Chain hits within four seconds for up to a 5× multiplier.
* Dodge gulls and drones. Toast restores a heart and gives five seconds of rapid fire.
* Beat the mayor to unlock Overtime. There is no deadline. Every four leaks move you to another district. High scores last until you reset the console.

## Choose a download

Version 2.0.0 is the 3D game. The [original 2D release](https://github.com/wiltaylor/leaky-pigeon/releases/tag/v1.0.0) is still available.

| File | How to use it |
| --- | --- |
| [LeakyPigeon.iso](https://github.com/wiltaylor/leaky-pigeon/releases/latest/download/LeakyPigeon.iso) | Open as a disc in a PS1 emulator. Use controller port 1. |
| [LeakyPigeon-bin-cue.zip](https://github.com/wiltaylor/leaky-pigeon/releases/latest/download/LeakyPigeon-bin-cue.zip) | Extract both files into one folder and open the CUE for a raw Mode 2 disc. |
| [LeakyPigeon.html](https://github.com/wiltaylor/leaky-pigeon/releases/latest/download/LeakyPigeon.html) | Save and open in a current desktop browser for offline play. |
| [LeakyPigeon-web.zip](https://github.com/wiltaylor/leaky-pigeon/releases/latest/download/LeakyPigeon-web.zip) | Extract to any static HTTP host. Serve `.mjs` as JavaScript and `.wasm` as `application/wasm`. |

This is original one-player NTSC PlayStation homebrew. The ISO contains an ISO 9660 filesystem with `SYSTEM.CNF` and a PS-X EXE for the console's MIPS processor. The console’s Geometry Transformation Engine projects the 3D character models. The GPU draws the 320 × 240 picture and the SPU plays the music and sound effects. The browser runs the exact same disc through [PCSX ReARMed](https://github.com/libretro/pcsx_rearmed) compiled to WebAssembly with its high-level BIOS emulation. No Sony firmware is included.

Tested in PCSX ReARMed, [PCSX-Redux](https://github.com/grumpycoders/pcsx-redux) and [DuckStation](https://github.com/stenzek/duckstation). The latter two tests used OpenBIOS from PCSX-Redux and a full disc boot. A standalone emulator may require you to provide a BIOS. Physical hardware has not been tested.

## Build and test

See [the build guide](docs/build.md) for the toolchain, source layout, release steps and compatibility checks. The game is written in C. `just setup` installs the build and test dependencies inside this checkout on x86-64 Linux. `just build` rebuilds the disc and `just test` checks the game in the native and browser emulators.

## Credits and third-party software

* The ISO uses the unmodified libraries from [PSn00bSDK 0.24](https://github.com/Lameguy64/PSn00bSDK/tree/v0.24), distributed under [MPL 2.0](https://github.com/Lameguy64/PSn00bSDK/blob/v0.24/LICENSE.md). The disc includes a source notice.
* The browser emulator's [corresponding source archive](web/emu/source.tar.gz), [build notes](emulator/README.md) and [GPL text](web/emu/COPYING.txt) are included. The game disc is separate from the emulator.
* The player uses Barlow and Barlow Condensed under the [SIL Open Font License](web/fonts/OFL.txt).
* The title and distant skies use original art generated with OpenAI's built-in image generation tool. The [title prompt](assets/title-prompt.txt), [sky prompt](assets/skies-prompt.txt) and source PNGs are in `assets/`. The polygon models, pixel sprites, street textures, lettering, sounds and musical arrangements are defined in the source tree. The gameplay preview and screenshots are captures of the PS1 disc made in PCSX ReARMed.
