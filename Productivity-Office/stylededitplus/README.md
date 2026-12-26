# StyledEditPlus

An improved version of StyledEdit.

- Upstream: https://github.com/Paradoxianer/StyledEditPlus, version 1.0. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_StyledEditPlus
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start StyledEditPlus. Its window should open and stay open.

## What does not work

The 2026-12-24 note said the build failed. A package was packed after that. Nobody has recorded a test run.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: FontPanel.cpp, FontWindow.cpp, ParagraphLayout.cpp, StyledEditView.cpp, StyledEditWindow.cpp, TextDocument.cpp, TextDocumentLayout.cpp, TextDocumentTest.cpp, TextDocumentView.cpp, TextEditor.cpp, UndoableEdit.cpp.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
