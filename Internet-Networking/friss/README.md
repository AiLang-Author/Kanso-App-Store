# friss

RSS and ATOM feeds reader.

- Upstream: https://pulkomandy/projects/fRiSS, version 0.9.0. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_friss
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start friss. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: fr_app.cpp, fr_fstringitem.cpp, fr_ftextview.cpp, fr_pref.cpp, fr_view.cpp, fr_view.h, parse_atom.cpp, parse_ics.cpp, parse_rss.cpp, xmlnode.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
