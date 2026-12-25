#!/bin/bash
# Rebuild the FreeCAD runtime with Kanso GCC 13.2.0. SSE2 only.
# The GCC 12 prefix, build, and stamps are renamed, not deleted.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
: "${KANSO_GCC:?the folder of the Kanso GCC 13}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
GCC=$KANSO_GCC
QT=$KANSO_PORT_WORK/qt6
GLINC=$KANSO_PORT_WORK/telegram/prefix/include
NINJA=/usr/bin/ninja.kanso
LOG=$ROOT/logs/gcc13-rebuild.log
JOBS=2

export PATH="$GCC/bin:$PATH"
export CC="$GCC/bin/gcc"
export CXX="$GCC/bin/g++"
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH || true

mkdir -p "$ROOT/logs"
exec >>"$LOG" 2>&1
echo "===== freecad gcc13 $(date -Is) ====="
"$CXX" --version | head -1

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"

die() { echo "FAIL: $*" >&2; exit 1; }

assert_gcc13() {
  readelf -p .comment "$1" | grep -q '13.2.0' || die "$1 was not built by GCC 13.2.0"
}

check_flags() {
  local dir="$1"
  local bad
  bad=$(grep -R -E -n -- '(^|[^n-])-m(sse3|ssse3|sse4|avx)|-march=native|-m3dnow' "$dir" --include=flags.make --include=link.txt --include=build.ninja 2>/dev/null | head -20 || true)
  if [ -n "$bad" ]; then
    echo "BAD SIMD FLAGS in $dir"
    echo "$bad"
    die "refusing to compile $dir"
  fi
}

if [ ! -x "$CXX" ]; then
  die "missing $CXX"
fi
if [ -d "$ROOT/prefix-gcc12" ]; then
  die "prefix-gcc12 already exists; not moving the tree again"
fi

echo "archive gcc12 tree $(date -Is)"
mv "$ROOT/prefix" "$ROOT/prefix-gcc12"
mv "$ROOT/build" "$ROOT/build-gcc12"
mv "$ROOT/stamps" "$ROOT/stamps-gcc12"
mkdir -p "$PREFIX/bin" "$PREFIX/include/GL" "$PREFIX/share" "$ROOT/build" "$ROOT/stamps"
cp -a "$ROOT/prefix-gcc12/bin/swig" "$PREFIX/bin/swig"
if [ -d "$ROOT/prefix-gcc12/share/swig" ]; then
  cp -a "$ROOT/prefix-gcc12/share/swig" "$PREFIX/share/swig"
fi
for h in gl.h glext.h glcorearb.h; do
  ln -sfn "$GLINC/$h" "$PREFIX/include/GL/$h"
done

cmake_cfg() {
  local name="$1" src="$2"
  shift 2
  echo "CONFIGURE $name $(date -Is)"
  cmake -G Ninja -S "$src" -B "$ROOT/build/$name" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_C_COMPILER="$CC" \
    -DCMAKE_CXX_COMPILER="$CXX" \
    -DCMAKE_C_FLAGS="$FLAGS" \
    -DCMAKE_CXX_FLAGS="$FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_PREFIX_PATH="$PREFIX" \
    "$@" || die "$name configure"
  check_flags "$ROOT/build/$name"
}

build_one() {
  local name="$1"
  echo "BUILD $name $(date -Is)"
  "$NINJA" -C "$ROOT/build/$name" -j"$JOBS" || die "$name build"
  "$NINJA" -C "$ROOT/build/$name" install || die "$name install"
  echo "DONE $name $(date -Is)"
}

cmake_cfg fmt "$ROOT/src/fmt-10.2.1" -DFMT_DOC=OFF -DFMT_TEST=OFF -DBUILD_SHARED_LIBS=ON
build_one fmt
fmtso=$(find "$PREFIX" -name 'libfmt.so.*' -type f | head -1)
[ -n "$fmtso" ] || die "fmt library missing"
assert_gcc13 "$fmtso"

cmake_cfg yaml "$ROOT/src/yaml-cpp-0.8.0" \
  -DYAML_CPP_BUILD_TESTS=OFF -DYAML_CPP_BUILD_TOOLS=OFF -DYAML_BUILD_SHARED_LIBS=ON -DBUILD_SHARED_LIBS=ON
build_one yaml

cmake_cfg xerces "$ROOT/src/xerces-c-3.2.5" -DBUILD_SHARED_LIBS=ON -Dnetwork=OFF
build_one xerces

cmake_cfg eigen "$ROOT/src/eigen-3.4.0" -DBUILD_TESTING=OFF
build_one eigen

echo "BUILD boost $(date -Is)"
rm -rf "$ROOT/src/boost_1_83_0/bin.v2"
(
  cd "$ROOT/src/boost_1_83_0"
  ./b2 -j"$JOBS" link=shared runtime-link=shared threading=multi variant=release cxxstd=20 \
    toolset=gcc \
    cxxflags="$FLAGS" cflags="$FLAGS" linkflags="-fPIC" \
    --with-filesystem --with-program_options --with-regex --with-system \
    --with-thread --with-date_time --with-iostreams --with-serialization --with-graph \
    install
) || die "boost"
assert_gcc13 "$PREFIX/lib/libboost_filesystem.so.1.83.0"
echo "DONE boost $(date -Is)"

echo "BUILD coin $(date -Is)"
cmake -G Ninja -S "$ROOT/src/coin-4.0.10" -B "$ROOT/build/coin" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PREFIX" \
  -DCMAKE_C_COMPILER="$CC" \
  -DCMAKE_CXX_COMPILER="$CXX" \
  -DCMAKE_C_FLAGS="$FLAGS -I$PREFIX/include -I$GLINC" \
  -DCMAKE_CXX_FLAGS="$FLAGS -I$PREFIX/include -I$GLINC" \
  -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCMAKE_PREFIX_PATH="$PREFIX" \
  -DCMAKE_INCLUDE_PATH="$GLINC" \
  -DOpenGL_GL_PREFERENCE=LEGACY \
  -DOPENGL_INCLUDE_DIR="$GLINC" \
  -DOPENGL_gl_LIBRARY=/usr/lib/libGL.so \
  -DOPENGL_egl_LIBRARY=/usr/lib/libEGL.so \
  -DOPENGL_EGL_INCLUDE_DIR=/usr/include \
  -DCOIN_BUILD_SHARED_LIBS=ON \
  -DCOIN_BUILD_TESTS=OFF \
  -DCOIN_BUILD_DOCUMENTATION=OFF \
  -DCOIN_BUILD_GLX=OFF \
  -DCOIN_BUILD_EGL=ON \
  -DHAVE_SOUND=OFF \
  -DCOIN_HAVE_JAVASCRIPT=OFF \
  -DUSE_EXTERNAL_EXPAT=ON \
  -DFONTCONFIG_RUNTIME_LINKING=OFF \
  -DOPENAL_RUNTIME_LINKING=OFF \
  -DSIMAGE_RUNTIME_LINKING=OFF \
  -DSPIDERMONKEY_RUNTIME_LINKING=OFF \
  -DGLU_RUNTIME_LINKING=ON \
  || die "coin configure"
check_flags "$ROOT/build/coin"
grep -q '^#define HAVE_EGL' "$ROOT/build/coin/src/config.h" || die "coin did not enable EGL"
if grep -q '^#define HAVE_GLX 1' "$ROOT/build/coin/src/config.h"; then
  die "coin enabled GLX"
fi
"$NINJA" -C "$ROOT/build/coin" -j1 || die "coin build"
"$NINJA" -C "$ROOT/build/coin" install || die "coin install"
assert_gcc13 "$PREFIX/lib64/libCoin.so.80.0.10"
readelf -d "$PREFIX/lib64/libCoin.so.80.0.10" | grep -q libEGL || die "libCoin does not need libEGL"
echo "DONE coin $(date -Is)"

echo "BUILD occt $(date -Is)"
src=$(echo "$ROOT/src"/OCCT-*)
cmake_cfg occt "$src" \
  -DINSTALL_DIR="$PREFIX" \
  -DBUILD_LIBRARY_TYPE=Shared \
  -DBUILD_CPP_STANDARD=C++17 \
  -DBUILD_OPT_PROFILE=Default \
  -DBUILD_RELEASE_DISABLE_EXCEPTIONS=OFF \
  -DBUILD_MODULE_Draw=OFF \
  -DUSE_TK=OFF \
  -DUSE_XLIB=OFF \
  -DUSE_FREETYPE=ON \
  -DUSE_OPENGL=ON \
  -DUSE_GLES2=OFF \
  -DUSE_TBB=OFF \
  -DUSE_FREEIMAGE=OFF \
  -DUSE_FFMPEG=OFF \
  -DUSE_RAPIDJSON=OFF \
  -DUSE_DRACO=OFF \
  -DUSE_EIGEN=OFF \
  -DBUILD_DOC_Overview=OFF \
  -DBUILD_SAMPLES_QT=OFF \
  -DBUILD_Inspector=OFF \
  -DBUILD_USE_PCH=OFF \
  -D3RDPARTY_FREETYPE_INCLUDE_DIR_freetype2=/usr/include/freetype2 \
  -D3RDPARTY_FREETYPE_INCLUDE_DIR_ft2build=/usr/include/freetype2 \
  -D3RDPARTY_FREETYPE_LIBRARY=/usr/lib/libfreetype.so \
  -D3RDPARTY_FREETYPE_LIBRARY_DIR=/usr/lib
"$NINJA" -C "$ROOT/build/occt" -j"$JOBS" || die "occt build"
"$NINJA" -C "$ROOT/build/occt" install || die "occt install"
occtso=$(echo "$PREFIX"/lib/libTKernel.so*)
assert_gcc13 $occtso
echo "DONE occt $(date -Is)"

echo "CONFIGURE freecad $(date -Is)"
export LD_LIBRARY_PATH="$QT/install/lib:$QT/svg/lib:$QT/linguist/lib:$QT/uitools/lib:$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$GCC/bin:$PREFIX/bin:$QT/install/bin:$QT/linguist/bin:$PATH"
cmake -G Ninja -S "$ROOT/src/FreeCAD" -B "$ROOT/build/freecad" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$ROOT/install" \
  -DCMAKE_C_COMPILER="$CC" \
  -DCMAKE_CXX_COMPILER="$CXX" \
  -DCMAKE_C_FLAGS="$FLAGS -I$PREFIX/include" \
  -DCMAKE_CXX_FLAGS="$FLAGS -I$PREFIX/include" \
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
  -DFREECAD_QT_VERSION=6 \
  -DBUILD_GUI=ON \
  -DBUILD_FEM=OFF \
  -DBUILD_FEM_NETGEN=OFF \
  -DBUILD_MESH_PART=OFF \
  -DBUILD_FLAT_MESH=OFF \
  -DBUILD_CAM=OFF \
  -DBUILD_SANDBOX=OFF \
  -DBUILD_TEMPLATE=OFF \
  -DBUILD_TEST=OFF \
  -DENABLE_DEVELOPER_TESTS=OFF \
  -DBUILD_VR=OFF \
  -DBUILD_CLOUD=OFF \
  -DBUILD_WEB=OFF \
  -DBUILD_BIM=OFF \
  -DBUILD_OPENSCAD=OFF \
  -DFREECAD_USE_PCL=OFF \
  -DFREECAD_USE_PYSIDE=OFF \
  -DFREECAD_USE_SHIBOKEN=OFF \
  -DFREECAD_CHECK_PIVY=OFF \
  -DFREECAD_USE_3DCONNEXION_LEGACY=OFF \
  -DFREECAD_USE_EXTERNAL_FMT=ON \
  -DFREECAD_USE_EXTERNAL_ZIPIOS=OFF \
  -DFREECAD_USE_CCACHE=OFF \
  -DINSTALL_TO_SITEPACKAGES=OFF \
  -DFREECAD_PARALLEL_COMPILE_JOBS="$JOBS" \
  -DFREECAD_PARALLEL_LINK_JOBS=1 \
  || die "freecad configure"
check_flags "$ROOT/build/freecad"
echo "BUILD freecad $(date -Is)"
"$NINJA" -C "$ROOT/build/freecad" -j"$JOBS" || die "freecad build"
assert_gcc13 "$ROOT/build/freecad/bin/FreeCAD"
echo "DONE freecad $(date -Is)"

echo "BUILD pivy $(date -Is)"
rm -rf "$ROOT/pivy-prefix"
cmake -G Ninja -S "$ROOT/src/pivy-0.6.11" -B "$ROOT/build/pivy" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$ROOT/pivy-prefix" \
  -DCMAKE_CXX_COMPILER="$CXX" \
  -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCoin_DIR="$PREFIX/lib64/cmake/Coin-4.0.10" \
  -DPython3_EXECUTABLE=/usr/bin/python3 \
  || die "pivy configure"
check_flags "$ROOT/build/pivy"
"$NINJA" -C "$ROOT/build/pivy" -j"$JOBS" || die "pivy build"
"$NINJA" -C "$ROOT/build/pivy" install || die "pivy install"
echo "DONE pivy $(date -Is)"

echo "DONE rebuild $(date -Is)"
