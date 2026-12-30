# SuperTuxKart

Family-friendly kart racing game with single-player campaign, split-screen
multiplayer, and online play.

- Upstream: https://github.com/supertuxkart/stk-code, version 1.5
- Licence: GNU GPL v3 or later (code), mixed (data), file `COPYING`
- Store category: Games; Deskbar section: games
- Status: works

## Build

Requires the Kanso SDK (buildroot GCC 13.2) and CMake.

The `kanso.build` script downloads the 1.5 source package (693 MB, includes
game data, verified by SHA-256), cross-compiles with CMake, and installs the
binary and data. No patches needed. No manual steps.

## Dependencies

- SDL2 (in sysroot, with Kanso/Haiku video backend)
- OpenGL (Mesa, in sysroot)
- OpenAL-Soft (in sysroot)
- libcurl, libsqlite3 (in sysroot)
- libogg, libvorbis (in sysroot)
- HarfBuzz, FreeType, libpng, libjpeg (in sysroot)
- OpenSSL (in sysroot)
- zlib (in sysroot)
- glibc, libpthread, libdl, libstdc++ (base system)

## Test

Run `supertuxkart` from the Deskbar or terminal. The game opens in windowed
mode (1024x768) with the main menu. Audio plays immediately. Try a quick
race to verify rendering and input.

## What does not work

- Vulkan backend is disabled (Kanso has no Vulkan); OpenGL only.
- WiiMote input is disabled (no Bluetooth stack).
- In-game recorder is disabled (no libopenglrecorder).
- SDL sensor support missing (harmless warning).
- SDL mouse grab bugs (being fixed in separate SDL2/SDL3 session).

## Notes

Builds clean from upstream source — no patches required. The game uses its
own bundled Irrlicht fork (Antarctica Rendering Engine), Bullet physics,
ENet networking, AngelScript, and other third-party libraries.

The `--allow-shlib-undefined` linker flag is needed because the sysroot's
OpenAL links `libmedia.so` which has symbols resolved at runtime by the
Kanso media plugin.
