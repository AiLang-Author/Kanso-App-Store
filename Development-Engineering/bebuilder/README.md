# BeBuilder

BeBuilder is a GUI designer for BeOS.

- Upstream: https://github.com/HaikuArchives/BeBuilder, version 0.5.2~git. The source here is that release with Kanso edits.
- Licence: Be Sample Code License, file `LICENSE`
- Store category: Development-Engineering; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_BeBuilder
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start BeBuilder. Its window should open and stay open.

## What does not work

The 2026-12-24 note said the build failed. A package was packed after that. Nobody has recorded a test run.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: BuilderMenu.cpp, CodeLine.cpp, ProjectCodeGenerator.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
