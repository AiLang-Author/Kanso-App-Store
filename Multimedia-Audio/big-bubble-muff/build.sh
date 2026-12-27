#!/bin/bash
# Build Big Bubble Muff for Kanso OS with the Kanso GCC 13.
#
# usage: KANSO_OS_DIR=<Kanso OS checkout> ./build.sh
#
# Get the sources first: App-Store-Scripts-Tools-Packager/fetch-sources.sh
# Multimedia-Audio/big-bubble-muff. It draws with Cairo into a native window.
# Cairo and Pixman are built here, without X11, and linked in,
# so it needs nothing but kanso_base.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../.." && pwd)
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
OUT=${BBM_OUT:-$SRC/big-bubble-muff-build}
JOBS=${JOBS:-3}
SYSROOT=$BR/host/x86_64-buildroot-linux-gnu/sysroot
CROSS=$BR/host/bin/x86_64-buildroot-linux-gnu-
P=$OUT/prefix
# Meson and Ninja of the SDK, with its own Python.
export PATH=$BR/host/bin:$PATH

for f in "$SRC/Big-Bubble-Muff-VST3/CMakeLists.txt" "$SRC/cairo-1.18.2.tar.xz" \
	"$SRC/pixman-0.44.2.tar.xz"; do
	[ -f "$f" ] || { echo "build: missing $f, run fetch-sources.sh" >&2; exit 1; }
done
mkdir -p "$OUT/src" "$P/lib/pkgconfig"

# The base's own FreeType, PNG and zlib, by full path: this pkg-config has to
# find them beside the libraries built here.
for pc in freetype2 libpng16 libpng zlib; do
	sed "s|^prefix=.*|prefix=$SYSROOT/usr|" "$SYSROOT/usr/lib/pkgconfig/$pc.pc" \
		| sed "s|^\(exec_prefix\)=/usr|\1=\${prefix}|; s|^\(libdir\)=/usr|\1=\${prefix}|; s|^\(includedir\)=/usr|\1=\${prefix}|; s|-L/usr/lib|-L$SYSROOT/usr/lib|" \
		> "$P/lib/pkgconfig/$pc.pc"
done
cat > "$OUT/pkg-config" <<EOF
#!/bin/sh
PKG_CONFIG_LIBDIR=$P/lib/pkgconfig PKG_CONFIG_PATH= PKG_CONFIG_SYSROOT_DIR= \\
	exec $BR/host/bin/pkgconf --static "\$@"
EOF
chmod 755 "$OUT/pkg-config"
cat > "$OUT/cross.ini" <<EOF
[binaries]
c = '${CROSS}gcc'
cpp = '${CROSS}g++'
ar = '${CROSS}gcc-ar'
strip = '${CROSS}strip'
pkg-config = '$OUT/pkg-config'
[properties]
needs_exe_wrapper = true
ipc_rmid_deferred_release = true
[host_machine]
system = 'linux'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
EOF
cat > "$OUT/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER ${CROSS}gcc)
set(CMAKE_CXX_COMPILER ${CROSS}g++)
set(CMAKE_FIND_ROOT_PATH $P $SYSROOT)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(PKG_CONFIG_EXECUTABLE $OUT/pkg-config CACHE FILEPATH "" FORCE)
EOF

meson_lib() { # name archive options...
	local name=$1 archive=$2
	shift 2
	[ ! -f "$OUT/$name.ok" ] || return 0
	rm -rf "$OUT/src/$name" "$OUT/$name"
	mkdir -p "$OUT/src/$name"
	tar xf "$SRC/$archive" -C "$OUT/src/$name" --strip-components=1
	meson setup "$OUT/$name" "$OUT/src/$name" \
		--cross-file "$OUT/cross.ini" --prefix="$P" --libdir=lib \
		--buildtype=release --default-library=static -Dauto_features=disabled \
		-Dtests=disabled "$@"
	ninja -C "$OUT/$name" -j"$JOBS" install
	touch "$OUT/$name.ok"
}
meson_lib pixman pixman-0.44.2.tar.xz -Dsse2=enabled -Dssse3=enabled
meson_lib cairo cairo-1.18.2.tar.xz -Dfreetype=enabled -Dpng=enabled -Dzlib=enabled

# Puts the art and fonts into a source file, on this machine.
g++ -std=c++20 -O1 -o "$OUT/embed_resources" "$SRC/Big-Bubble-Muff-VST3/tools/embed_resources.cpp"

cmake -S "$HERE/host" -B "$OUT/plugin" -G "Unix Makefiles" \
	-DCMAKE_TOOLCHAIN_FILE="$OUT/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_SKIP_RPATH=ON \
	-DBBM_DIR="$SRC/Big-Bubble-Muff-VST3" -DBBM_EMBED_RESOURCES="$OUT/embed_resources" -DVST3_SDK_DIR="$SRC/VST3-renku/vst3sdk" \
	-DKANSO_SRC="$OS/src/kanso" -DKANSO_LIBS="$BR/target/usr/lib" \
	-DCMAKE_MODULE_LINKER_FLAGS="-Wl,--exclude-libs,libcairo.a:libpixman-1.a" \
	-DCMAKE_SHARED_LINKER_FLAGS="-Wl,--exclude-libs,libcairo.a:libpixman-1.a"
cmake --build "$OUT/plugin" -j"$JOBS" --target BigBubbleMuff
"${CROSS}readelf" -d "$OUT/plugin/VST3/Release/BigBubbleMuff.vst3/Contents/x86_64-haiku/BigBubbleMuff.so" \
	| grep NEEDED
