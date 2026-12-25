#!/bin/bash
# Configure FreeCAD 1.1.4. Do not compile until the flag check passes.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
SRC=$ROOT/src/FreeCAD
BUILD=$ROOT/build/freecad
QT=$KANSO_PORT_WORK/qt6
LOG=$ROOT/logs/freecad-configure.log
mkdir -p "$ROOT/logs" "$PREFIX/include/GL" "$BUILD"
exec >"$LOG" 2>&1
echo "===== freecad configure $(date -Is) ====="

GL=$KANSO_PORT_WORK/telegram/prefix/include/GL
for h in gl.h glext.h glcorearb.h; do
  ln -sfn "$GL/$h" "$PREFIX/include/GL/$h"
done

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa -I$PREFIX/include"
export LD_LIBRARY_PATH="$QT/install/lib:$QT/svg/lib:$QT/linguist/lib:$QT/uitools/lib:$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$PREFIX/bin:$QT/install/bin:$QT/linguist/bin:$PATH"

cmake -G Ninja -S "$SRC" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$ROOT/install" \
  -DCMAKE_C_FLAGS="$FLAGS" \
  -DCMAKE_CXX_FLAGS="$FLAGS" \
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
  -DFREECAD_PARALLEL_COMPILE_JOBS=4 \
  -DFREECAD_PARALLEL_LINK_JOBS=1
status=$?
echo "cmake exit $status"
if [ "$status" -ne 0 ]; then
  echo "FAIL: configure"
  exit "$status"
fi

bad=$(grep -R -E -n -- "(^|[^n-])-m(sse3|ssse3|sse4|avx)|-march=native|-m3dnow" \
  "$BUILD" --include=flags.make --include=link.txt --include=build.ninja --include=CMakeCache.txt \
  2>/dev/null | head -20 || true)
if [ -n "$bad" ]; then
  echo "BAD SIMD FLAGS"
  echo "$bad"
  echo "FAIL: simd"
  exit 1
fi
echo "DONE configure $(date -Is)"
