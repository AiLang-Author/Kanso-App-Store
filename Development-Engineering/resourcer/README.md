# Resourcer

A resource and attribute editor with an interface editor.

- Upstream: https://github.com/HaikuArchives/Resourcer, version 3.0. The source here is that release with Kanso edits.
- Licence: BSD (3-clause), file `LICENSE`
- Store category: Development-Engineering; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_Resourcer
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start Resourcer. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: BControlEditor.cpp, BSliderEditor.cpp, BTextViewEditor.cpp, BViewEditor.cpp, BViewEditor.h, DragOutlineListView.cpp, DrawingTidbits.cpp, EditingControl.cpp, EditingWindow.cpp, Filters.cpp, MenuEditor.cpp, WIND.cpp, WindowEditor.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
