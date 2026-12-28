#!/bin/bash
# Build ZL Equalizer for Kanso OS with the Kanso GCC 13.
#
# usage: KANSO_OS_DIR=<Kanso OS checkout> ./build.sh
#
# Get the sources first: App-Store-Scripts-Tools-Packager/fetch-sources.sh
# Multimedia-Audio/zl-equalizer.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../.." && pwd)
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
OUT=${ZL_EQUALIZER_OUT:-$SRC/zl-equalizer-build}
JOBS=${JOBS:-3}
SYSROOT=$BR/host/x86_64-buildroot-linux-gnu/sysroot
CROSS=$BR/host/bin/x86_64-buildroot-linux-gnu-
# CMake of the SDK.
export PATH=$BR/host/bin:$PATH

for f in "$SRC/zl-equalizer/LICENSE.md" \
	"$SRC/zl-equalizer-highway/hwy/highway.h" \
	"$SRC/zl-equalizer-fft/src/zldsp_fft_rfft.hpp" \
	"$SRC/VST3-renku/vst3sdk/CMakeLists.txt"; do
	[ -f "$f" ] || { echo "build: missing $f, run fetch-sources.sh" >&2; exit 1; }
done
mkdir -p "$OUT"
cat > "$OUT/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER ${CROSS}gcc)
set(CMAKE_CXX_COMPILER ${CROSS}g++)
set(CMAKE_FIND_ROOT_PATH $SYSROOT)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
EOF
cmake -S "$HERE/host" -B "$OUT/plugin" -G "Unix Makefiles" \
	-DCMAKE_TOOLCHAIN_FILE="$OUT/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_SKIP_RPATH=ON \
	-DZL_EQUALIZER_DIR="$SRC/zl-equalizer" \
	-DHIGHWAY_DIR="$SRC/zl-equalizer-highway" -DFFT_DIR="$SRC/zl-equalizer-fft" \
	-DVST3_SDK_DIR="$SRC/VST3-renku/vst3sdk" \
	-DKANSO_SRC="$OS/src/kanso" -DKANSO_LIBS="$BR/target/usr/lib"
cmake --build "$OUT/plugin" -j"$JOBS" --target ZLEqualizer
"${CROSS}readelf" -d "$OUT/plugin/VST3/Release/ZLEqualizer.vst3/Contents/x86_64-haiku/ZLEqualizer.so" \
	| grep NEEDED
