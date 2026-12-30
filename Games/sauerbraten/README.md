# Sauerbraten

First-person shooter with cooperative in-game map editing (Cube 2 engine).

- Upstream: https://sauerbraten.org, 2020-12-29 edition
- Licence: Zlib (engine), see `LICENSE`
- Store category: Games; Deskbar section: demos
- Status: works with gaps

## Build

The `kanso.build` script downloads the engine source, SDL2 with Kanso video
backend patches, SDL2_image, and SDL2_mixer, then compiles and links everything.
No manual steps.

Game data (1.1 GB) is downloaded from SourceForge during the build.

## Dependencies

- OpenGL (Mesa, in sysroot)
- glibc, libpthread, libdl, libstdc++ (base system)
- zlib (in sysroot)

## Test

Run `sauerbraten` from the Deskbar or terminal. The game opens a Haiku window
with the main menu. Single-player and multiplayer work.

## What does not work

- Mouse grab does not release (SDL2 Haiku backend bug).
- Mouse cursor is super accelerated inside the window (SDL2 Haiku backend bug).
- Audio may not work depending on PipeWire/ALSA state.

## Notes

Builds a custom SDL2 (2.28.5) with the Kanso/Haiku video backend compiled in.
The SDL2 shared library is installed alongside the game. SDL2_image (2.8.2)
and SDL2_mixer (2.8.0) are built statically.
