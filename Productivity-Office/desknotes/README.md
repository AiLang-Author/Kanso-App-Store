# DeskNotes

A tool to put simple sticky notes on the Desktop.

- Upstream: https://github.com/HaikuArchives/DeskNotes, version 1.2.1. The source here is that release with Kanso edits.
- Licence: BSD (3-clause), file `LICENSE.txt`
- Store category: Productivity-Office; Deskbar section: Desktop applets
- Status: not tested yet. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_DeskNotes
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start DeskNotes. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
