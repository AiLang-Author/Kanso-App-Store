# FontBoy

A small application to show your installed fonts.

- Upstream: https://github.com/HaikuArchives/FontBoy, version 0.9.8. The source here is that release with Kanso edits.
- Licence: Artistic, file `LICENSE`
- Store category: Graphics-Design; Deskbar section: Graphics & Media
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_FontBoy
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start FontBoy. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-25; nobody has started it yet.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: ListWindow.cpp, Prefs.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
