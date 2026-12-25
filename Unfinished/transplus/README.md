# libtransplus (parked)

Extension to the data-stream translation kit.

- Upstream: https://github.com/HaikuArchives/TransPlus, version 0.6. The source here is that release with Kanso edits.
- Licence: GNU GPL v2, file `LICENSE`
- Store category: none while it is parked
- Status: does not build

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_TransPlus
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start libtransplus. Its window should open and stay open.

## What does not work

Parked on 2026-12-25: it is a library for writing file-format translators. It is not a program, and no app in the store uses it.

It does not build: `kanso_bin_TransPlus` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
