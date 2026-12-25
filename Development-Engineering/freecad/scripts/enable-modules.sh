#!/bin/bash
# Enable FreeCAD FEM, BIM, CAM, and MeshPart (BIM requires MeshPart).
# Builds pybind11, serial HDF5, med (libmedC), and a minimal shared VTK 9.2
# with the Phenom SSE2 flag set, then reconfigures the existing FreeCAD tree.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
set -o pipefail

ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
SRC=$ROOT/src/FreeCAD
BUILD=$ROOT/build/freecad
QT=$KANSO_PORT_WORK/qt6
LOG=$ROOT/logs/enable-modules.log
STAMP=$ROOT/stamps
TB=$ROOT/src/tarballs
NINJA=/usr/bin/ninja.kanso

mkdir -p "$ROOT/logs" "$STAMP" "$TB" "$PREFIX/include/GL"
exec >>"$LOG" 2>&1
echo "===== enable modules $(date -Is) pid $$ ====="
echo $$ > "$STAMP/enable.pid"
rm -f "$STAMP/FAIL"

( while true; do date -Is > "$STAMP/heartbeat"; sleep 30; done ) &
HPID=$!
trap 'kill $HPID 2>/dev/null || true' EXIT

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"
export CFLAGS="$FLAGS"
export CXXFLAGS="$FLAGS"
export LDFLAGS="-L$PREFIX/lib -L$PREFIX/lib64 -Wl,-rpath,$PREFIX/lib"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig:$PREFIX/lib64/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$QT/install/lib:$QT/svg/lib:$QT/linguist/lib:$QT/uitools/lib:$KANSO_PORT_WORK/telegram/host-libs:$PREFIX/lib:$PREFIX/lib64${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$PREFIX/bin:$QT/install/bin:$QT/linguist/bin:$PATH"
export MEDFILE_ROOT_DIR="$PREFIX"

die() {
    echo "FAIL: $* $(date -Is)"
    echo "FAIL: $*" > "$STAMP/FAIL"
    exit 1
}

audit_tree() {
    local dir="$1"
    local bad
    bad=$(grep -R -E -n -- "(^|[^n-])-m(sse3|ssse3|sse4|avx)|-march=native|-m3dnow" \
        "$dir" --include=flags.make --include=link.txt --include=build.ninja --include=CMakeCache.txt \
        2>/dev/null | head -20 || true)
    if [ -n "$bad" ]; then
        echo "$bad"
        die "simd flags in $dir"
    fi
}

audit_elf() {
    local f hit
    for f in "$@"; do
        [ -e "$f" ] || continue
        hit=$(objdump -d "$f" 2>/dev/null | grep -E -m1 '%ymm|%zmm' || true)
        if [ -n "$hit" ]; then
            echo "$f: $hit"
            die "avx opcodes in $f"
        fi
    done
}

fetch() {
    local dest="$1"
    shift
    if [ -s "$dest" ]; then
        echo "have $dest"
        return 0
    fi
    local url
    for url in "$@"; do
        echo "fetch $url"
        if curl -fL --retry 3 --retry-delay 2 -o "$dest.partial" "$url"; then
            mv "$dest.partial" "$dest"
            return 0
        fi
        rm -f "$dest.partial"
    done
    return 1
}

extract_top() {
    local ball="$1"
    gzip -dc "$ball" | tar -t | awk -F/ '{
        for (i = 1; i <= NF; i++) {
            if ($i != "" && $i != ".") { print $i; exit }
        }
    }'
}

echo "----- pybind11 -----"
if [ ! -f "$STAMP/pybind11.done" ]; then
    fetch "$TB/pybind11-2.11.1.tar.gz" \
        "https://github.com/pybind/pybind11/archive/refs/tags/v2.11.1.tar.gz" \
        || die "download pybind11"
    PYSRC="$ROOT/src/$(extract_top "$TB/pybind11-2.11.1.tar.gz")"
    if [ ! -d "$PYSRC" ]; then
        mkdir -p "$ROOT/src"
        gzip -dc "$TB/pybind11-2.11.1.tar.gz" | tar -x -C "$ROOT/src" || die "extract pybind11"
    fi
    echo "pybind11 source $PYSRC"
    cmake -G Ninja -S "$PYSRC" -B "$ROOT/build/pybind11" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" \
        -DCMAKE_C_FLAGS="$FLAGS" \
        -DCMAKE_CXX_FLAGS="$FLAGS" \
        -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DPYBIND11_TEST=OFF \
        -DPYBIND11_INSTALL=ON || die "configure pybind11"
    audit_tree "$ROOT/build/pybind11"
    "$NINJA" -C "$ROOT/build/pybind11" install || die "install pybind11"
    find "$PREFIX" -name pybind11Config.cmake | head -5
    touch "$STAMP/pybind11.done"
fi
echo "pybind11 done $(date -Is)"

echo "----- hdf5 -----"
if [ ! -f "$STAMP/hdf5.done" ]; then
    fetch "$TB/hdf5-1.10.11.tar.gz" \
        "https://github.com/HDFGroup/hdf5/releases/download/hdf5-1_10_11/hdf5-1.10.11.tar.gz" \
        "https://support.hdfgroup.org/ftp/HDF5/releases/hdf5-1.10/hdf5-1.10.11/src/hdf5-1.10.11.tar.gz" \
        "https://github.com/HDFGroup/hdf5/archive/refs/tags/hdf5-1_10_11.tar.gz" \
        || die "download hdf5"
    HDFSRC="$ROOT/src/$(extract_top "$TB/hdf5-1.10.11.tar.gz")"
    if [ ! -d "$HDFSRC" ]; then
        mkdir -p "$ROOT/src"
        gzip -dc "$TB/hdf5-1.10.11.tar.gz" | tar -x -C "$ROOT/src" || die "extract hdf5"
    fi
    echo "hdf5 source $HDFSRC"
    cmake -G Ninja -S "$HDFSRC" -B "$ROOT/build/hdf5" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" \
        -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_C_FLAGS="$FLAGS" \
        -DCMAKE_CXX_FLAGS="$FLAGS" \
        -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DBUILD_SHARED_LIBS=ON \
        -DBUILD_STATIC_LIBS=OFF \
        -DHDF5_BUILD_STATIC_LIBS=OFF \
        -DHDF5_BUILD_FORTRAN=OFF \
        -DHDF5_BUILD_CPP_LIB=OFF \
        -DHDF5_BUILD_JAVA=OFF \
        -DHDF5_ENABLE_PARALLEL=OFF \
        -DHDF5_BUILD_TOOLS=ON \
        -DHDF5_BUILD_EXAMPLES=OFF \
        -DBUILD_TESTING=OFF \
        -DHDF5_BUILD_HL_LIB=ON \
        -DHDF5_ENABLE_Z_LIB_SUPPORT=ON \
        -DHDF5_ENABLE_SZIP_SUPPORT=OFF \
        -DHDF5_ENABLE_THREADSAFE=OFF || die "configure hdf5"
    audit_tree "$ROOT/build/hdf5"
    "$NINJA" -C "$ROOT/build/hdf5" -j4 || die "build hdf5"
    "$NINJA" -C "$ROOT/build/hdf5" install || die "install hdf5"
    if [ ! -e "$PREFIX/lib/libhdf5.so" ] && [ ! -e "$PREFIX/lib64/libhdf5.so" ]; then
        find "$PREFIX" -name 'libhdf5.so*' | head
        die "libhdf5.so missing"
    fi
    pcdir="$PREFIX/lib/pkgconfig"
    mkdir -p "$pcdir"
    if [ ! -f "$pcdir/hdf5-serial.pc" ]; then
        srcpc=$(find "$PREFIX" -name 'hdf5.pc' -o -name 'hdf5-shared.pc' | head -1)
        [ -n "$srcpc" ] || die "hdf5 pkg-config file missing"
        cp "$srcpc" "$pcdir/hdf5-serial.pc"
    fi
    audit_elf "$PREFIX"/lib/libhdf5.so* "$PREFIX"/lib64/libhdf5.so*
    # HDF5's shared build installs h5dump-shared. med's configure looks up h5dump.
    for tool in "$PREFIX"/bin/*-shared; do
        [ -e "$tool" ] || continue
        base=$(basename "$tool" -shared)
        if [ ! -e "$PREFIX/bin/$base" ]; then
            ln -sfn "$(basename "$tool")" "$PREFIX/bin/$base"
            echo "linked $base -> $(basename "$tool")"
        fi
    done
    touch "$STAMP/hdf5.done"
fi
echo "hdf5 done $(date -Is)"

echo "----- med -----"
if [ ! -f "$STAMP/med.done" ]; then
    fetch "$TB/med-4.1.1.tar.gz" \
        "http://ftp.mirrorservice.org/sites/distfiles.macports.org/libmed/med-4.1.1.tar.gz" \
        "ftp://ftp.cea.fr/pub/salome/prerequisites/med-4.1.1.tar.gz" \
        "https://files.salome-platform.org/Salome/medfile/med-4.1.1.tar.gz" \
        || die "download med"
    # MacPorts mirror of med 4.1.1 (top dir med-4.1.1_SRC, MED_NUM 4.1.1).
    # The Salome medfile hash is a different gzip of the same release and 403s here.
    sum=$(sha256sum "$TB/med-4.1.1.tar.gz" | awk '{print $1}')
    echo "med sha256 $sum"
    [ "$sum" = "dc2b5d54ebf0666e3ff2e974041d2ab0da906061323537023ab165d573389dd0" ] \
        || die "med tarball checksum $sum"
    MEDTOP=$(extract_top "$TB/med-4.1.1.tar.gz")
    MEDSRC="$ROOT/src/$MEDTOP"
    if [ ! -d "$MEDSRC" ]; then
        mkdir -p "$ROOT/src"
        gzip -dc "$TB/med-4.1.1.tar.gz" | tar -x -C "$ROOT/src" || die "extract med"
    fi
    [ -d "$MEDSRC" ] || die "med source dir missing ($MEDSRC)"
    echo "med source $MEDSRC"
    # This tarball's configure left m4 quotes in the HDF5 version sed, so
    # 1.10.11 looks non-numeric. 11011 is inside the allowed 1.10.2..1.11 window.
    python3 - "$MEDSRC/configure" << 'PY'
import sys
from pathlib import Path
p = Path(sys.argv[1])
t = p.read_text(errors="replace")
old = "[[ \\t]]"
n = t.count(old)
if n not in (0, 6):
    raise SystemExit("unexpected med configure quote count %s" % n)
if n:
    p.write_text(t.replace(old, "[ \\t]"))
    print("patched med configure hdf5 sed")
else:
    print("med configure hdf5 sed already patched")
PY
    rm -rf "$ROOT/build/med"
    if [ ! -x "$MEDSRC/configure" ]; then
        ( cd "$MEDSRC" && autoreconf -fi ) || die "med autoreconf"
    fi
    mkdir -p "$ROOT/build/med"
    help=$(cd "$ROOT/build/med" && "$MEDSRC/configure" --help) || die "med configure --help"
    echo "$help" | head -100
    opts="--prefix=$PREFIX"
    echo "$help" | grep -q -- '--enable-shared' && opts="$opts --enable-shared"
    if echo "$help" | grep -q -- '--enable-static'; then
        opts="$opts --disable-static"
    fi
    if echo "$help" | grep -q -- '--enable-python'; then
        opts="$opts --disable-python"
    fi
    if echo "$help" | grep -q -- '--disable-fortran'; then
        opts="$opts --disable-fortran"
    elif echo "$help" | grep -q -- '--enable-fortran'; then
        opts="$opts --enable-fortran=no"
    fi
    if echo "$help" | grep -q -- '--with-hdf5='; then
        opts="$opts --with-hdf5=$PREFIX"
    fi
    if echo "$help" | grep -q -- '--with-hdf5-include'; then
        opts="$opts --with-hdf5-include=$PREFIX/include --with-hdf5-lib=$PREFIX/lib"
    fi
    echo "$help" | grep -q -- '--disable-mesgerr' && opts="$opts --disable-mesgerr"
    echo "med opts: $opts"
    ( cd "$ROOT/build/med" && "$MEDSRC/configure" $opts ) || die "configure med"
    bad=$(grep -R -E -n -- "(^|[^n-])-m(sse3|ssse3|sse4|avx)|-march=native" \
        "$ROOT/build/med" --include=Makefile --include=config.log 2>/dev/null | head -20 || true)
    if [ -n "$bad" ]; then
        echo "$bad"
        die "simd flags in med"
    fi
    make -C "$ROOT/build/med" -j4 || die "build med"
    make -C "$ROOT/build/med" install || die "install med"
    if [ ! -e "$PREFIX/lib/libmedC.so" ] && [ ! -e "$PREFIX/lib64/libmedC.so" ]; then
        medlib=$(find "$PREFIX/lib" "$PREFIX/lib64" -name 'libmed.so*' 2>/dev/null | head -1)
        [ -n "$medlib" ] || die "libmedC.so missing and no libmed.so"
        ln -sfn "$(basename "$medlib")" "$(dirname "$medlib")/libmedC.so"
        echo "symlinked libmedC.so -> $(basename "$medlib")"
    fi
    find "$PREFIX" -name 'med.h' | head
    audit_elf "$PREFIX"/lib/libmedC.so* "$PREFIX"/lib/libmed.so*
    touch "$STAMP/med.done"
fi
echo "med done $(date -Is)"

echo "----- vtk -----"
if [ ! -f "$STAMP/vtk.done" ]; then
    fetch "$TB/VTK-9.2.6.tar.gz" \
        "https://github.com/Kitware/VTK/archive/refs/tags/v9.2.6.tar.gz" \
        "https://www.vtk.org/files/release/9.2/VTK-9.2.6.tar.gz" \
        || die "download vtk"
    VTKSRC="$ROOT/src/$(extract_top "$TB/VTK-9.2.6.tar.gz")"
    if [ ! -d "$VTKSRC" ]; then
        mkdir -p "$ROOT/src"
        gzip -dc "$TB/VTK-9.2.6.tar.gz" | tar -x -C "$ROOT/src" || die "extract vtk"
    fi
    echo "vtk source $VTKSRC"
    cmake -G Ninja -S "$VTKSRC" -B "$ROOT/build/vtk" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" \
        -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_C_FLAGS="$FLAGS" \
        -DCMAKE_CXX_FLAGS="$FLAGS" \
        -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
        -DBUILD_SHARED_LIBS=ON \
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DVTK_BUILD_TESTING=OFF \
        -DVTK_BUILD_EXAMPLES=OFF \
        -DVTK_BUILD_ALL_MODULES=OFF \
        -DVTK_ENABLE_WRAPPING=OFF \
        -DVTK_WRAP_PYTHON=OFF \
        -DVTK_ENABLE_KITS=OFF \
        -DVTK_USE_MPI=OFF \
        -DVTK_SMP_IMPLEMENTATION_TYPE=Sequential \
        -DVTK_GROUP_ENABLE_Rendering=NO \
        -DVTK_GROUP_ENABLE_Qt=NO \
        -DVTK_GROUP_ENABLE_Views=NO \
        -DVTK_GROUP_ENABLE_Web=NO \
        -DVTK_GROUP_ENABLE_MPI=NO \
        -DVTK_GROUP_ENABLE_StandAlone=DONT_WANT \
        -DVTK_MODULE_ENABLE_VTK_CommonCore=YES \
        -DVTK_MODULE_ENABLE_VTK_CommonDataModel=YES \
        -DVTK_MODULE_ENABLE_VTK_CommonExecutionModel=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersCore=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersGeneral=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersGeometry=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersExtraction=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersSources=YES \
        -DVTK_MODULE_ENABLE_VTK_FiltersVerdict=YES \
        -DVTK_MODULE_ENABLE_VTK_IOXML=YES \
        -DVTK_MODULE_ENABLE_VTK_IOLegacy=YES \
        -DVTK_MODULE_ENABLE_VTK_RenderingCore=DONT_WANT \
        -DVTK_MODULE_ENABLE_VTK_RenderingOpenGL2=NO \
        -DVTK_MODULE_ENABLE_VTK_GUISupportQt=NO \
        -DVTK_MODULE_ENABLE_VTK_hdf5=DONT_WANT \
        -DVTK_MODULE_ENABLE_VTK_IOHDF=DONT_WANT \
        -DVTK_MODULE_ENABLE_VTK_ParallelMPI=NO \
        -DVTK_MODULE_ENABLE_VTK_IOMPIParallel=NO \
        -DVTK_MODULE_ENABLE_VTK_AcceleratorsVTKmCore=NO \
        -DVTK_MODULE_ENABLE_VTK_AcceleratorsVTKmDataModel=NO \
        -DVTK_MODULE_ENABLE_VTK_AcceleratorsVTKmFilters=NO \
        || die "configure vtk"
    audit_tree "$ROOT/build/vtk"
    targets=$("$NINJA" -C "$ROOT/build/vtk" -t targets all | wc -l) || die "list vtk targets"
    echo "vtk targets $targets"
    # A rendering-off VTK 9.2 still has a few thousand object targets.
    if [ "$targets" -gt 4000 ]; then
        die "vtk target count $targets is too large"
    fi
    if "$NINJA" -C "$ROOT/build/vtk" -t targets all | grep -E -q 'RenderingOpenGL|AcceleratorsVTKm'; then
        die "vtk pulled rendering or vtk-m"
    fi
    "$NINJA" -C "$ROOT/build/vtk" -j4 || die "build vtk"
    "$NINJA" -C "$ROOT/build/vtk" install || die "install vtk"
    audit_elf "$PREFIX"/lib/libvtk*.so*
    touch "$STAMP/vtk.done"
fi
echo "vtk done $(date -Is)"

echo "----- freecad -----"
pybind_cmake=$(find "$PREFIX" -name pybind11Config.cmake | head -1)
vtk_cmake=$(find "$PREFIX" \( -name VTKConfig.cmake -o -name vtk-config.cmake \) | head -1)
[ -n "$pybind_cmake" ] || die "pybind11Config.cmake missing"
[ -n "$vtk_cmake" ] || die "VTKConfig.cmake missing"
PYBIND_DIR=$(dirname "$pybind_cmake")
VTK_DIR=$(dirname "$vtk_cmake")
echo "pybind11_DIR=$PYBIND_DIR"
echo "VTK_DIR=$VTK_DIR"
[ -f "$PREFIX/include/med/med.h" ] || [ -f "$PREFIX/include/med.h" ] || die "med.h missing"

GL=$KANSO_PORT_WORK/telegram/prefix/include/GL
for h in gl.h glext.h glcorearb.h; do
    ln -sfn "$GL/$h" "$PREFIX/include/GL/$h"
done

FCFLAGS="$FLAGS -I$PREFIX/include"
cmake -G Ninja -S "$SRC" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$ROOT/install" \
    -DCMAKE_C_FLAGS="$FCFLAGS" \
    -DCMAKE_CXX_FLAGS="$FCFLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_PREFIX_PATH="$PREFIX;$QT/install;$QT/svg;$QT/linguist;$QT/uitools" \
    -DQt6_DIR="$QT/install/lib/cmake/Qt6" \
    -DQt6Svg_DIR="$QT/svg/lib/cmake/Qt6Svg" \
    -DQt6SvgWidgets_DIR="$QT/svg/lib/cmake/Qt6SvgWidgets" \
    -DQt6UiTools_DIR="$QT/uitools/lib/cmake/Qt6UiTools" \
    -DQt6LinguistTools_DIR="$QT/linguist/lib/cmake/Qt6LinguistTools" \
    -DOpenGL_GL_PREFERENCE=LEGACY \
    -DOPENGL_INCLUDE_DIR="$PREFIX/include" \
    -DOPENGL_gl_LIBRARY=/usr/lib/libGL.so \
    -DOPENGL_glu_LIBRARY=/usr/lib/libGLU.so \
    -DOPENGL_egl_LIBRARY=/usr/lib/libEGL.so \
    -DOPENGL_EGL_INCLUDE_DIR=/usr/include \
    -DBoost_ROOT="$PREFIX" \
    -DBoost_NO_SYSTEM_PATHS=ON \
    -DCoin_DIR="$PREFIX/lib64/cmake/Coin-4.0.10" \
    -DOpenCASCADE_DIR="$PREFIX/lib/cmake/opencascade" \
    -DEigen3_DIR="$PREFIX/share/eigen3/cmake" \
    -Dfmt_DIR="$PREFIX/lib64/cmake/fmt" \
    -DPython3_EXECUTABLE=/usr/bin/python3 \
    -Dpybind11_DIR="$PYBIND_DIR" \
    -DVTK_DIR="$VTK_DIR" \
    -DMEDFILE_ROOT_DIR="$PREFIX" \
    -DFREECAD_QT_VERSION=6 \
    -DBUILD_GUI=ON \
    -DBUILD_FEM=ON \
    -DBUILD_FEM_NETGEN=OFF \
    -DBUILD_MESH_PART=ON \
    -DBUILD_FLAT_MESH=OFF \
    -DBUILD_CAM=ON \
    -DBUILD_SANDBOX=OFF \
    -DBUILD_TEMPLATE=OFF \
    -DBUILD_TEST=OFF \
    -DENABLE_DEVELOPER_TESTS=OFF \
    -DBUILD_VR=OFF \
    -DBUILD_CLOUD=OFF \
    -DBUILD_WEB=OFF \
    -DBUILD_BIM=ON \
    -DBUILD_OPENSCAD=OFF \
    -DFREECAD_USE_PCL=OFF \
    -DFREECAD_USE_PYSIDE=OFF \
    -DFREECAD_USE_SHIBOKEN=OFF \
    -DFREECAD_CHECK_PIVY=OFF \
    -DFREECAD_USE_3DCONNEXION_LEGACY=OFF \
    -DFREECAD_USE_EXTERNAL_FMT=ON \
    -DFREECAD_USE_EXTERNAL_ZIPIOS=OFF \
    -DFREECAD_USE_EXTERNAL_SMESH=OFF \
    -DFREECAD_USE_CCACHE=OFF \
    -DINSTALL_TO_SITEPACKAGES=OFF \
    -DFREECAD_PARALLEL_COMPILE_JOBS=4 \
    -DFREECAD_PARALLEL_LINK_JOBS=1 \
    || die "configure freecad"
audit_tree "$BUILD"
echo "cmake modules:"
grep -E '^(BUILD_FEM|BUILD_BIM|BUILD_CAM|BUILD_MESH_PART|BUILD_FEM_NETGEN|BUILD_OPENSCAD|BUILD_WEB|BUILD_SMESH|FREECAD_USE_SMESH):' \
    "$BUILD/CMakeCache.txt" || true
"$NINJA" -C "$BUILD" -j4 || die "build freecad"
audit_elf "$BUILD"/lib/libSMESH.so "$BUILD"/lib/libSMDS.so "$BUILD"/lib/libStdMeshers.so \
    "$BUILD"/Mod/Fem/Fem.so "$BUILD"/Mod/CAM/Path.so "$BUILD"/Mod/MeshPart/MeshPart.so
touch "$STAMP/freecad.done"
echo "DONE enable modules $(date -Is)"
