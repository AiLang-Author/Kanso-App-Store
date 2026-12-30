#!/bin/sh
# Build a library that games need and Kanso OS does not have, from source.
#
# usage: kanso-game-lib.sh openal|libzip <build folder> <library folder>
#        kanso-game-lib.sh physfs|libsodium|opus|libtheora|fribidi|harfbuzz|libvpx
#                          <build folder> <prefix>
#
# kpac-port.sh runs a recipe with the needed variables set: CC, CXX, AR,
# RANLIB, STRIP, SYSROOT and JOBS. The recipe adds OS_DIR and OUT.
# openal and libzip are shared: the library goes to <library folder> and the
# headers to <build folder>/include. The others are static and are installed
# in <prefix>. The licence is <build folder>/<name>.txt.
set -eu
[ $# -eq 3 ] || { echo "usage: $0 <library> <build folder> <library folder or prefix>" >&2; exit 2; }
which=$1 build=$2 dest=$3
tools=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
mkdir -p "$build/include" "$dest" "$OUT/cache"

# fetch NAME SHA256 URL: unpacked in the build folder, checked first.
fetch() {
	file=$OUT/cache/$1
	if ! printf '%s  %s\n' "$2" "$file" | sha256sum -c --status 2>/dev/null; then
		curl -fsSL --retry 3 -o "$file.part" "$3"
		mv "$file.part" "$file"
	fi
	printf '%s  %s\n' "$2" "$file" | sha256sum -c --quiet
	tar -xf "$file" -C "$build"
}

# static_make FOLDER [CONFIGURE OPTION]...
static_make() {
	cd "$build/$1"
	shift
	flags="--sysroot=$SYSROOT -O2 -fPIC"
	CFLAGS=$flags CXXFLAGS=$flags LDFLAGS="--sysroot=$SYSROOT" ./configure \
		--host="$(basename "${CC%-gcc}")" --prefix="$dest" \
		--enable-static --disable-shared "$@"
	make -j"$JOBS"
	make install
}

# static_cmake FOLDER [CMAKE OPTION]...
static_cmake() {
	src=$build/$1
	shift
	cmake -S "$src" -B "$build/out" -DCMAKE_SYSTEM_NAME=Linux \
		-DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_C_COMPILER="$CC" \
		-DCMAKE_CXX_COMPILER="$CXX" -DCMAKE_SYSROOT="$SYSROOT" \
		-DCMAKE_FIND_ROOT_PATH="$SYSROOT" \
		-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
		-DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
		-DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_PREFIX="$dest" \
		-DCMAKE_INSTALL_LIBDIR=lib "$@"
	cmake --build "$build/out" -j"$JOBS"
	cmake --install "$build/out"
}

case $which in
openal)
	fetch openal-soft-1.25.2.tar.gz fb27e5839aa11f0e5b9d33756965291fad5d6909ab928ea1f796f4a1a6877894 \
		https://github.com/kcat/openal-soft/archive/refs/tags/1.25.2.tar.gz
	mv "$build/openal-soft-1.25.2" "$build/openal-soft"
	KANSO_SOURCES_DIR=$build OPENAL_OUT=$build/out KANSO_OS_DIR=$OS_DIR \
		"$tools/../System-Libraries/media/openal-soft/build.sh"
	cp -a "$build"/out/libopenal.so.1* "$dest/"
	cp -a "$build/openal-soft/include/AL" "$build/include/"
	cp "$build/openal-soft/COPYING" "$build/openal.txt"
	lib=$dest/libopenal.so.1
	"${CC%gcc}readelf" -d "$lib" | grep -q 'libmedia\.so' || { echo "kanso-game-lib: no native sound in $lib" >&2; exit 1; }
	;;
libzip)
	fetch libzip-1.10.1.tar.gz 9669ae5dfe3ac5b3897536dc8466a874c8cf2c0e3b1fdd08d75b273884299363 \
		https://github.com/nih-at/libzip/releases/download/v1.10.1/libzip-1.10.1.tar.gz
	cmake -S "$build/libzip-1.10.1" -B "$build/out" \
		-DCMAKE_SYSTEM_NAME=Linux -DCMAKE_C_COMPILER="$CC" \
		-DCMAKE_SYSROOT="$SYSROOT" -DCMAKE_FIND_ROOT_PATH="$SYSROOT" \
		-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
		-DCMAKE_BUILD_TYPE=Release -DENABLE_BZIP2=OFF -DENABLE_LZMA=OFF \
		-DENABLE_ZSTD=OFF -DENABLE_COMMONCRYPTO=OFF -DENABLE_GNUTLS=OFF \
		-DENABLE_MBEDTLS=OFF -DENABLE_OPENSSL=OFF -DBUILD_TOOLS=OFF \
		-DBUILD_REGRESS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOC=OFF
	cmake --build "$build/out" -j"$JOBS"
	cp -a "$build"/out/lib/libzip.so.5* "$dest/"
	cp "$build/libzip-1.10.1/lib/zip.h" "$build/out/zipconf.h" "$build/include/"
	cp "$build/libzip-1.10.1/LICENSE" "$build/libzip.txt"
	# For programs that look for its CMake files.
	cmake --install "$build/out" --prefix "$build/root"
	;;
physfs)
	fetch physfs-3.2.0.tar.gz 1991500eaeb8d5325e3a8361847ff3bf8e03ec89252b7915e1f25b3f8ab5d560 \
		https://github.com/icculus/physfs/archive/refs/tags/release-3.2.0.tar.gz
	# Its CMake file is older than what CMake 4 accepts.
	static_cmake physfs-release-3.2.0 -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DPHYSFS_BUILD_SHARED=OFF -DPHYSFS_BUILD_TEST=OFF -DPHYSFS_BUILD_DOCS=OFF
	cp "$build/physfs-release-3.2.0/LICENSE.txt" "$build/physfs.txt"
	;;
libsodium)
	fetch libsodium-1.0.20.tar.gz ebb65ef6ca439333c2bb41a0c1990587288da07f6c7fd07cb3a18cc18d30ce19 \
		https://github.com/jedisct1/libsodium/releases/download/1.0.20-RELEASE/libsodium-1.0.20.tar.gz
	static_make libsodium-1.0.20
	cp "$build/libsodium-1.0.20/LICENSE" "$build/libsodium.txt"
	;;
opus)
	fetch opus-1.5.2.tar.gz 65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1 \
		https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz
	static_make opus-1.5.2 --disable-doc --disable-extra-programs
	cp "$build/opus-1.5.2/COPYING" "$build/opus.txt"
	;;
libtheora)
	fetch libtheora-1.1.1.tar.gz 40952956c47811928d1e7922cda3bc1f427eb75680c3c37249c91e949054916b \
		https://downloads.xiph.org/releases/theora/libtheora-1.1.1.tar.gz
	static_make libtheora-1.1.1 --disable-examples --disable-spec \
		--disable-oggtest --disable-vorbistest --with-ogg="$SYSROOT/usr"
	cp "$build/libtheora-1.1.1/COPYING" "$build/libtheora.txt"
	;;
fribidi)
	fetch fribidi-1.0.16.tar.xz 1b1cde5b235d40479e91be2f0e88a309e3214c8ab470ec8a2744d82a5a9ea05c \
		https://github.com/fribidi/fribidi/releases/download/v1.0.16/fribidi-1.0.16.tar.xz
	static_make fribidi-1.0.16
	cp "$build/fribidi-1.0.16/COPYING" "$build/fribidi.txt"
	;;
harfbuzz)
	fetch harfbuzz-8.3.0.tar.xz 109501eaeb8bde3eadb25fab4164e993fbace29c3d775bcaa1c1e58e2f15f847 \
		https://github.com/harfbuzz/harfbuzz/releases/download/8.3.0/harfbuzz-8.3.0.tar.xz
	static_cmake harfbuzz-8.3.0 -DHB_HAVE_FREETYPE=ON -DHB_BUILD_SUBSET=OFF
	cp "$build/harfbuzz-8.3.0/COPYING" "$build/harfbuzz.txt"
	;;
libvpx)
	fetch libvpx-1.14.1.tar.gz 901747254d80a7937c933d03bd7c5d41e8e6c883e0665fadcb172542167c7977 \
		https://github.com/webmproject/libvpx/archive/refs/tags/v1.14.1.tar.gz
	cd "$build/libvpx-1.14.1"
	CROSS=${CC%gcc} ./configure --target=x86_64-linux-gcc --prefix="$dest" \
		--enable-pic --disable-shared --disable-examples --disable-tools \
		--disable-docs --disable-unit-tests
	make -j"$JOBS"
	make install
	cp LICENSE "$build/libvpx.txt"
	;;
*) echo "kanso-game-lib: unknown library: $which" >&2; exit 2 ;;
esac
