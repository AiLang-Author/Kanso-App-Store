# OpenCE

Open-source recreation of Halo: Combat Evolved (Xbox), from the OpenCommunityEdition decompilation.

- Upstream: https://github.com/OpenCommunityEdition/OpenCE, branch main
- Licence: GNU AGPL v3, file `LICENSE`
- Store category: Games; Deskbar section: games
- Status: works with gaps

## Build

Requires the Kanso SDK (buildroot GCC 13.2) and SDL3 headers in the sysroot.

The `kanso.build` script downloads the source, applies the 64-bit port patch,
compiles all 1004 object files, and links the binary. No manual steps.

## Dependencies

- SDL3 (in sysroot, provides window and input via Haiku video backend)
- OpenGL (Mesa, in sysroot)
- glibc, libpthread, libdl, libstdc++ (base system)

## Test

Run `opence` from the Deskbar or terminal. A Haiku window titled "Halo"
opens. The game needs retail Halo CE map data to proceed past the data check
screen; without it, a small dialog appears.

## What does not work

- Audio: SDL3 on Kanso has no audio backends compiled in. The game runs silent.
- Gamepad/joystick: SDL3 on Kanso has no joystick backends. Keyboard and mouse only.
- Config save: the game tries to write `config.toml` to its install directory.
  Needs the jail mount scheme from `JAIL_MOUNTS.md` or a writable user path.
- Game data: retail Halo CE assets must be provided separately (see `game-data.toml`).

## Notes

This is a brute-force 64-bit (LP64) port. Upstream targets 32-bit x86 with
clang. The patch disables 1,199+ static assertions that check 32-bit struct
layouts and adapts MSVC integer literal suffixes and calling conventions for
GCC. The Xbox memory model (fixed addresses at 0x80000000) works on 64-bit
because those addresses are in the lower 4 GB and `mmap` with
`MAP_FIXED_NOREPLACE` succeeds.

The `opence_stubs.c` file provides stubs for MSVC intrinsics
(`_ReadWriteBarrier`, `release_assert_failed`, `__swap_float`).

The build injects Haiku video driver hints and graceful SDL_Init fallback
for missing audio/joystick backends via inline sed patches.
