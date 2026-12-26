# CatKeysEditor

A tool to translate catkeys used to localize Haiku apps.

- Upstream: https://github.com/puckipedia/BeLocalized, version 0.1.2. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Development-Engineering; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_CatKeysEditor
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start CatKeysEditor. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-25; nobody has started it yet.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
