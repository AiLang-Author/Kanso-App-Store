#!/bin/sh
# Build what the qt6-svg, qt6-imageformats and bglstub packages contain,
# with the Kanso GCC 13, against the Qt that build-qtbase.sh installed.
#
#   KANSO_QT_WORK=/path/to/work KANSO_QT_EXTRA=/path/to/output ./build-modules.sh
#
# The two Qt source archives must be in KANSO_QT_WORK. They come from
# https://download.qt.io/official_releases/qt/6.10/6.10.3/submodules/
# WebP is the copy in Qt's own source, linked into the plug-in, so
# qt6-imageformats needs no libwebp package.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
WORK=${KANSO_QT_WORK:?set KANSO_QT_WORK to a work folder}
OUT=${KANSO_QT_EXTRA:?set KANSO_QT_EXTRA to the folder to install to}
PREFIX=${QTBASE_PREFIX:-$HOME/kanso-qt/install}
KANSO_OS_DIR=${KANSO_OS_DIR:-$HOME/kanso-wt/main}
BR=${KANSO_BR:-$HOME/kanso-br}/host
CC=$BR/bin/x86_64-buildroot-linux-gnu-gcc
CXX=$BR/bin/x86_64-buildroot-linux-gnu-g++
GL=${GL_LIB_DIR:-/usr/lib/x86_64-linux-gnu}
JOBS=${JOBS:-3}
SSE2_MAX="-march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f"

# The sysroot has no OpenGL. Take only its headers and link names from the
# build PC; without them CMake drops Qt Gui and builds nothing.
mkdir -p "$WORK/gl"
ln -sfn /usr/include/GL "$WORK/gl/GL"
ln -sfn /usr/include/KHR "$WORK/gl/KHR"

build() {
	name=$1
	sum=$2
	shift 2
	tar=$WORK/$name-everywhere-src-6.10.3.tar.xz
	echo "$sum  $tar" | sha256sum -c --quiet -
	src=$WORK/$name-everywhere-src-6.10.3
	[ -d "$src" ] || tar -C "$WORK" -xf "$tar"
	rm -rf "$WORK/build-$name"
	cmake -S "$src" -B "$WORK/build-$name" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
		-DCMAKE_C_FLAGS="$SSE2_MAX" -DCMAKE_CXX_FLAGS="$SSE2_MAX" \
		-DCMAKE_SHARED_LINKER_FLAGS="-Wl,--allow-shlib-undefined -Wl,--as-needed" \
		-DCMAKE_MODULE_LINKER_FLAGS="-Wl,--allow-shlib-undefined -Wl,--as-needed" \
		-DCMAKE_PREFIX_PATH="$PREFIX" -DCMAKE_INSTALL_PREFIX="$OUT" \
		-DOPENGL_INCLUDE_DIR="$WORK/gl" -DOPENGL_GLX_INCLUDE_DIR="$WORK/gl" \
		-DOPENGL_opengl_LIBRARY="$GL/libOpenGL.so.0" \
		-DOPENGL_glx_LIBRARY="$GL/libGLX.so.0" \
		-DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF "$@"
	cmake --build "$WORK/build-$name" -j "$JOBS"
	cmake --install "$WORK/build-$name"
	mkdir -p "$OUT/licenses"
	rm -rf "$OUT/licenses/$name"
	cp -r "$src/LICENSES" "$OUT/licenses/$name"
}

build qtsvg b3223fe005f6a4c7f21f34e4ee6ce0094737cff9503ba15bbb171ac18794f76d &
svg=$!
build qtimageformats 84605dd91037482b5b7c7ecc5c27aee8acc1cd7f1fe77bc564777ddf365d7d28 \
	-DQT_FEATURE_system_webp=OFF -DQT_FEATURE_webp=ON \
	-DQT_FEATURE_tiff=OFF -DQT_FEATURE_jasper=OFF -DQT_FEATURE_mng=OFF &
img=$!
wait "$svg"
wait "$img"
cp "$WORK/qtimageformats-everywhere-src-6.10.3/src/3rdparty/libwebp/COPYING" \
	"$OUT/licenses/qtimageformats/libwebp-COPYING.txt"

I=$KANSO_OS_DIR/src/kanso/libs/include
mkdir -p "$OUT/lib"
"$CXX" -std=gnu++17 -O2 -fPIC -shared -s -Wall -Wno-multichar $SSE2_MAX \
	-I"$I/flat" -I"$I" -Wl,-soname,libbglstub.so \
	-o "$OUT/lib/libbglstub.so" "$ROOT/bglstub.cpp"

for f in lib/libQt6Svg.so.6 lib/libQt6SvgWidgets.so.6 lib/libbglstub.so \
	plugins/imageformats/libqsvg.so plugins/iconengines/libqsvgicon.so \
	plugins/imageformats/libqwebp.so; do
	[ -e "$OUT/$f" ] || { echo "build-modules: $f was not built" >&2; exit 1; }
	"$BR/bin/x86_64-buildroot-linux-gnu-strip" --strip-unneeded "$OUT/$f"
done
