# Warzone 2100

Post-nuclear real-time strategy game with cooperative multiplayer and
in-game map/unit design.

- Upstream: https://github.com/Warzone2100/warzone2100, version 4.7.0
- Licence: GNU GPL v3 or later, file `COPYING`
- Store category: Games; Deskbar section: games
- Status: works with gaps

## Build

Requires the Kanso SDK (buildroot GCC 13.2), CMake, and Ninja.

The `kanso.build` script downloads the 4.7.0 source tarball (verified by
SHA-256), applies the BGLView double-buffer patch, cross-compiles with CMake
and Ninja, and installs the binary and game data. No manual steps.

## Dependencies

- SDL3 (in sysroot)
- OpenGL (Mesa, in sysroot)
- OpenAL-Soft (in sysroot)
- libcurl, libsqlite3, libzip (in sysroot)
- libogg, libvorbis, libopus, libtheora, libvpx (in sysroot)
- HarfBuzz, FreeType, libpng, fribidi (in sysroot)
- PhysicsFS, libsodium (in sysroot)
- glibc, libpthread, libdl, libstdc++ (base system)

## Test

Run `warzone2100` from the Deskbar or terminal. The game opens in windowed
mode (the launcher passes `--window`). The main menu should appear with the
campaign, skirmish and multiplayer options.

## What does not work

- SDL3 mouse grab and oversized window bugs are being fixed in a separate
  SDL2/SDL3 session. Until that lands, mouse capture and window sizing may
  misbehave.
- Vulkan backend is disabled (Kanso has no Vulkan); OpenGL only.
- Discord integration is disabled.
- Translations (NLS) are disabled in this build.

## Notes

One patch (`patches/0001-kanso-bglview-doublebuffer.patch`): relaxes the
SDL GL double-buffer check. Kanso's BGLView uses EGL surfaceless + FBO
rendering, which is effectively double-buffered (FBO -> BBitmap -> present),
but `GL_DOUBLEBUFFER` reports 0 for the default framebuffer. Without this
patch the game refuses to start.

The game bundles many third-party libraries in `3rdparty/` (fmt, glm, glad,
quickjs, re2, SQLiteCpp, etc.). CMake uses system libraries where available
and falls back to bundled ones.
