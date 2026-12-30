#!/bin/sh
# Build a library that games need and Kanso OS does not have, from source.
#
# usage: kanso-game-lib.sh openal|libzip <build folder> <library folder>
#
# kpac-port.sh runs a recipe with the needed variables set: CC, CXX, AR,
# RANLIB, STRIP, SYSROOT, JOBS, OS_DIR and OUT. The shared library goes to
# <library folder>, headers to <build folder>/include, and the licence to
# <build folder>/<name>.txt.
set -eu
[ $# -eq 3 ] || { echo "usage: $0 openal|libzip <build folder> <library folder>" >&2; exit 2; }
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
	tar -xzf "$file" -C "$build"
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
	;;
*) echo "kanso-game-lib: not openal or libzip: $which" >&2; exit 2 ;;
esac
