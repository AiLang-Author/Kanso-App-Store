# BeBattle

A fun strategy board game.

- Upstream: https://github.com/HaikuArchives/BeBattle/, version 1.0.0. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Games; Deskbar section: Demos
- Status: works

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_BeBattle
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start BeBattle. Its window should open with the title picture and stay open.

2026-12-25: started 12 times out of 12 in the test VM, and tried by hand. It
needs a Kanso OS with the shared bitmap memory fix (b0d4eb85); without it, it
crashes on some starts.

## What does not work

Unknown play mechanics: there are no written rules, and nobody has played a
whole game on Kanso.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
