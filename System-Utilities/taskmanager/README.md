# TaskManager

Cool NT-like system and process monitor.

**Needs repair.** It works through an add-on that a package cannot carry yet, so it is not in the store.

- Upstream: https://github.com/HaikuArchives/TaskManager, version 0.1.7. The source here is that release with Kanso edits.
- Licence: Apache v2, file `LICENSE.TXT`
- Store category: System-Utilities; Deskbar section: System
- Status: does not build yet.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_TaskManager
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start TaskManager. Its window should open and stay open.

## What does not work

It does not build: `kanso_bin_TaskManager` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
