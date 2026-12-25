# PhantomLimb

Generate tones and test your discrimination of frequency deltas.

- Upstream: https://github.com/HaikuArchives/PhantomLimb, version 1. The source here is that release with Kanso edits.
- Licence: Public Domain, file `LICENSE`
- Store category: Multimedia-Audio; Deskbar section: Graphics & Media
- Status: does not build yet.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_PhantomLimb
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start PhantomLimb. Its window should open and stay open.

## What does not work

It does not build: `kanso_bin_PhantomLimb` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
