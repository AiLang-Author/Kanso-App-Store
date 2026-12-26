# hdialog

Create GUI dialogs from shell scripts.

- Upstream: https://github.com/atalax/hdialog, version 0.2. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Development-Engineering; no Deskbar entry: it is a command-line tool
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_HDialog
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Run `hdialog --title Test --info "Hello from a script"`. A small window with the
text and an OK button should open.

2026-12-25: it did, in the test VM.

## What does not work

Only `--info` has been tried. The other dialog types are not tested.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: HDialog.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
