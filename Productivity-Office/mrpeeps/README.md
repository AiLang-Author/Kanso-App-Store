# MrPeeps

A simple, powerful contact manager.

- Upstream: https://github.com/HaikuArchives/MrPeeps, version 1.2. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_MrPeeps
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start MrPeeps. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-25; nobody has started it yet.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: BitmapView.cpp, DataView.cpp, Formatting.cpp, PeepsWindow.cpp, PeopleList.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
