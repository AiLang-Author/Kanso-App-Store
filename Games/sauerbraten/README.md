# Sauerbraten

First-person shooter with cooperative in-game map editing (Cube 2 engine).

- Upstream: https://sauerbraten.org, 2020-12-29 edition
- Licence: Zlib (engine), see `LICENSE`
- Store category: Games; Deskbar section: games
- Status: works with gaps

## Build

`App-Store-Scripts-Tools-Packager/kpac-port.sh Games/sauerbraten` does it all.
It downloads the 2020-12-29 edition (940 MB with the game data), SDL2_image
2.8.2 and SDL2_mixer 2.8.0, checks their SHA-256, and compiles them with the
Kanso compiler. SDL2 comes from the Kanso OS checkout in `KANSO_OS_DIR`.

## Dependencies

- kanso_base 2026.4 or newer: OpenGL, media kit, zlib, libvorbis, C and C++
  libraries
- In the package: SDL2 2.28.5, SDL2_image 2.8.2, SDL2_mixer 2.8.0

## Test

Start `sauerbraten` from the Deskbar and let it download the game. The menu cursor is where the mouse is.
Start a bot match and check the picture, the sound and aiming.

## What does not work

- Aiming stops when the mouse leaves the window. Kanso does not hold the mouse
  in a window.
- Game controllers.

## Notes

The game carries its own copy of SDL2, built from the Kanso OS 3D kit
(`src/kanso/kits/3d`) with `kanso-sdl.sh`. It has no game controller support
yet. Sound goes through BSoundPlayer. The mouse is not held in the window.

One patch, `patches/0001-kanso-menu-cursor-follows-screen.patch`: the menu
cursor follows the mouse cursor. The `guisens` setting has no effect now.

The game's licence allows its maps, models and sounds to be passed on only in
the original, unmodified archive. The package has none of them. The first
start of `sauerbraten.sh` asks, downloads that archive (940 MB) from this
repository's releases or from SourceForge, checks its SHA-256 and unpacks it.

The game files, settings and saved games are in `.sauerbraten` in the user's
home. Removing the package leaves that folder.

Left out of SDL2_image, because the game has only JPEG and PNG pictures:
SDL2IMAGE_WEBP, SDL2IMAGE_AVIF, SDL2IMAGE_JXL, SDL2IMAGE_TIF. Left out of
SDL2_mixer, because the game has only Ogg Vorbis and WAV sound: SDL2MIXER_OPUS,
SDL2MIXER_FLAC, SDL2MIXER_MOD, SDL2MIXER_MIDI, SDL2MIXER_MP3,
SDL2MIXER_WAVPACK. Their examples and tests are not built: SDL2IMAGE_SAMPLES,
SDL2IMAGE_TESTS, SDL2MIXER_SAMPLES, SDL2MIXER_CMD.
