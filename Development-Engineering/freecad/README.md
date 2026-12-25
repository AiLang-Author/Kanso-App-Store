# FreeCAD

A 3D CAD program.

- Upstream: https://www.freecad.org, version 1.1.4, commit 4fd3bf3
- Licence: LGPL v2.1 or later, the text comes with the upstream source
- Store category: Development-Engineering
- Status: works with gaps. It is not in the store.

## Build

`scripts/` holds the scripts from the Kanso PC. The GCC 13 build is `scripts/rebuild-freecad-gcc13.sh`, continued by `scripts/resume-freecad-gcc13.sh`. The first build used `build-deps.sh`, `rest-deps.sh`, `build-pyside.sh`, `configure-freecad.sh`, `enable-modules.sh` and `build-freecad.sh`, in that order.

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder    # needs qt6/ in it, from System-Libraries/qt/qt6
export KANSO_GCC=/path/to/kanso-gcc-13
```

## Dependencies

Qt 6 from `System-Libraries/qt/qt6`; the scripts build OCCT, Coin and the rest.

## Test

Open FreeCAD, make a sketch, pad it. The sketch and the solid should both draw.

## What does not work

See `kanso/HOLES.md`. The GCC 13 rebuild was still running on the PC on 2026-12-25, and there is no packing script yet.

## Notes

The scripts are as they were run, with the PC's paths turned into settings. They expect the source folders to be unpacked in `$KANSO_PORT_WORK/freecad/src`.
