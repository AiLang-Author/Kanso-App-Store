# SuperTuxKart

Family-friendly kart racing game with single-player campaign, split-screen
multiplayer, and online play.

- Upstream: https://github.com/supertuxkart/stk-code, version 1.5
- Licence: GNU GPL v3 or later (code), mixed (data), file `COPYING`
- Store category: Games; Deskbar section: games
- Status: works

## Build

`App-Store-Scripts-Tools-Packager/kpac-port.sh Games/supertuxkart` does it all: it
downloads the source and game data, checks the SHA-256, and compiles with the
Kanso compiler, CMake. SDL2 comes from the Kanso OS checkout in
`KANSO_OS_DIR`.

## Dependencies

- kanso_base 2026.4 or newer
- SDL2 2.28.5 (in the package)
- OpenGL (Mesa, in sysroot)
- OpenAL Soft 1.25.2 (in the package)
- HarfBuzz 8.3.0 (linked into the program)
- libcurl, libsqlite3 (in sysroot)
- libogg, libvorbis (in sysroot)
- FreeType, libpng, libjpeg (in sysroot)
- OpenSSL (in sysroot)
- zlib (in sysroot)
- glibc, libpthread, libdl, libstdc++ (base system)

## Test

Run `supertuxkart` from the Deskbar or terminal. The game opens in windowed
mode (800x600) with the main menu. Audio plays immediately. Try a quick
race to verify rendering and input.

## What does not work

- Vulkan backend is disabled (Kanso has no Vulkan); OpenGL only.
- WiiMote input is disabled (no Bluetooth stack).
- In-game recorder is disabled (no libopenglrecorder).
- SDL sensor support missing (harmless warning).
- Game controllers.

## Notes

The game carries its own copy of SDL2, built from the Kanso OS 3D kit
(`src/kanso/kits/3d`) with `kanso-sdl.sh`. It has no game controller support
yet. Sound goes through BSoundPlayer. The mouse is not held in the window.

Switched off: USE_WIIUSE and BUILD_RECORDER (see above), and CHECK_ASSETS,
which looks for a second copy of the data. USE_SYSTEM_ENET, USE_SYSTEM_MCPP and
USE_SYSTEM_SQUISH are off because Kanso does not have those libraries; the
game's own copies are used.

Builds clean from upstream source — no patches required. The game uses its
own bundled Irrlicht fork (Antarctica Rendering Engine), Bullet physics,
ENet networking, AngelScript, and other third-party libraries.

The `--allow-shlib-undefined` linker flag is needed because the sysroot's
OpenAL links `libmedia.so` which has symbols resolved at runtime by the
Kanso media plugin.
