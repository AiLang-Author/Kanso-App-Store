# BShisen

BShisen is a Majong style game made for Haiku.

- Upstream: https://github.com/HaikuArchives/BShisen, version 1.2. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Games; Deskbar section: Demos
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_BShisen
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start BShisen. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: BitmapControl.cpp, GameWindow.cpp, Hall.cpp, Prefs.cpp, Shisen.cpp, Tiles.cpp, array2d.h, board.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
