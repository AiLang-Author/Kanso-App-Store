# JamMin

The Jamfile Administrator.

- Upstream: https://github.com/HaikuArchives/JamMin, version 0.1.0. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Development-Engineering; Deskbar section: Graphics & Media
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_JamMin
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start JamMin. Its window should open and stay open.

## What does not work

Not checked yet: nobody has recorded a test run. It compiled and linked with the Kanso kits on 2026-12-24. Version 1.0.0 is in the store.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: CompilerSettingsView.cpp, GeneralSettingsView.cpp, IncludeSettingsView.cpp, JMOpenFilePanel.cpp, JamFile.cpp, JamMinApp.cpp, JamMinWindow.cpp, LinkerSettingsView.cpp, ProjFileItem.h, TargetConfig.cpp, TargetSettingsWin.cpp, TargetSettingsWin.h.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
