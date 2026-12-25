#!/bin/bash
# Finish FreeCAD deps that the first script missed. Do not touch the OCCT build.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
GLINC=$KANSO_PORT_WORK/telegram/prefix/include
NINJA=/usr/bin/ninja.kanso
LOG=$ROOT/logs/rest.log
mkdir -p "$ROOT/logs" "$ROOT/stamps"
exec >>"$LOG" 2>&1
echo "===== rest $(date -Is) ====="
ps | grep ninja.kanso | grep -v grep || echo "occt ninja not in process list"

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"

die() { echo "FAIL: $*" >&2; exit 1; }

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

# Boost 1.83 must not see the Telegram prefix. That tree is Boost 1.86 and
# broke filesystem (weakly_canonical vs weakly_canonical_v4).
if [ ! -e "$PREFIX/lib/libboost_filesystem.so.1.83.0" ]; then
  echo "BUILD boost $(date -Is)"
  (
    cd "$ROOT/src/boost_1_83_0"
    unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH CFLAGS CXXFLAGS
    ./b2 -j2 link=shared runtime-link=shared threading=multi variant=release cxxstd=20 \
      cxxflags="$FLAGS" cflags="$FLAGS" linkflags="-fPIC" \
      --with-filesystem --with-program_options --with-regex --with-system \
      --with-thread --with-date_time --with-iostreams --with-serialization --with-graph \
      install
  ) || die "boost"
  if [ ! -e "$PREFIX/lib/libboost_filesystem.so.1.83.0" ]; then
    die "boost filesystem library missing after install"
  fi
  # The compile line must not have pulled the 1.86 headers.
  if grep -q "$KANSO_PORT_WORK/telegram/prefix/include/boost" "$LOG"; then
    die "boost compile included Telegram Boost headers"
  fi
  touch "$ROOT/stamps/boost"
  echo "DONE boost $(date -Is)"
else
  echo "skip boost, filesystem already present"
  touch "$ROOT/stamps/boost"
fi

# program_options, thread, and graph were compiled earlier with the Telegram
# Boost 1.86 include path on the command line. Rebuild just those three.
if [ ! -f "$ROOT/stamps/boost-clean" ]; then
  echo "REBUILD contaminated boost libs $(date -Is)"
  (
    cd "$ROOT/src/boost_1_83_0"
    unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH CFLAGS CXXFLAGS
    rm -rf \
      bin.v2/libs/program_options/build \
      bin.v2/libs/thread/build \
      bin.v2/libs/graph/build
    ./b2 -j2 link=shared runtime-link=shared threading=multi variant=release cxxstd=20 \
      cxxflags="$FLAGS" cflags="$FLAGS" linkflags="-fPIC" \
      --with-program_options --with-thread --with-graph \
      install
  ) || die "boost clean rebuild"
  B2="$ROOT/src/boost_1_83_0/bin.v2/libs"
  for lib in program_options thread graph filesystem; do
    if grep -l "telegram/prefix/include/boost" "$B2/$lib" -r >/dev/null 2>&1; then
      die "boost $lib still references Telegram headers"
    fi
  done
  touch "$ROOT/stamps/boost-clean"
  echo "DONE boost-clean $(date -Is)"
else
  echo "skip boost-clean"
fi

if [ ! -f "$ROOT/stamps/eigen" ]; then
  echo "BUILD eigen $(date -Is)"
  if [ ! -s "$ROOT/tarballs/eigen-3.4.0.tar.gz" ]; then
    gzip -t "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" || die "eigen gzip"
    mv "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" "$ROOT/tarballs/eigen-3.4.0.tar.gz"
  fi
  if [ ! -f "$ROOT/src/eigen-3.4.0/CMakeLists.txt" ]; then
    echo "extract eigen"
    gzip -dc "$ROOT/tarballs/eigen-3.4.0.tar.gz" | tar -x -C "$ROOT/src"
  fi
  src=$(echo "$ROOT/src"/eigen-3.4.0*)
  if [ ! -f "$src/CMakeLists.txt" ]; then
    die "eigen source not found under $ROOT/src"
  fi
  cmake -G Ninja -S "$src" -B "$ROOT/build/eigen" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_C_FLAGS="$FLAGS" \
    -DCMAKE_CXX_FLAGS="$FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DBUILD_TESTING=OFF \
    || die "eigen configure"
  check_flags "$ROOT/build/eigen"
  "$NINJA" -C "$ROOT/build/eigen" -j2 || die "eigen build"
  "$NINJA" -C "$ROOT/build/eigen" install || die "eigen install"
  touch "$ROOT/stamps/eigen"
  echo "DONE eigen $(date -Is)"
else
  echo "skip eigen"
fi

# Coin already installed with both GLX and EGL off. The machine has libEGL,
# GLES, GBM, and Mesa DRI. GLX stays off: there is no libGLX and no X11.
echo "BUILD coin-egl $(date -Is)"
rm -f "$ROOT/stamps/coin"
cmake -G Ninja -S "$ROOT/src/coin-4.0.10" -B "$ROOT/build/coin" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PREFIX" \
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
if ! grep -q '^#define HAVE_EGL' "$ROOT/build/coin/src/config.h"; then
  echo "coin config.h EGL lines:"
  grep -n "HAVE_EGL\|HAVE_GLX" "$ROOT/build/coin/src/config.h" || true
  die "coin configure did not enable EGL"
fi
if grep -q '^#define HAVE_GLX 1' "$ROOT/build/coin/src/config.h"; then
  die "coin configure enabled GLX"
fi
"$NINJA" -C "$ROOT/build/coin" -j1 || die "coin build"
"$NINJA" -C "$ROOT/build/coin" install || die "coin install"
# Installed library must actually link libEGL.
if ! readelf -d "$PREFIX/lib64/libCoin.so.80.0.10" | grep -q 'libEGL'; then
  readelf -d "$PREFIX/lib64/libCoin.so.80.0.10" || true
  die "installed libCoin does not need libEGL"
fi
touch "$ROOT/stamps/coin"
echo "DONE coin $(date -Is)"
echo "DONE rest $(date -Is)"
