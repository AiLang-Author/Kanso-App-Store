# HakiDecors (parked)

A pack of window decoratos for Haiku

- Upstream: https://github.com/s40in/HakiDecors, version 0.1~git. The source here is that release with Kanso edits.
- Licence: MIT, file `MIT`
- Store category: none while it is parked
- Status: does not build

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_HakiDecors
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start HakiDecors. Its window should open and stay open.

## What does not work

Parked on 2026-12-25: it is a pack of window decorations. It is an add-on for the display server, not a program.

It does not build: `kanso_bin_HakiDecors` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
