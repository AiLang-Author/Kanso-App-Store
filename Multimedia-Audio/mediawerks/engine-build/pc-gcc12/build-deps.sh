#!/bin/sh
# Isolated Ardour library stack. Installs only under
# /data/sandboxes/ardour/prefix. System /usr is not written.
set -eu

ROOT=/data/sandboxes/ardour
PREFIX=$ROOT/prefix
WORK=$ROOT/work
SRC=$WORK/src
BUILD=$WORK/build
MESON=$SRC/meson-1.5.1/meson.py
JOBS=2

export PATH="$PREFIX/bin:$PATH"
export PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"
export CPPFLAGS="-I$PREFIX/include"
KANSO_LIB=/var/tmp/kanso-build/kanso-lib
KANSO_SO=/var/tmp/kanso-build/src/kanso/libs/libkanso
export LDFLAGS="-L$PREFIX/lib -Wl,-rpath-link,$PREFIX/lib -Wl,-rpath,$PREFIX/lib -Wl,-rpath-link,$KANSO_LIB -Wl,-rpath-link,$KANSO_SO"
export CMAKE_PREFIX_PATH="$PREFIX"
export PKG_CONFIG="pkg-config"
# This Python has no zlib extension and no xml package. Meson imports both.
export PYTHONPATH="$WORK/py${PYTHONPATH:+:$PYTHONPATH}"

log() {
	printf 'kanso ardour: %s\n' "$*"
}

fetch() {
	url=$1
	name=$(basename "$url")
	dest=$SRC/$name
	if [ -f "$dest" ]; then
		return 0
	fi
	log "fetch $name"
	curl -fL --retry 3 --retry-delay 2 -o "$dest.part" "$url"
	mv "$dest.part" "$dest"
}

extract() {
	archive=$1
	top=$2
	if [ -d "$SRC/$top" ]; then
		return 0
	fi
	log "extract $top"
	rm -rf "$SRC/tmp-extract"
	mkdir -p "$SRC/tmp-extract"
	# BusyBox tar rejects -z/-j and tarballs with an empty magic field.
	python3 - "$archive" "$SRC/tmp-extract" << 'PY'
import subprocess, sys, tarfile
archive, dest = sys.argv[1], sys.argv[2]
if archive.endswith((".tar.xz", ".txz")):
    cmd = ["xz", "-dc", archive]
elif archive.endswith(".tar.bz2"):
    cmd = ["bunzip2", "-dc", archive]
elif archive.endswith((".tar.gz", ".tgz")):
    cmd = ["gzip", "-dc", archive]
else:
    sys.stderr.write("unknown archive %s\n" % archive)
    sys.exit(1)
proc = subprocess.Popen(cmd, stdout=subprocess.PIPE)
tf = tarfile.open(fileobj=proc.stdout, mode="r|")
tf.extractall(dest)
rc = proc.wait()
if rc != 0:
    sys.exit(rc)
PY
	found=
	for d in "$SRC/tmp-extract"/*; do
		base=$(basename "$d")
		case "$base" in
			PaxHeaders*|@PaxHeader*) continue ;;
		esac
		if [ -d "$d" ]; then
			if [ -n "$found" ]; then
				echo "extract produced more than one directory for $archive" >&2
				ls -la "$SRC/tmp-extract" >&2
				exit 1
			fi
			found=$d
		fi
	done
	if [ -z "$found" ]; then
		echo "extract produced no directory for $archive" >&2
		exit 1
	fi
	mv "$found" "$SRC/$top"
}

stamp_done() {
	[ -f "$BUILD/$1.stamp" ]
}

mark() {
	mkdir -p "$BUILD"
	touch "$BUILD/$1.stamp"
}

meson_build() {
	name=$1
	shift
	if stamp_done "$name"; then
		log "skip $name"
		return 0
	fi
	log "build $name"
	rm -rf "$BUILD/$name"
	python3 "$MESON" setup "$BUILD/$name" "$SRC/$name" \
		--prefix="$PREFIX" --libdir=lib --buildtype=release \
		--default-library=shared \
		--native-file="$WORK/native.ini" "$@"
	python3 "$MESON" compile -C "$BUILD/$name" -j"$JOBS"
	python3 "$MESON" install -C "$BUILD/$name"
	mark "$name"
}

cmake_build() {
	name=$1
	shift
	if stamp_done "$name"; then
		log "skip $name"
		return 0
	fi
	log "build $name"
	rm -rf "$BUILD/$name"
	cmake -S "$SRC/$name" -B "$BUILD/$name" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" \
		-DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_INSTALL_RPATH="$PREFIX/lib" \
		-DBUILD_SHARED_LIBS=ON \
		"$@"
	ninja -C "$BUILD/$name" -j"$JOBS"
	ninja -C "$BUILD/$name" install
	mark "$name"
}

autotools_build() {
	name=$1
	shift
	if stamp_done "$name"; then
		log "skip $name"
		return 0
	fi
	log "build $name"
	rm -rf "$BUILD/$name"
	mkdir -p "$BUILD/$name"
	( cd "$BUILD/$name" && "$SRC/$name/configure" --prefix="$PREFIX" "$@" )
	make -C "$BUILD/$name" -j"$JOBS"
	make -C "$BUILD/$name" install
	mark "$name"
}

mkdir -p "$SRC" "$BUILD" "$PREFIX/lib/pkgconfig"

log "fetch sources"
fetch https://github.com/mesonbuild/meson/releases/download/1.5.1/meson-1.5.1.tar.gz
fetch https://download.gnome.org/sources/glib/2.80/glib-2.80.5.tar.xz
fetch https://www.cairographics.org/releases/pixman-0.43.4.tar.gz
fetch https://www.cairographics.org/releases/cairo-1.18.2.tar.xz
fetch https://github.com/fribidi/fribidi/releases/download/v1.0.16/fribidi-1.0.16.tar.xz
fetch https://github.com/harfbuzz/harfbuzz/releases/download/10.1.0/harfbuzz-10.1.0.tar.xz
fetch https://download.gnome.org/sources/pango/1.54/pango-1.54.0.tar.xz
fetch https://download.gnome.org/sources/gdk-pixbuf/2.42/gdk-pixbuf-2.42.12.tar.xz
fetch https://github.com/xiph/ogg/releases/download/v1.3.5/libogg-1.3.5.tar.xz
fetch https://github.com/xiph/vorbis/releases/download/v1.3.7/libvorbis-1.3.7.tar.xz
fetch https://github.com/xiph/flac/releases/download/1.4.3/flac-1.4.3.tar.xz
fetch https://github.com/xiph/opus/releases/download/v1.5.2/opus-1.5.2.tar.gz
fetch https://github.com/libsndfile/libsndfile/releases/download/1.2.2/libsndfile-1.2.2.tar.xz
fetch https://github.com/libsndfile/libsamplerate/releases/download/0.2.2/libsamplerate-0.2.2.tar.xz
fetch https://www.fftw.org/fftw-3.3.10.tar.gz
fetch https://download.gnome.org/sources/libxml2/2.13/libxml2-2.13.5.tar.xz
fetch https://github.com/libarchive/libarchive/releases/download/v3.7.7/libarchive-3.7.7.tar.xz
fetch https://github.com/radarsat1/liblo/releases/download/0.32/liblo-0.32.tar.gz
fetch https://github.com/taglib/taglib/releases/download/v2.0.2/taglib-2.0.2.tar.gz
fetch https://breakfastquay.com/files/releases/rubberband-3.3.0.tar.bz2
fetch https://github.com/vamp-plugins/vamp-plugin-sdk/releases/download/vamp-plugin-sdk-v2.10/vamp-plugin-sdk-2.10.0.tar.gz
fetch https://download.drobilla.net/zix-0.6.2.tar.xz
fetch https://gitlab.com/lv2/lv2/-/archive/v1.18.10/lv2-v1.18.10.tar.gz
fetch https://download.drobilla.net/serd-0.32.4.tar.xz
fetch https://download.drobilla.net/sord-0.16.18.tar.xz
fetch https://download.drobilla.net/sratom-0.6.18.tar.xz
fetch https://download.drobilla.net/lilv-0.24.26.tar.xz
fetch https://download.drobilla.net/suil-0.10.22.tar.xz

log "extract"
extract "$SRC/meson-1.5.1.tar.gz" meson-1.5.1
extract "$SRC/glib-2.80.5.tar.xz" glib-2.80.5
extract "$SRC/pixman-0.43.4.tar.gz" pixman-0.43.4
extract "$SRC/cairo-1.18.2.tar.xz" cairo-1.18.2
extract "$SRC/fribidi-1.0.16.tar.xz" fribidi-1.0.16
extract "$SRC/harfbuzz-10.1.0.tar.xz" harfbuzz-10.1.0
extract "$SRC/pango-1.54.0.tar.xz" pango-1.54.0
extract "$SRC/gdk-pixbuf-2.42.12.tar.xz" gdk-pixbuf-2.42.12
extract "$SRC/libogg-1.3.5.tar.xz" libogg-1.3.5
extract "$SRC/libvorbis-1.3.7.tar.xz" libvorbis-1.3.7
extract "$SRC/flac-1.4.3.tar.xz" flac-1.4.3
extract "$SRC/opus-1.5.2.tar.gz" opus-1.5.2
extract "$SRC/libsndfile-1.2.2.tar.xz" libsndfile-1.2.2
extract "$SRC/libsamplerate-0.2.2.tar.xz" libsamplerate-0.2.2
extract "$SRC/fftw-3.3.10.tar.gz" fftw-3.3.10
extract "$SRC/libxml2-2.13.5.tar.xz" libxml2-2.13.5
extract "$SRC/libarchive-3.7.7.tar.xz" libarchive-3.7.7
extract "$SRC/liblo-0.32.tar.gz" liblo-0.32
extract "$SRC/taglib-2.0.2.tar.gz" taglib-2.0.2
if [ ! -f "$SRC/utfcpp-4.0.6.tar.gz" ]; then
	log "fetch utfcpp-4.0.6.tar.gz"
	curl -fL --retry 3 --retry-delay 2 -o "$SRC/utfcpp-4.0.6.tar.gz.part" \
		https://github.com/nemtrif/utfcpp/archive/refs/tags/v4.0.6.tar.gz
	mv "$SRC/utfcpp-4.0.6.tar.gz.part" "$SRC/utfcpp-4.0.6.tar.gz"
fi
extract "$SRC/utfcpp-4.0.6.tar.gz" utfcpp-4.0.6
extract "$SRC/rubberband-3.3.0.tar.bz2" rubberband-3.3.0
extract "$SRC/vamp-plugin-sdk-2.10.0.tar.gz" vamp-plugin-sdk-2.10.0
extract "$SRC/zix-0.6.2.tar.xz" zix-0.6.2
extract "$SRC/lv2-v1.18.10.tar.gz" lv2-1.18.10
extract "$SRC/serd-0.32.4.tar.xz" serd-0.32.4
extract "$SRC/sord-0.16.18.tar.xz" sord-0.16.18
extract "$SRC/sratom-0.6.18.tar.xz" sratom-0.6.18
extract "$SRC/lilv-0.24.26.tar.xz" lilv-0.24.26
extract "$SRC/suil-0.10.22.tar.xz" suil-0.10.22

# Directory names used by the builders. Symlink when the tarball top-level
# differs, after the first extract shows the real name. The extract step
# renames to the expected top.

meson_build glib-2.80.5 \
	-Dtests=false \
	-Dinstalled_tests=false \
	-Dintrospection=disabled \
	-Dnls=disabled \
	-Dman-pages=disabled \
	-Dlibmount=disabled \
	-Dselinux=disabled \
	-Dxattr=false \
	-Dsysprof=disabled \
	-Dglib_debug=disabled

meson_build pixman-0.43.4 \
	-Dtests=disabled \
	-Ddemos=disabled \
	-Dgtk=disabled

# Once the shim exists, the later xlib rebuild is the cairo that gets installed.
if ! stamp_done libx11-shim; then
meson_build cairo-1.18.2 \
	-Dtests=disabled \
	-Dgtk_doc=false \
	-Dsymbol-lookup=disabled \
	-Dxlib=disabled \
	-Dxcb=disabled \
	-Dquartz=disabled \
	-Dpng=enabled \
	-Dfontconfig=enabled \
	-Dfreetype=enabled \
	-Dglib=enabled
fi

meson_build fribidi-1.0.16 \
	-Ddocs=false \
	-Dtests=false \
	-Dbin=false

meson_build harfbuzz-10.1.0 \
	-Dtests=disabled \
	-Ddocs=disabled \
	-Dintrospection=disabled \
	-Dglib=enabled \
	-Dfreetype=enabled \
	-Dcairo=enabled \
	-Dicu=disabled

meson_build pango-1.54.0 \
	-Dintrospection=disabled \
	-Dgtk_doc=false \
	-Dfontconfig=enabled \
	-Dlibthai=disabled \
	-Dxft=disabled

meson_build gdk-pixbuf-2.42.12 \
	-Dintrospection=disabled \
	-Dman=false \
	-Dtests=false \
	-Dinstalled_tests=false \
	-Dpng=enabled \
	-Dtiff=disabled \
	-Dgif=disabled \
	-Djpeg=enabled \
	-Dothers=enabled \
	-Dgio_sniffing=false

cmake_build libogg-1.3.5 \
	-DINSTALL_DOCS=OFF \
	-DBUILD_TESTING=OFF

cmake_build libvorbis-1.3.7 \
	-DBUILD_TESTING=OFF

cmake_build flac-1.4.3 \
	-DBUILD_CXXLIBS=OFF \
	-DBUILD_PROGRAMS=OFF \
	-DBUILD_EXAMPLES=OFF \
	-DBUILD_TESTING=OFF \
	-DBUILD_DOCS=OFF \
	-DWITH_OGG=ON \
	-DINSTALL_MANPAGES=OFF

cmake_build opus-1.5.2 \
	-DOPUS_BUILD_SHARED_LIBRARY=ON \
	-DOPUS_BUILD_TESTING=OFF \
	-DOPUS_BUILD_PROGRAMS=OFF \
	-DOPUS_DRED=OFF \
	-DOPUS_OSCE=OFF

cmake_build libsndfile-1.2.2 \
	-DBUILD_PROGRAMS=OFF \
	-DBUILD_EXAMPLES=OFF \
	-DBUILD_TESTING=OFF \
	-DENABLE_EXTERNAL_LIBS=ON \
	-DENABLE_MPEG=OFF \
	-DINSTALL_MANPAGES=OFF

cmake_build libsamplerate-0.2.2 \
	-DLIBSAMPLERATE_EXAMPLES=OFF \
	-DLIBSAMPLERATE_TESTS=OFF \
	-DBUILD_TESTING=OFF

if ! stamp_done fftw-double; then
	log "build fftw-double"
	rm -rf "$BUILD/fftw-double"
	mkdir -p "$BUILD/fftw-double"
	( cd "$BUILD/fftw-double" && "$SRC/fftw-3.3.10/configure" \
		--prefix="$PREFIX" --enable-shared --disable-static --enable-sse2 )
	make -C "$BUILD/fftw-double" -j"$JOBS"
	make -C "$BUILD/fftw-double" install
	mark fftw-double
fi

# Ardour appends -lfftw3f_threads when fftw3f >= 3.3.5 is found.
if [ ! -e "$PREFIX/lib/libfftw3f_threads.so" ]; then
	rm -f "$BUILD/fftw-float.stamp"
	rm -rf "$BUILD/fftw-float"
fi

if ! stamp_done fftw-float; then
	log "build fftw-float"
	rm -rf "$BUILD/fftw-float"
	mkdir -p "$BUILD/fftw-float"
	( cd "$BUILD/fftw-float" && "$SRC/fftw-3.3.10/configure" \
		--prefix="$PREFIX" --enable-shared --disable-static \
		--enable-float --enable-sse2 --enable-threads )
	make -C "$BUILD/fftw-float" -j"$JOBS"
	make -C "$BUILD/fftw-float" install
	mark fftw-float
fi

cmake_build libxml2-2.13.5 \
	-DLIBXML2_WITH_PYTHON=OFF \
	-DLIBXML2_WITH_LZMA=OFF \
	-DLIBXML2_WITH_ZLIB=ON \
	-DLIBXML2_WITH_ICONV=ON \
	-DLIBXML2_WITH_PROGRAMS=OFF \
	-DLIBXML2_WITH_TESTS=OFF

cmake_build libarchive-3.7.7 \
	-DENABLE_TEST=OFF \
	-DENABLE_CAT=OFF \
	-DENABLE_CPIO=OFF \
	-DENABLE_TAR=OFF \
	-DENABLE_OPENSSL=OFF \
	-DENABLE_LIBB2=OFF \
	-DENABLE_LZMA=OFF \
	-DENABLE_BZip2=OFF \
	-DENABLE_ZLIB=ON \
	-DENABLE_ZSTD=ON \
	-DENABLE_LZ4=OFF \
	-DENABLE_LIBXML2=OFF \
	-DENABLE_EXPAT=OFF \
	-DENABLE_PCREPOSIX=OFF \
	-DENABLE_PCRE2POSIX=OFF

autotools_build liblo-0.32 \
	--disable-static --enable-shared \
	--disable-tests --disable-examples \
	--disable-tools --disable-network-tests

if ! stamp_done utfcpp-4.0.6; then
	log "install utfcpp"
	mkdir -p "$PREFIX/include/utf8cpp"
	cp -a "$SRC/utfcpp-4.0.6/source/utf8.h" "$PREFIX/include/utf8cpp/utf8.h"
	cp -a "$SRC/utfcpp-4.0.6/source/utf8" "$PREFIX/include/utf8cpp/"
	mark utfcpp-4.0.6
fi

cmake_build taglib-2.0.2 \
	-DBUILD_TESTING=OFF \
	-DBUILD_EXAMPLES=OFF \
	-DBUILD_BINDINGS=OFF

meson_build rubberband-3.3.0 \
	-Dfft=fftw \
	-Dresampler=libsamplerate \
	-Dtests=disabled \
	-Djni=disabled \
	-Dcmdline=disabled \
	-Dladspa=disabled \
	-Dlv2=disabled \
	-Dvamp=disabled

if ! stamp_done vamp-plugin-sdk-2.10.0; then
	log "build vamp-plugin-sdk"
	( cd "$SRC/vamp-plugin-sdk-2.10.0" && ./configure --prefix="$PREFIX" )
	make -C "$SRC/vamp-plugin-sdk-2.10.0" -j"$JOBS"
	make -C "$SRC/vamp-plugin-sdk-2.10.0" install
	mark vamp-plugin-sdk-2.10.0
fi

meson_build serd-0.32.4 \
	-Ddocs=disabled \
	-Dtests=disabled \
	-Dtools=disabled \
	-Dman=disabled

meson_build zix-0.6.2 \
	-Ddocs=disabled \
	-Dtests=disabled \
	-Dtests_cpp=disabled \
	-Dbenchmarks=disabled \
	-Dhtml=disabled \
	-Dsinglehtml=disabled

meson_build sord-0.16.18 \
	-Ddocs=disabled \
	-Dtests=disabled \
	-Dtools=disabled \
	-Dman=disabled

meson_build lv2-1.18.10 \
	-Ddocs=disabled \
	-Dtests=disabled \
	-Dplugins=disabled

meson_build sratom-0.6.18 \
	-Ddocs=disabled \
	-Dtests=disabled

meson_build lilv-0.24.26 \
	-Ddocs=disabled \
	-Dtests=disabled \
	-Dtools=disabled

meson_build suil-0.10.22 \
	-Ddocs=disabled \
	-Dgtk2=disabled \
	-Dgtk3=disabled \
	-Dqt5=disabled \
	-Dqt6=disabled \
	-Dx11=disabled

# System libraries that have no .pc of their own. Ardour's configure
# looks these up through pkg-config, and PKG_CONFIG_LIBDIR is the prefix.
cat > "$PREFIX/lib/pkgconfig/libcurl.pc" << 'EOF'
prefix=/usr
exec_prefix=${prefix}
libdir=${prefix}/lib
includedir=${prefix}/include

Name: libcurl
Description: Library to transfer files with the HTTP, FTP, and other protocols
Version: 8.6.0
Libs: -L${libdir} -lcurl
Cflags: -I${includedir}
EOF
cat > "$PREFIX/lib/pkgconfig/alsa.pc" << 'EOF'
prefix=/usr
exec_prefix=${prefix}
libdir=${prefix}/lib
includedir=${prefix}/include

Name: alsa
Description: Advanced Linux Sound Architecture
Version: 1.2.11
Libs: -L${libdir} -lasound
Cflags: -I${includedir}
EOF

if ! stamp_done boost-1.86.0; then
	log "build boost-1.86.0"
	fetch https://archives.boost.io/release/1.86.0/source/boost_1_86_0.tar.gz
	extract "$SRC/boost_1_86_0.tar.gz" boost_1_86_0
	(
		cd "$SRC/boost_1_86_0"
		./bootstrap.sh --prefix="$PREFIX" \
			--with-libraries=filesystem,system,thread,date_time,atomic,chrono
		./b2 -j"$JOBS" --prefix="$PREFIX" \
			link=shared runtime-link=shared threading=multi variant=release \
			linkflags="-Wl,-rpath,$PREFIX/lib" install
	)
	mark boost-1.86.0
fi

extract "$SRC/libsigc++-2.12.1.tar.xz" libsigc++-2.12.1
extract "$SRC/glibmm-2.66.8.tar.xz" glibmm-2.66.8

meson_build libsigc++-2.12.1 \
	-Dmaintainer-mode=false \
	-Dbuild-documentation=false \
	-Dbuild-examples=false \
	-Dbuild-tests=false \
	-Dvalidation=false

meson_build glibmm-2.66.8 \
	-Dmaintainer-mode=false \
	-Dbuild-documentation=false \
	-Dbuild-examples=false

extract "$SRC/aubio-0.4.9.tar.bz2" aubio-0.4.9
extract "$SRC/cairomm-1.14.5.tar.xz" cairomm-1.14.5
extract "$SRC/pangomm-2.46.4.tar.xz" pangomm-2.46.4

if ! stamp_done aubio-0.4.9; then
	log "build aubio-0.4.9"
	# This waf still passes open mode rU, which Python 3.11 rejects.
	python3 - "$SRC/aubio-0.4.9/waflib/Utils.py" << 'PY'
import sys
path = sys.argv[1]
text = open(path).read()
needle = "\tm=m.replace('U','')\n"
for name in ("def readf(fname,m='r',encoding='latin-1'):\n",
             "def writef(fname,data,m='w',encoding='latin-1'):\n"):
    if name + needle not in text:
        text = text.replace(name, name + needle, 1)
open(path, "w").write(text)
PY
	(
		cd "$SRC/aubio-0.4.9"
		rm -rf build
		python3 waf configure \
			--prefix="$PREFIX" \
			--libdir="$PREFIX/lib" \
			--enable-fftw3f \
			--enable-sndfile \
			--disable-jack \
			--disable-avcodec \
			--disable-docs \
			--disable-tests \
			--disable-examples
		python3 waf build -j"$JOBS"
		python3 waf install
	)
	mark aubio-0.4.9
fi

if ! stamp_done libx11-shim; then
	log "install libX11 shim and extension stubs"
	sh "$WORK/install-x11-shim.sh"
	mark libx11-shim
fi

# YDK calls cairo_xlib_surface_create. The first cairo build had no Xlib.
if ! stamp_done cairo-1.18.2-xlib; then
	log "rebuild cairo with xlib"
	rm -f "$BUILD/cairo-1.18.2.stamp"
	rm -rf "$BUILD/cairo-1.18.2"
fi
meson_build cairo-1.18.2 \
	-Dtests=disabled \
	-Dgtk_doc=false \
	-Dsymbol-lookup=disabled \
	-Dxlib=enabled \
	-Dxcb=disabled \
	-Dxlib-xcb=disabled \
	-Dquartz=disabled \
	-Dpng=enabled \
	-Dfontconfig=enabled \
	-Dfreetype=enabled \
	-Dglib=enabled
mark cairo-1.18.2-xlib

meson_build cairomm-1.14.5 \
	-Dmaintainer-mode=false \
	-Dbuild-documentation=false \
	-Dbuild-examples=false \
	-Dbuild-tests=false

meson_build pangomm-2.46.4 \
	-Dmaintainer-mode=false \
	-Dbuild-documentation=false

if ! stamp_done ardour-9.11; then
	log "build ardour-9.11"
	if [ ! -f "$SRC/Ardour-9.11.0.tar.bz2" ]; then
		log "fetch Ardour-9.11.0.tar.bz2"
		curl -fL --retry 3 --retry-delay 2 \
			-o "$SRC/Ardour-9.11.0.tar.bz2.part" \
			https://community.ardour.org/src/Ardour-9.11.0.tar.bz2
		mv "$SRC/Ardour-9.11.0.tar.bz2.part" "$SRC/Ardour-9.11.0.tar.bz2"
	fi
	extract "$SRC/Ardour-9.11.0.tar.bz2" ardour-9.11
	(
		cd "$SRC/ardour-9.11"
		# A finished configure leaves HAVE_AUBIO in the cache. Optional
		# misses also write "The configuration failed" into config.log,
		# so that phrase is not a reason to wipe the tree.
		if [ -f build/c4che/_cache.py ] && grep -q HAVE_AUBIO build/c4che/_cache.py; then
			log "ardour already configured, resuming build"
		else
			rm -rf build
			python3 waf configure \
				--prefix="$PREFIX" \
				--libdir="$PREFIX/lib" \
				--with-backends=alsa \
				--cxx17 \
				--no-phone-home \
				--noconfirm \
				--no-lrdf \
				--boost-include="$PREFIX/include"
		fi
		python3 waf build -j"$JOBS"
		python3 waf install
	)
	mark ardour-9.11
fi

log "done"
pkg-config --list-all | sort
