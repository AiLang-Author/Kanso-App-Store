#!/bin/bash
# Build Cardinal for Kanso OS with the Kanso GCC 13.
#
# usage: KANSO_OS_DIR=<Kanso OS checkout> ./build.sh [variant ...]
#
# The variants are CardinalSynth (an instrument) and CardinalFX (an effect), and both are
# built by default. CardinalMini has few modules and is for trying things out.
# Get the sources first: App-Store-Scripts-Tools-Packager/fetch-sources.sh
# Multimedia-Audio/cardinal. Cardinal builds inside its source folder.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../.." && pwd)
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
JOBS=${JOBS:-3}
CROSS=$BR/host/bin/x86_64-buildroot-linux-gnu-
CARDINAL=$SRC/cardinal
DEP=$CARDINAL/src/Rack/dep
SND=$CARDINAL/kanso-sndfile
[ $# -gt 0 ] || set -- CardinalSynth CardinalFX

for f in "$CARDINAL/dpf/dgl/HaikuLock.hpp" "$DEP/nanovg/src/nanovg.h" \
	"$SRC/jansson-2.12.tar.gz" "$SRC/libsndfile-1.2.2.tar.xz"; do
	[ -f "$f" ] || { echo "build: missing $f, run fetch-sources.sh" >&2; exit 1; }
done

# Cardinal's makefiles download these when they are not there.
for each in jansson-2.12 zstd-1.4.5 libarchive-3.4.3 libsamplerate-0.1.9; do
	[ -d "$DEP/$each" ] || tar -C "$DEP" -xzf "$SRC/$each.tar.gz"
done

# Lets the audio file player read WAV, AIFF, FLAC, Ogg Vorbis and Opus, not only MP3. The
# libraries are linked in and hidden, so they never mix with the ones MediaWerks has.
if [ ! -f "$SND/lib/libsndfile.a" ]; then
	rm -rf "$SND"
	mkdir -p "$SND"
	for each in libogg-1.3.5.tar.xz libvorbis-1.3.7.tar.xz flac-1.4.3.tar.xz opus-1.5.2.tar.gz \
		libsndfile-1.2.2.tar.xz; do
		dir=$SND/src/${each%%-*}
		mkdir -p "$dir"
		tar -C "$dir" --strip-components=1 -xf "$SRC/$each"
		case $each in
			libvorbis*) set_="--disable-oggtest --disable-examples --disable-docs" ;;
			flac*) set_="--disable-cpplibs --disable-programs --disable-examples --disable-doxygen-docs" ;;
			opus*) set_="--disable-extra-programs --disable-doc" ;;
			libsndfile*) set_="--enable-external-libs --disable-mpeg --disable-full-suite
				--disable-sqlite --disable-alsa" ;;
			*) set_= ;;
		esac
		(cd "$dir" && env PKG_CONFIG=pkg-config PKG_CONFIG_LIBDIR="$SND/lib/pkgconfig" \
			CC="${CROSS}gcc" CFLAGS="-O2 -fPIC -fvisibility=hidden" \
			CPPFLAGS="-I$SND/include" LDFLAGS="-L$SND/lib" \
			./configure --host=x86_64-buildroot-linux-gnu --prefix="$SND" --libdir="$SND/lib" \
			--disable-shared --enable-static $set_ \
			&& make -j"$JOBS" && make install)
	done
	grep -q "HAVE_EXTERNAL_XIPH_LIBS 1" "$SND/src/libsndfile/src/config.h"
fi

KANSO=$OS/src/kanso
flags="-fPIC -DDISTRHO_KANSO -DHAVE_SNDFILE"
for each in libs/include kits/support kits/app kits/interface kits/storage kits/shared \
	libs/include/flat; do
	flags="$flags -idirafter $KANSO/$each"
done
export CFLAGS=$flags CXXFLAGS=$flags LDFLAGS="-L$BR/target/usr/lib"
export PATH=$BR/host/bin:$PATH PKG_CONFIG=$BR/host/bin/pkg-config
# Without flags in it: Surge's classes are renamed by flags, and a file with flags wins.
export CMAKE_TOOLCHAIN_FILE=$CARDINAL/kanso-toolchain.cmake
SYSROOT=$BR/host/x86_64-buildroot-linux-gnu/sysroot
cat > "$CMAKE_TOOLCHAIN_FILE" <<EOF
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

# Only what Kanso has for sure. Without the external plug-ins the Carla parts are just the
# audio file player's.
sndlibs=
for each in sndfile vorbisenc vorbis FLAC opus ogg; do
	sndlibs="$sndlibs $SND/lib/lib$each.a"
done
build() {
	make -C "$CARDINAL/$1" -j"$JOBS" HAIKU=true CROSS_COMPILING=true HAVE_FFTW3F=false \
		HAVE_ALSA=false HAVE_SDL2=false HAVE_LIBMAGIC=false HAVE_LIBLO=false HAVE_X11=false \
		HAVE_FFMPEG=false HAVE_FLUIDSYNTH=false EXTERNAL_PLUGINS=false \
		CARLA_BACKEND_NAMESPACE=Cardinal \
		HAVE_SNDFILE=true SNDFILE_FLAGS="-I$SND/include" SNDFILE_LIBS="$sndlibs" \
		CC="${CROSS}gcc" CXX="${CROSS}g++" AR="${CROSS}gcc-ar" "${@:2}"
}

build . deps
build . dgl
case " $* " in *" CardinalMini "*) build plugins plugins-mini.a ;; esac
case " $* " in *" CardinalSynth "*|*" CardinalFX "*) build . carla; build plugins plugins.a ;; esac
build src rack.a
# Links to the panels, presets and samples of the modules, in the folder of each plug-in.
build plugins resources
for each in "$@"; do
	build "src/$each" vst3
	"${CROSS}readelf" -d "$CARDINAL/bin/$each.vst3/Contents/x86_64-linux/$each.so" | grep NEEDED
done
