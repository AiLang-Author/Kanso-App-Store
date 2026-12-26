# SimpleBackup

Graphical interface to run the zip command.

- Upstream: https://perelandra0x309.github.io/simplebackup, version 2.0.1. The source here is that release with Kanso edits.
- Licence: BSD (3-clause), file `License`
- Store category: Files-Backup; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_SimpleBackup
cmake --build build --target kanso_bin_SimpleBackupQueue
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start SimpleBackup. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: SBSettings.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
