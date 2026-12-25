# ResourceEdit

Graphical RSRC resource editor.

- Upstream: https://github.com/HaikuArchives/ResourceEdit, version 1.0_git. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Development-Engineering; Deskbar section: System
- Status: does not build yet.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_ResourceEdit
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start ResourceEdit. Its window should open and stay open.

## What does not work

It does not build: `kanso_bin_ResourceEdit` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
