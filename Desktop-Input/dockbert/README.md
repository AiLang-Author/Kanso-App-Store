# Dockbert

A dock-like Deskbar alternative.

- Upstream: https://github.com/HaikuArchives/DockBert, version 1.0.2b1. The source here is that release with Kanso edits.
- Licence: BSD (3-clause), file `LICENSE`
- Store category: Desktop-Input; Deskbar section: Desktop applets
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_Dockbert
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start Dockbert. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: Bubble.h, InnerPanel.cpp, InnerPanel.h, InnerPanelIcons.cpp, PanelWindowView.cpp, TabListView.cpp, Utilities.h.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
