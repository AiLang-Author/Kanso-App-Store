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

See `kanso/HOLES.md`. There is no packing script yet.

The GCC 13 build finished on 2026-12-25, with FEM, BIM, CAM and MeshPart. Checked with `FreeCADCmd` on the build PC, not on Kanso:

- Part, Sketcher, PartDesign, Mesh, TechDraw, Fem, MeshPart, Arch, Draft and Path load. A cut solid has the right volume, before and after a STEP export and import.
- `Path.Main.Job` (CAM jobs) needs the Python module `yaml`, which is not built yet.
- FreeCAD ignores `PYTHONPATH`: add `pyside-prefix/lib/python3.11/site-packages` to `sys.path`.
- The program crashed at exit. The cause was in libkanso, and is fixed on the Kanso OS branch `fix-exit-image-list`.
- The window of this build has not been tested.

## Notes

The scripts are as they were run, with the PC's paths turned into settings. They expect the source folders to be unpacked in `$KANSO_PORT_WORK/freecad/src`.
