# FastTraX

Find files by name AND location, unlike Haiku's Find.

- Upstream: https://github.com/HaikuArchives/TraX/, version 1.1.1. The source here is that release with Kanso edits.
- Licence: GNU GPL v2, file `GPL`
- Store category: Files-Backup; Deskbar section: Graphics & Media
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_FastTraX
cmake --build build --target kanso_bin_TraX
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start FastTraX. Its window should open and stay open.

## What does not work

It does not build: `kanso_bin_FastTraX`, `kanso_bin_TraX` failed on 2026-12-24.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: dfa.c, dfa.h, express.c, fstype.c, obstack.c.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
