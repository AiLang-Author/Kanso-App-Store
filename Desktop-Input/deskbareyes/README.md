# DeskbarEyes

DeskbarEyes is a Desktop applet that puts a pair of eyes in your deskbar that follow your cursor.

- Upstream: https://github.com/HaikuArchives/DeskbarEyes, version 0.1.1. The source here is that release with Kanso edits.
- Licence: its own terms, file `licenses/deskbareyes`
- Store category: Desktop-Input; Deskbar section: Desktop applets
- Status: not tested yet. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_DeskbarEyes
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start DeskbarEyes. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
