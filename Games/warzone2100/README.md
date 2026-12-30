# Warzone 2100

Post-nuclear real-time strategy game with cooperative multiplayer and
in-game map/unit design.

- Upstream: https://github.com/Warzone2100/warzone2100, version 4.7.0
- Licence: GNU GPL v3 or later, file `COPYING`
- Store category: Games; Deskbar section: games
- Status: works with gaps

## Build

`App-Store-Scripts-Tools-Packager/kpac-port.sh Games/warzone2100` does it all: it
downloads the source and game data, checks the SHA-256, and compiles with the
Kanso compiler, CMake and Ninja. SDL3 comes from the Kanso OS checkout in
`KANSO_OS_DIR`. The game's own build also downloads one texture pack
(`high.wz`) and checks its SHA-512; it is kept in the build cache.

## Dependencies

- kanso_base 2026.4 or newer
- SDL3 3.5.3 (in the package)
- OpenAL Soft 1.25.2 and libzip 1.10.1 (in the package)
- PhysicsFS 3.2.0, libsodium 1.0.20, Opus 1.5.2, Theora 1.1.1, FriBidi 1.0.16,
  HarfBuzz 8.3.0 and libvpx 1.14.1 (linked into the program)
- OpenGL (Mesa), libcurl, SQLite, Ogg, Vorbis, FreeType, libpng (base system)
- glibc, libpthread, libdl, libstdc++ (base system)

## Test

Run `warzone2100` from the Deskbar or terminal. The game opens in windowed
mode (the launcher passes `--window`). The main menu should appear with the
campaign, skirmish and multiplayer options.

## What does not work

- Game controllers.
- Vulkan backend is disabled (Kanso has no Vulkan); OpenGL only.
- Discord integration is disabled.
- The campaign videos are not in the package. The game says so at the start,
  and its FAQ on wz2100.net tells how to add them.
- Multiplayer uses direct TCP connections, the game's default. Games hosted
  over GameNetworkingSockets, the second kind, cannot be joined: that library
  needs Protobuf, which Kanso does not have.
- Translations (NLS) are disabled in this build.

## Notes

`kanso-game-lib.sh` builds the libraries Kanso OS does not have, from checked
sources.

The game carries its own copy of SDL3, built from the Kanso OS 3D kit
(`src/kanso/kits/3d`) with `kanso-sdl.sh`. It has no game controller support
yet. Sound goes through BSoundPlayer. The mouse is not held in the window.

Switched off: WZ_ENABLE_BACKEND_VULKAN, ENABLE_GNS_NETWORK_BACKEND,
ENABLE_DISCORD and ENABLE_NLS (see above), ENABLE_DOCS,
SQLITE_ENABLE_COLUMN_METADATA (Kanso's SQLite is built without it and the game
does not use it), and WZ_ENABLE_WARNINGS_AS_ERRORS, which would stop the build
on a harmless warning of another compiler version.

One patch (`patches/0001-kanso-bglview-doublebuffer.patch`): relaxes the
SDL GL double-buffer check. Kanso's BGLView uses EGL surfaceless + FBO
rendering, which is effectively double-buffered (FBO -> BBitmap -> present),
but `GL_DOUBLEBUFFER` reports 0 for the default framebuffer. Without this
patch the game refuses to start.

The game bundles many third-party libraries in `3rdparty/` (fmt, glm, glad,
quickjs, re2, SQLiteCpp, etc.). CMake uses system libraries where available
and falls back to bundled ones.
