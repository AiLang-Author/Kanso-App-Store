#!/bin/bash
# Continue the GCC 13 FreeCAD build after fixing the GL header symlinks.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
: "${KANSO_GCC:?the folder of the Kanso GCC 13}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
PREFIX=$ROOT/prefix
GCC=$KANSO_GCC
NINJA=/usr/bin/ninja.kanso
LOG=$ROOT/logs/gcc13-resume3.log
JOBS=2
export PATH="$GCC/bin:$PATH"
export CC="$GCC/bin/gcc"
export CXX="$GCC/bin/g++"
export LD_LIBRARY_PATH="$KANSO_PORT_WORK/qt6/install/lib:$KANSO_PORT_WORK/qt6/svg/lib:$KANSO_PORT_WORK/qt6/linguist/lib:$KANSO_PORT_WORK/qt6/uitools/lib:$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

mkdir -p "$ROOT/logs"
exec >>"$LOG" 2>&1
echo "===== freecad gui resume $(date -Is) ====="

die() { echo "FAIL: $*" >&2; exit 1; }

assert_gcc13() {
  local text
  text=$(readelf -p .comment "$1")
  printf '%s\n' "$text" | grep -q '13.2.0' || die "$1 was not built by GCC 13.2.0"
  if printf '%s\n' "$text" | grep -q '12.3.0'; then
    echo "WARN: $1 also contains a GCC 12.3 comment"
  fi
}

FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"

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
  -DCMAKE_CXX_FLAGS="$FLAGS -I$PREFIX/include" \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCoin_DIR="$PREFIX/lib64/cmake/Coin-4.0.10" \
  -DPython3_EXECUTABLE=/usr/bin/python3 \
  || die "pivy configure"
"$NINJA" -C "$ROOT/build/pivy" -j"$JOBS" || die "pivy build"
"$NINJA" -C "$ROOT/build/pivy" install || die "pivy install"
echo "DONE pivy $(date -Is)"
echo "DONE rebuild $(date -Is)"
