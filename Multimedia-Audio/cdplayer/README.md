# CDPlayer

A 'remote control' for the CD-ROM drive.

- Upstream: https://github.com/HaikuArchives/CDPlayer, version 1.0. The source here is that release with Kanso edits.
- Licence: Be Sample Code License, file `LICENSE`
- Store category: Multimedia-Audio; Deskbar section: Graphics & Media
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_CDPlayer
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start CDPlayer. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: CDDBSupport.cpp, TrackMenu.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
