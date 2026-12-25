#!/bin/sh
# Build upstream Qt 6.10.3 qtbase for Kanso. No Haiku patch is applied.
# The kernel glue in dev-qt/qt6-base/patches/qt6_base-6.10.3.patchset is
# for Haiku's kernel and C library. This script leaves that file alone
# and configures the stock Linux sources.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname "$0")" && pwd)"
WORK="${KANSO_QT_WORK:?set KANSO_QT_WORK to a work folder}"
TARBALL="${QTBASE_TARBALL:-$WORK/qtbase-everywhere-src-6.10.3.tar.xz}"
SRC="$WORK/qtbase-everywhere-src-6.10.3"
BUILD="$WORK/build-qtbase"
PREFIX="${QTBASE_PREFIX:-$WORK/install}"
EXPECTED=383dc907816338f0cba72088a524c07458dfc69ce684ca9132fcc4fe91c24b0b

if [ ! -f "$TARBALL" ]; then
	echo "missing $TARBALL" >&2
	exit 1
fi
got=$(sha256sum "$TARBALL" | awk '{print $1}')
if [ "$got" != "$EXPECTED" ]; then
	echo "checksum mismatch for $TARBALL" >&2
	echo "got $got" >&2
	exit 1
fi

if [ ! -f "$SRC/CMakeLists.txt" ]; then
	tar -C "$WORK" -xf "$TARBALL"
fi

# SSE2 is the ceiling. The Kanso PC is a Phenom II: SSE2 and SSE4a,
# no SSSE3, SSE4.1, SSE4.2, or AVX. Qt's extra SIMD parts are compiled
# with flags such as -march=haswell, which override an earlier -mno-avx,
# so those features have to be off. -mno-* covers every other file.
SSE2_MAX="-march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed"
SIMD_OFF="sse3 ssse3 sse4_1 sse4_2 avx f16c avx2 avx512f avx512er avx512cd avx512pf avx512dq avx512bw avx512vl avx512ifma avx512vbmi avx512vbmi2 aesni vaes rdrnd rdseed shani"
feat_off=""
for feat in $SIMD_OFF; do
	feat_off="$feat_off -DFEATURE_${feat}=OFF"
done

cmake -S "$SRC" -B "$BUILD" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="$SSE2_MAX" \
	-DCMAKE_CXX_FLAGS="$SSE2_MAX" \
	-DCMAKE_INSTALL_PREFIX="$PREFIX" \
	-DQT_BUILD_EXAMPLES=OFF \
	-DQT_BUILD_TESTS=OFF \
	-DFEATURE_sse2=ON \
	$feat_off \
	-DQT_FEATURE_xcb=OFF \
	-DQT_FEATURE_xkbcommon=OFF \
	-DQT_FEATURE_vulkan=OFF \
	-DQT_FEATURE_system_zlib=ON \
	-DQT_FEATURE_system_png=ON \
	-DQT_FEATURE_system_freetype=ON \
	-DQT_FEATURE_system_harfbuzz=ON \
	-DQT_FEATURE_system_pcre2=ON

cmake --build "$BUILD"
cmake --install "$BUILD"

cmake -S "$ROOT" -B "$WORK/build-plugin" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="$SSE2_MAX" \
	-DCMAKE_CXX_FLAGS="$SSE2_MAX" \
	-DCMAKE_PREFIX_PATH="$PREFIX" \
	-DCMAKE_INSTALL_PREFIX="$PREFIX" \
	-DQT_NO_PRIVATE_MODULE_WARNING=ON \
	-DKANSO_SRC="${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}/src/kanso" \
	-DKANSO_BUILD="${KANSO_BUILD:-$KANSO_OS_DIR/build}"
cmake --build "$WORK/build-plugin"
cmake --install "$WORK/build-plugin"

echo "qtbase and libqhaiku installed under $PREFIX"
