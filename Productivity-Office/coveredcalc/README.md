# CoveredCalc

A desktop calculator with a skinable interface.

- Upstream: https://code.google.com/p/coveredcalc, trunk after 1.10.0, with Kanso edits. `Keymaps` and `Languages` are from the same trunk; `Covers` is from the 1.10.0 release.
- Licence: MIT, file `license.txt`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_CoveredCalc
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start CoveredCalc. Its window should open and stay open.

## What does not work

It builds and starts. Nobody has recorded a test run.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: BeColumnListViewAdapter.cpp, BeCoveredCalcApp.cpp, BeSkinView.cpp, CalcCore.cpp, ColumnListView.cpp, CoveredCalcAppBase.h, KeymapSelectHelper.cpp, LangSelectHelper.cpp, MemoryException.cpp, NCDElementImpl.cpp, SettingValue.h, WinDialogControlCreator.h, expat.h.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
