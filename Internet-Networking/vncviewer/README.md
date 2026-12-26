# VNCViewer

VNC Viewer for BeOS and Haiku.

- Upstream: https://github.com/HaikuArchives/VNCViewer, version 3.3.1r6. The source here is that release with Kanso edits.
- Licence: GNU GPL v2, file `LICENCE.TXT`
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_VNCViewer
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start VNCViewer. Its window should open and stay open.

## What does not work

The 2026-12-24 note said the build failed. A package was packed after that. Nobody has recorded a test run.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: App.cpp, App.h, Connection.cpp, Connection.h, PassControl.cpp, Socket.cpp, VNCOptions.cpp, VNCOptions.h, WndConnection.cpp, WndConnection.h, WndLogin.cpp, rfbproto.h.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
