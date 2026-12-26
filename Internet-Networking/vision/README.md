# Vision

A fast and full-featured native IRC client.

- Upstream: https://github.com/HaikuArchives/Vision/, version 0.10.6. The source here is that release with Kanso edits.
- Licence: MPL v1.1, file `LICENSE`
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_Vision
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`, and: `kanso_bnetapi`, `kanso_tracker`, `kanso_translation`. No other packages.

## Test

Start Vision. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: ChannelAgent.cpp, ClientAgent.cpp, ClientAgentInputFilter.cpp, ClientWindow.cpp, MessageAgent.cpp, NamesView.cpp, NetworkPrefsView.cpp, ParseCmd.cpp, ParseENums.cpp, PrefAliases.cpp, PrefColor.cpp, PrefLog.cpp, RunView.cpp, ServerAgent.cpp, ServerEntryWindow.cpp, Vision.cpp, VisionBase.h, WindowList.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
