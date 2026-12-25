# DebugMonitor

A tiny but useful software for debugging.

- Upstream: https://github.com/HaikuArchives/DebugMonitor, version 0.1.1~20181227. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Development-Engineering; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_DebugMonitor
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start DebugMonitor. Its window should open and stay open.

2026-12-25: it started and kept running in the test VM, but no window opened.

## What does not work

No window opens. It waits for the larger debugger project: the debugger has to
be rebuilt and connected to the current kernel, glibc and GCC 13. See
`docs/plan/KIT_GAPS.md` in Kanso OS.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
