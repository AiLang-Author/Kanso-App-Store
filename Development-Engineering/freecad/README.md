# FreeCAD

A 3D CAD program: draw a sketch, turn it into a solid, make drawings of it, plan the milling, design a building.

- Upstream: https://www.freecad.org, version 1.1.4, commit 4fd3bf3
- Licence: LGPL-2.1-or-later. The libraries in the package have their own, all in `licenses/`.
- Store category: Development-Engineering
- Status: works with gaps

## Build

Everything is built with the Kanso GCC 13, for any 64-bit PC (SSE2 only). `SOURCES` lists every source with its checksum. The scripts expect them unpacked in `$KANSO_PORT_WORK/freecad/src`.

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder    # needs qt6/ in it, from System-Libraries/qt/qt6
export KANSO_GCC=/path/to/kanso-gcc-13
export LIBCLANG=/path/to/libclang
./build.sh
KPAC=/path/to/kpac FREECAD_WORK=$KANSO_PORT_WORK/freecad FREECAD_INSTALL=... PIVY_TREE=... QT_TREE=... ./pack-kpac.sh
```

`FREECAD_INSTALL` is the folder that FreeCAD was installed to. `PIVY_TREE` is the folder `pivy` from a build of pivy 0.6.11; it needs swig. `QT_TREE` is `usr/lib/kanso/lib` of the unpacked packages `qt6-base` and `qt6-svg`.

The build takes hours. `scripts/resume-freecad-gcc13.sh` goes on after a stop.

## Dependencies

`kanso_base >= 2026.4`, `qt6-base >= 6.10.3.4` (the first one with OpenGL), `qt6-svg >= 6.10.3`. The package brings the rest: OCCT 7.8.1, Coin 4.0.10, pivy, PySide6 6.10.3, VTK 9.2.6, HDF5, MED, Boost, Xerces, fmt, yaml-cpp, numpy, and the Python modules yaml, packaging, ply and defusedxml.

## Test

1. Open FreeCAD, choose File > New Document, then New Sketch, a plane and OK.
2. Draw a rectangle, close the sketch, and use Pad. The solid shows while you change its length.
3. Save it, close it, and open it again.

`FreeCADCmd` runs Python scripts without a window.

## What does not work

- FEM can set up an analysis but not solve it: the mesh maker (Gmsh or Netgen) and the solver (CalculiX) are not in the store yet.
- BIM cannot open or save IFC files. That needs IfcOpenShell.
- The Plot module and the graphs of FEM need matplotlib, which is not in the package.
- Printing waits for the printing part of Kanso OS. Export PDF works.
- Without a graphics card the 3D view is drawn by the processor. It is usable, but large models are slow.
- Once, an early test build stopped for a while after OK in the attachment panel, and went on by itself. The same clicks 31 times on a newer build did not bring it back.
- Once, the welcome window of BIM stayed on the screen for about half a minute after Cancel. Five more tries closed it at once.

## Notes

`kanso/launcher.c` is `/usr/bin/FreeCAD` and `/usr/bin/FreeCADCmd`. It finds the Qt plug-ins and sets `KANSO_QT_OPENGL=1`, which turns on OpenGL in Kanso's Qt plug-in. FreeCAD itself is not changed.

FreeCAD looks for Python modules in its folder `Ext`. Python in Kanso OS has no zlib, expat or xml module, so they are there too.

PySide6 has the parts FreeCAD uses: Core, Gui, Widgets, Network, Svg, SvgWidgets and UiTools. `scripts/notmpfile.c` is only for building it in a sandbox where unnamed temporary files do not work.

These options are off. Parts of FreeCAD:

- `BUILD_FEM_NETGEN`, `BUILD_FLAT_MESH`, `BUILD_OPENSCAD`: they need Netgen, a library for unrolling surfaces, and OpenSCAD.
- `BUILD_WEB`, `BUILD_CLOUD`, `BUILD_VR`, `FREECAD_USE_3DCONNEXION_LEGACY`, `FREECAD_USE_PCL`: a remote control over the network, storage at a cloud service, VR glasses, old drivers for 3D mice, point cloud functions.
- `BUILD_SANDBOX`, `BUILD_TEMPLATE`, `BUILD_TEST`, `ENABLE_DEVELOPER_TESTS`: examples and tests for developers.
- `FREECAD_USE_PYSIDE`, `FREECAD_USE_SHIBOKEN`, `FREECAD_CHECK_PIVY`: FreeCAD finds these three when it runs, not when it is built.
- `FREECAD_USE_EXTERNAL_ZIPIOS`, `FREECAD_USE_EXTERNAL_SMESH`: its own copies are used.
- `FREECAD_USE_CCACHE`, `INSTALL_TO_SITEPACKAGES`: about the build and the folders.

The first configuration has `BUILD_FEM`, `BUILD_CAM`, `BUILD_BIM` and `BUILD_MESH_PART` off, and `scripts/enable-modules.sh` turns them on.

In the libraries, FreeCAD uses none of these:

- OCCT: `BUILD_MODULE_Draw` and `USE_TK` (its test program), `USE_XLIB`, `USE_OPENGL` and `USE_GLES2` (its own 3D view), `USE_FREETYPE`, `USE_FREEIMAGE`, `USE_FFMPEG`, `USE_RAPIDJSON`, `USE_DRACO`, `USE_EIGEN`, `USE_TBB`, `BUILD_DOC_Overview`, `BUILD_SAMPLES_QT`, `BUILD_Inspector`, `BUILD_USE_PCH`. `BUILD_RELEASE_DISABLE_EXCEPTIONS` is off so that OCCT reports errors.
- Coin: `COIN_BUILD_TESTS`, `COIN_BUILD_DOCUMENTATION`, `COIN_BUILD_GLX` (EGL is used), `HAVE_SOUND`, `COIN_HAVE_JAVASCRIPT`. `FONTCONFIG_RUNTIME_LINKING`, `OPENAL_RUNTIME_LINKING`, `SIMAGE_RUNTIME_LINKING` and `SPIDERMONKEY_RUNTIME_LINKING` would load libraries that are not in the package.
- VTK: `VTK_BUILD_TESTING`, `VTK_BUILD_EXAMPLES`, `VTK_BUILD_ALL_MODULES`, `VTK_ENABLE_WRAPPING` and `VTK_WRAP_PYTHON`, `VTK_ENABLE_KITS`, `VTK_USE_MPI`.
- HDF5: `BUILD_STATIC_LIBS`, `HDF5_BUILD_STATIC_LIBS`, `HDF5_BUILD_FORTRAN`, `HDF5_BUILD_CPP_LIB`, `HDF5_BUILD_JAVA`, `HDF5_BUILD_EXAMPLES`, `HDF5_ENABLE_PARALLEL`, `HDF5_ENABLE_SZIP_SUPPORT`, `HDF5_ENABLE_THREADSAFE`. MED: static, python, fortran and mesgerr.
- Tests, examples and documentation: `BUILD_TESTING`, `BUILD_TESTS`, `PYBIND11_TEST`, `FMT_DOC`, `FMT_TEST`, `YAML_CPP_BUILD_TESTS`, `YAML_CPP_BUILD_TOOLS`, `QT_BUILD_EXAMPLES`, `QT_BUILD_TESTS`.
- PySide6: `CMAKE_INSTALL_RPATH_USE_LINK_PATH`, so that no folder of the build machine gets into the files.
