# Organizer

An organizer to keep track on your appointments, notes and stuff.

- Upstream: https://github.com/HaikuArchives/Organizer, version 0.1. The source here is that release with Kanso edits.
- Licence: Public Commons, file `LICENSE`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_Organizer
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start Organizer. Its window should open and stay open.

## What does not work

The 2026-12-24 note said the build failed. A package was packed after that. Nobody has recorded a test run.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: editApointmentView.cpp, editScriptView.cpp, exportView.cpp, glView.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
