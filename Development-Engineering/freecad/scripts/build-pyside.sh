#!/bin/sh
# PySide6 6.10.3 for FreeCAD workbenches. SSE2 only. Core, Gui, Widgets, UiTools.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -eu
ROOT=$KANSO_PORT_WORK/freecad
SRC=$ROOT/src/pyside-setup-6.10.3
BUILD=$ROOT/build/pyside
PREFIX=$ROOT/pyside-prefix
LOG=$ROOT/logs/pyside.log
mkdir -p "$ROOT/logs"
rm -rf "$BUILD"
mkdir -p "$BUILD"

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"

export LLVM_INSTALL_DIR=$ROOT/libclang
export PATH=/usr/bin:$PATH
# moc needs libpcre2-16. Build tool only; do not copy this into the guest.
export LD_LIBRARY_PATH=$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_MAKE_PROGRAM=/usr/bin/ninja.kanso \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc \
  -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_C_FLAGS="$FLAGS" \
  -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCMAKE_INSTALL_PREFIX="$PREFIX" \
  -DCMAKE_INSTALL_RPATH='$ORIGIN:$ORIGIN/../../../:/usr/local/qt6/lib:/usr/local/freecad/lib:/usr/lib' \
  -DCMAKE_INSTALL_RPATH_USE_LINK_PATH=OFF \
  -DCMAKE_PREFIX_PATH="$KANSO_PORT_WORK/qt6/install;$KANSO_PORT_WORK/qt6/uitools" \
  -DQt6UiTools_DIR=$KANSO_PORT_WORK/qt6/uitools/lib/cmake/Qt6UiTools \
  -DPython_EXECUTABLE=/usr/bin/python3 \
  -DOPENGL_INCLUDE_DIR=$KANSO_PORT_WORK/telegram/prefix/include \
  -DOPENGL_gl_LIBRARY=/usr/lib/libGL.so \
  -DOPENGL_opengl_LIBRARY=/usr/lib/libGL.so \
  -DOpenGL_GL_PREFERENCE=LEGACY \
  -DMODULES="Core;Gui;Widgets;UiTools" \
  -DBUILD_TESTS=OFF \
  -DDISABLE_PYI=ON \
  -DNO_QT_TOOLS=yes \
  > "$LOG" 2>&1

# Refuse a build that turned SIMD back on. -mno-sse3 must not count as -msse3.
if grep -R -n -E '(^|[^n-])-m(sse3|ssse3|sse4|avx)|-march=native' "$BUILD" --include='*.ninja' --include='flags.make' --include='build.ninja' >> "$LOG" 2>/dev/null; then
  echo "SIMD_FLAG_REFUSED" | tee -a "$LOG"
  exit 2
fi
echo "CONFIGURE_OK" | tee -a "$LOG"
/usr/bin/ninja.kanso -C "$BUILD" -j3 >> "$LOG" 2>&1
echo "BUILD_OK" | tee -a "$LOG"
cmake --install "$BUILD" >> "$LOG" 2>&1
echo "INSTALL_OK" | tee -a "$LOG"
