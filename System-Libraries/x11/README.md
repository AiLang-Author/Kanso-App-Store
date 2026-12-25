# X11

X11 for programs that need it: the client libraries, and `kanso_x11`, which opens X windows as native ones.

- Upstream: `kanso_x11` is native Kanso code; the client libraries are X.Org's (www.x.org)
- Licence: MIT and BSD; ISC for libmd and libbsd
- Store category: System-Libraries
- Status: works with gaps

## Build

```sh
KPAC=/path/to/kpac ./build.sh              # every package below
KPAC=/path/to/kpac ./build.sh libxau-6     # one of them
```

`packages.json` lists the packages, their versions and where each file comes from. The packages install under `/usr/lib/kanso/lib/<package>/`, and apps name them in `requires`.

| Package | Version | What it is |
|---|---|---|
| `libxau-6` | 1.0.9 | X11 authorisation library |
| `libxdmcp-6` | 1.1.3 | X11 Display Manager Control Protocol |
| `libxcb-1` | 1.15 | X protocol C binding |
| `libx11-6` | 1.8.7 | X11 client library |
| `libxext-6` | 1.3.4 | X11 miscellaneous extensions |
| `libxkbcommon` | 1.6.0 | XKB keymap library |
| `libglvnd` | 1.7.0 | OpenGL vendor neutral dispatch |
| `libbsd-0` | 0.12.1 | BSD utility functions |
| `libmd-0` | 1.1.0 | Message digest library |

## Dependencies

`kanso_base >= 2026.4`.

## Test

Open a plug-in window in MediaWerks (`kanso_x11`).

## What does not work

**Not built from source yet:** `libxau-6`, `libxdmcp-6`, `libxcb-1`, `libx11-6`, `libxext-6`, `libxkbcommon`, `libglvnd`, `libbsd-0`, `libmd-0`. The packer copies them from the machine it runs on (Ubuntu 24.04), so they were not built with the SDK compiler. Each needs a recipe here before it can be signed for R4.

## Notes

`kanso_x11/` is Kanso's own code: about 30 Xlib calls, enough for plug-in windows. The packages are the ordinary client libraries. A program uses one or the other.
