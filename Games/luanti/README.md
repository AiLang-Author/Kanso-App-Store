# Luanti

Voxel game engine, formerly Minetest, with a browser for games and mods.

- Upstream: https://github.com/luanti-org/luanti, version 5.18.1.
  Package version 5.18.1.1: the last number counts Kanso's own changes.
- Licence: GNU LGPL v2.1 or later, file `COPYING.LESSER`; media, file `LICENSE.txt`
- Store category: Games; Deskbar section: Games
- Status: works with gaps

## Build

    App-Store-Scripts-Tools-Packager/kpac-port.sh Games/luanti

It downloads the source, checks the SHA-256, applies `patches/`, and compiles
with the Kanso compiler and CMake. SDL2 comes from the Kanso OS checkout in
`KANSO_OS_DIR`. The sysroot needs the headers and libraries listed below.

## Dependencies

- kanso_base 2026.4 or newer
- SDL2 2.28.5 (in the package)
- OpenAL Soft 1.25.2 and libzip 1.10.1 (in the package, built by
  `kanso-game-lib.sh`)
- OpenGL (Mesa), libcurl, OpenSSL, SQLite, PostgreSQL client, FreeType,
  libpng, libjpeg, Ogg, Vorbis, GMP, zlib and zstd

## Test

Run `luanti` from the Deskbar or a terminal. A window of 800x600 opens with the
main menu. Under Start Game, press New, make a world and play it: blocks, sky
and the item bar must appear.

## What does not work

- Game controllers: Kanso's SDL2 has no support for them yet.
- Translations: the build has ENABLE_GETTEXT off. The program is in English.

## Notes

The package has only the engine and "Development Test", a plain test game.
Players get real games, such as Minetest Game or VoxeLibre, in the Content tab.

- `0001-sdl-joystick-init-not-fatal.patch`: the game did not start because SDL
  has no joystick support.
- `0002-glibc-builtin-wchar-encoding.patch`: Kanso has no gconv modules, which
  broke all text.
- `0003-install-content-async.patch`: the window did not answer while a
  downloaded game was copied to its folder. The copy now runs in the
  background, the icon keeps moving and the page says "Installing...".

Settings and worlds are in `~/.minetest`. The launcher writes the first
settings file, with the window size. It never changes an existing one.
The Lua is the engine's own copy, because Kanso has no LuaJIT.
