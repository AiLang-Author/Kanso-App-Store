#!/bin/bash
# Build FreeCAD 1.1.4 dependencies on the Phenom. Generic x86-64, SSE2 only.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
QT=$KANSO_PORT_WORK/qt6
GLINC=$KANSO_PORT_WORK/telegram/prefix/include
LOG=$ROOT/logs/deps.log
mkdir -p "$ROOT"/{src,prefix,build,stamps,logs}
exec >>"$LOG" 2>&1
echo "===== deps $(date -Is) ====="

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa -I${GLINC}"
export CFLAGS="$FLAGS"
export CXXFLAGS="$FLAGS"
export LD_LIBRARY_PATH="${QT}/install/lib:${QT}/svg/lib:${QT}/linguist/lib:$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
NINJA=/usr/bin/ninja.kanso

die() { echo "FAIL: $*" >&2; exit 1; }

extract_gz() {
  local arc="$1" marker="$2"
  if [ -e "$marker" ]; then
    echo "already extracted $marker"
    return 0
  fi
  echo "extract $arc"
  gzip -dc "$ROOT/tarballs/$arc" | tar -x -C "$ROOT/src"
}

wait_file() {
  local f="$1"
  local n=0
  while [ ! -s "$f" ]; do
    n=$((n + 1))
    if [ "$n" -gt 180 ]; then die "timed out waiting for $f"; fi
    echo "waiting for $f"
    sleep 20
  done
  gzip -t "$f" || die "gzip test failed: $f"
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

cmake_cfg() {
  local name="$1" src="$2"
  shift 2
  local bdir=$ROOT/build/$name
  cmake -G Ninja -S "$src" -B "$bdir" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_C_FLAGS="$FLAGS" \
    -DCMAKE_CXX_FLAGS="$FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_PREFIX_PATH="$PREFIX" \
    -DCMAKE_INCLUDE_PATH="$GLINC" \
    -DOpenGL_GL_PREFERENCE=LEGACY \
    -DOPENGL_INCLUDE_DIR="$GLINC" \
    -DOPENGL_gl_LIBRARY=/usr/lib/libGL.so \
    "$@"
  check_flags "$bdir"
}

build_one() {
  local name="$1"
  local bdir=$ROOT/build/$name
  if [ -f "$ROOT/stamps/$name" ]; then
    echo "skip $name"
    return 0
  fi
  echo "BUILD $name $(date -Is)"
  "$NINJA" -C "$bdir" -j"$2"
  "$NINJA" -C "$bdir" install
  touch "$ROOT/stamps/$name"
  echo "DONE $name $(date -Is)"
}

# ---- OpenCASCADE, the long job. No X11 on this machine. ----
build_occt() {
  if [ -f "$ROOT/stamps/occt" ]; then
    echo "skip occt"
    return 0
  fi
  wait_file "$ROOT/tarballs/OCCT-V7_8_1.tar.gz"
  extract_gz OCCT-V7_8_1.tar.gz "$ROOT/src/OCCT-V7_8_1/CMakeLists.txt"
  local src
  src=$(echo "$ROOT/src"/OCCT-*)
  echo "OCCT configure $(date -Is) src=$src"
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
  echo "OCCT compile $(date -Is)"
  "$NINJA" -C "$ROOT/build/occt" -j4
  "$NINJA" -C "$ROOT/build/occt" install
  touch "$ROOT/stamps/occt"
  echo "DONE occt $(date -Is)"
}

build_occt > "$ROOT/logs/occt.log" 2>&1 &
OCCT_PID=$!
disown "$OCCT_PID"
echo "$OCCT_PID" > "$ROOT/occt.pid"
echo "occt pid $OCCT_PID"

# ---- Qt UiTools into its own prefix. Do not touch qt6/install. ----
if [ ! -f "$ROOT/stamps/uitools" ]; then
  echo "BUILD uitools $(date -Is)"
  mkdir -p "$ROOT/build/qt-uitools"
  (
    cd "$ROOT/build/qt-uitools"
    "$QT/install/bin/qt-configure-module" \
      "$QT/../qt-apps/src/qttools-src/qttools-everywhere-src-6.10.3" \
      -DCMAKE_INSTALL_PREFIX="$QT/uitools" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_FLAGS="$FLAGS" \
      -DCMAKE_CXX_FLAGS="$FLAGS" \
      -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
      -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
      -no-feature-assistant \
      -no-feature-designer \
      -no-feature-linguist \
      -no-feature-pixeltool \
      -no-feature-distancefieldgenerator \
      -no-feature-qtattributionsscanner \
      -no-feature-qtplugininfo \
      -no-feature-qdbus \
      -no-feature-qtdiag \
      -no-feature-clang
  )
  if [ $? -ne 0 ]; then
    echo "uitools configure failed, continuing with the other libraries"
  else
    check_flags "$ROOT/build/qt-uitools" || echo "uitools flag check failed"
    "$NINJA" -C "$ROOT/build/qt-uitools" -j2 && "$NINJA" -C "$ROOT/build/qt-uitools" install && touch "$ROOT/stamps/uitools"
    echo "uitools step finished $(date -Is) stamp=$([ -f "$ROOT/stamps/uitools" ] && echo yes || echo no)"
  fi
fi

# ---- small libraries ----
mkdir -p "$PREFIX/include/GL"
if [ ! -s "$PREFIX/include/GL/glu.h" ]; then
  curl -fL --retry 4 -o "$PREFIX/include/GL/glu.h" \
    https://gitlab.freedesktop.org/mesa/glu/-/raw/glu-9.0.3/include/GL/glu.h \
    || die "glu.h download"
fi
FLAGS="$FLAGS -I$PREFIX/include"
export CFLAGS="$FLAGS" CXXFLAGS="$FLAGS"

cmake_cfg fmt "$ROOT/src/fmt-10.2.1" -DFMT_DOC=OFF -DFMT_TEST=OFF -DBUILD_SHARED_LIBS=ON
build_one fmt 2

cmake_cfg yaml "$ROOT/src/yaml-cpp-0.8.0" \
  -DYAML_CPP_BUILD_TESTS=OFF -DYAML_CPP_BUILD_TOOLS=OFF -DYAML_BUILD_SHARED_LIBS=ON -DBUILD_SHARED_LIBS=ON
build_one yaml 2

cmake_cfg xerces "$ROOT/src/xerces-c-3.2.5" -DBUILD_SHARED_LIBS=ON -Dnetwork=OFF
build_one xerces 2

cmake_cfg coin "$ROOT/src/coin-4.0.10" \
  -DCOIN_BUILD_SHARED_LIBS=ON \
  -DCOIN_BUILD_TESTS=OFF \
  -DCOIN_BUILD_DOCUMENTATION=OFF \
  -DCOIN_BUILD_GLX=OFF \
  -DCOIN_BUILD_EGL=OFF \
  -DHAVE_SOUND=OFF \
  -DCOIN_HAVE_JAVASCRIPT=OFF \
  -DUSE_EXTERNAL_EXPAT=ON \
  -DFONTCONFIG_RUNTIME_LINKING=OFF \
  -DOPENAL_RUNTIME_LINKING=OFF \
  -DSIMAGE_RUNTIME_LINKING=OFF \
  -DSPIDERMONKEY_RUNTIME_LINKING=OFF \
  -DGLU_RUNTIME_LINKING=ON
build_one coin 2

# ---- boost and eigen, which may still be downloading ----
if [ ! -f "$ROOT/stamps/boost" ]; then
  wait_file "$ROOT/tarballs/boost_1_83_0.tar.gz"
  extract_gz boost_1_83_0.tar.gz "$ROOT/src/boost_1_83_0/bootstrap.sh"
  echo "BUILD boost $(date -Is)"
  (
    cd "$ROOT/src/boost_1_83_0"
    ./bootstrap.sh --prefix="$PREFIX"
    ./b2 -j2 link=shared runtime-link=shared threading=multi variant=release cxxstd=20 \
      cxxflags="$FLAGS" cflags="$FLAGS" linkflags="-fPIC" \
      --with-filesystem --with-program_options --with-regex --with-system \
      --with-thread --with-date_time --with-iostreams --with-serialization --with-graph \
      install
  ) || die "boost"
  touch "$ROOT/stamps/boost"
  echo "DONE boost $(date -Is)"
fi

if [ ! -f "$ROOT/stamps/eigen" ]; then
  if [ ! -s "$ROOT/tarballs/eigen-3.4.0.tar.gz" ]; then
    if [ -s "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" ]; then
      # curl may still be writing the partial
      while pgrep -f 'eigen-3.4.0.tar.gz' >/dev/null; do
        echo "waiting for eigen curl"
        sleep 10
      done
    fi
    if [ -s "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" ] && [ ! -s "$ROOT/tarballs/eigen-3.4.0.tar.gz" ]; then
      gzip -t "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" && mv "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" "$ROOT/tarballs/eigen-3.4.0.tar.gz"
    fi
    if [ ! -s "$ROOT/tarballs/eigen-3.4.0.tar.gz" ]; then
      curl -fL --retry 4 -o "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" \
        https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.gz \
        || die "eigen download"
      mv "$ROOT/tarballs/eigen-3.4.0.tar.gz.partial" "$ROOT/tarballs/eigen-3.4.0.tar.gz"
    fi
  fi
  gzip -t "$ROOT/tarballs/eigen-3.4.0.tar.gz" || die "eigen gzip"
  extract_gz eigen-3.4.0.tar.gz "$ROOT/src/eigen-3.4.0/CMakeLists.txt"
  cmake_cfg eigen "$ROOT/src/eigen-3.4.0" -DBUILD_TESTING=OFF
  build_one eigen 2
fi

echo "waiting for occt pid $OCCT_PID"
wait "$OCCT_PID" || die "occt failed, see $ROOT/logs/occt.log"
echo "ALL_DEPS_OK $(date -Is)"
