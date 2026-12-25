# Eventual

A time management system.

- Upstream: https://sourceforge.net/projects/eventual/, version 1.0. The source here is that release with Kanso edits.
- Licence: MIT, file `License.txt`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: not tested yet. Its three programs compiled and linked with the Kanso kits on 2026-12-25; nobody has started them yet.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_EventualEditor kanso_bin_EventualServer kanso_bin_EventualPreferences
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start Eventual Editor and Eventual Preferences. Each window should open and stay open. Eventual Server runs without a window.

## What does not work

Not checked yet: nobody has recorded a test run.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
