#!/bin/bash
# Build everything in the freecad package with the Kanso GCC 13. This takes
# hours. README.md says what has to be in KANSO_PORT_WORK first.
set -eu
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
: "${KANSO_GCC:?the folder of the Kanso GCC 13}"
: "${LIBCLANG:?the unpacked libclang of Qt}"
cd "$(dirname "$0")/scripts"
./rebuild-freecad-gcc13.sh     # the libraries and FreeCAD
./enable-modules.sh            # FEM, BIM, CAM and MeshPart
./build-extras.sh              # PySide6, numpy and the small parts
