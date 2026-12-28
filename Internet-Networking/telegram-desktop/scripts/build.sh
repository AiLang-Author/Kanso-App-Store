#!/bin/bash
# Build Telegram Desktop's Linux dependencies on the Kanso PC.
# Everything it needs that Kanso OS lacks is built here, with GCC 13.
# SSE2 only. SSE3 and everything above it stay off.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -euo pipefail
set -o errtrace

ROOT=$KANSO_PORT_WORK/telegram
PREFIX=$ROOT/prefix
SRC=$ROOT/src
STAMP=$ROOT/stamps
QT=$ROOT/qt
QTX=$ROOT/qt-extra
# Build time only: libraries the Qt tools need, and the qsb shader compiler
# with libQt6ShaderTools. Neither is packed.
HOSTLIBS=$ROOT/host-libs
QSB=$ROOT/qsb
JOBS=${JOBS:-4}
STAGE=preflight

export CFLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"
export CXXFLAGS="$CFLAGS"
export CC=gcc CXX=g++
export PATH="$PREFIX/bin:$PATH"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig:$PREFIX/share/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export CMAKE_PREFIX_PATH="$PREFIX"
export LD_LIBRARY_PATH="$PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

mkdir -p "$PREFIX/lib/pkgconfig" "$PREFIX/include" "$PREFIX/bin" "$SRC" "$STAMP" "$QT" "$QTX" "$HOSTLIBS"
trap 'echo "FAILED: ${STAGE} line ${LINENO}"; exit 1' ERR

fetch() {
	local url="$1" out="$2"
	if [ -f "$out" ]; then
		return
	fi
	echo "fetch $url"
	curl -L --fail --retry 3 -o "$out.partial" "$url"
	mv "$out.partial" "$out"
}

# check <sha256> <file>
check() { echo "$1  $2" | sha256sum -c; }

extract() {
	local arc="$1" dest="$2" tmp
	mkdir -p "$dest"
	tmp="$SRC/.extract.tar"
	# BusyBox tar rejects this GNU tar. gzip/xz decompress, Python unpacks.
	case "$arc" in
		*.tar.xz) xz -dc "$arc" > "$tmp" ;;
		*.tar.gz|*.tgz) gzip -dc "$arc" > "$tmp" ;;
		*) echo "unknown archive $arc"; exit 1 ;;
	esac
	python3 - "$tmp" "$dest" << 'PY'
import sys, tarfile
tarfile.open(sys.argv[1], "r:").extractall(sys.argv[2])
PY
	rm -f "$tmp"
}

stage_done() { [ -f "$STAMP/$1" ]; }
mark() { touch "$STAMP/$1"; echo "=== DONE $1 $(date) ==="; }

echo "=== START $(date) disk $(df -h / | awk 'NR==2{print $4}') free ==="

STAGE=openssl-pc
if ! stage_done openssl-pc; then
	cat > "$PREFIX/lib/pkgconfig/openssl.pc" << 'EOF'
prefix=/usr
exec_prefix=${prefix}
libdir=${prefix}/lib
includedir=${prefix}/include
Name: OpenSSL
Description: OpenSSL library
Version: 3.2.1
Libs: -L${libdir} -lssl -lcrypto
Cflags: -I${includedir}
EOF
	cp "$PREFIX/lib/pkgconfig/openssl.pc" "$PREFIX/lib/pkgconfig/libssl.pc"
	mark openssl-pc
fi

STAGE=gperf
if ! stage_done gperf; then
	fetch https://ftp.gnu.org/gnu/gperf/gperf-3.1.tar.gz "$SRC/gperf-3.1.tar.gz"
	rm -rf "$SRC/gperf-3.1"
	extract "$SRC/gperf-3.1.tar.gz" "$SRC"
	(
		cd "$SRC/gperf-3.1"
		./configure --prefix="$PREFIX"
		make -j"$JOBS"
		make install
	)
	mark gperf
fi

STAGE=ada
if ! stage_done ada; then
	fetch https://github.com/ada-url/ada/archive/refs/tags/v2.9.2.tar.gz "$SRC/ada-2.9.2.tar.gz"
	rm -rf "$SRC/ada-2.9.2" "$SRC/ada-build"
	extract "$SRC/ada-2.9.2.tar.gz" "$SRC"
	# The singleheader zip needs Python's zlib module, which this interpreter lacks.
	# The installed library does not need that archive.
	sed -i 's/add_subdirectory(singleheader)/# add_subdirectory(singleheader)/' "$SRC/ada-2.9.2/CMakeLists.txt"
	cmake -S "$SRC/ada-2.9.2" -B "$SRC/ada-build" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" \
		-DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_C_FLAGS="$CFLAGS" \
		-DCMAKE_CXX_FLAGS="$CXXFLAGS" \
		-DBUILD_TESTING=OFF \
		-DADA_TESTING=OFF \
		-DADA_BENCHMARKS=OFF \
		-DADA_TOOLS=OFF \
		-DBUILD_SHARED_LIBS=ON
	ninja -C "$SRC/ada-build" -j"$JOBS"
	ninja -C "$SRC/ada-build" install
	mark ada
fi

STAGE=xxhash
if ! stage_done xxhash; then
	fetch https://github.com/Cyan4973/xxHash/archive/refs/tags/v0.8.2.tar.gz "$SRC/xxhash-0.8.2.tar.gz"
	rm -rf "$SRC/xxHash-0.8.2"
	extract "$SRC/xxhash-0.8.2.tar.gz" "$SRC"
	make -C "$SRC/xxHash-0.8.2" -j"$JOBS"
	make -C "$SRC/xxHash-0.8.2" install PREFIX="$PREFIX"
	mark xxhash
fi

STAGE=minizip
if ! stage_done minizip; then
	fetch https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz "$SRC/zlib-1.3.1.tar.gz"
	rm -rf "$SRC/zlib-1.3.1"
	extract "$SRC/zlib-1.3.1.tar.gz" "$SRC"
	mz="$SRC/zlib-1.3.1/contrib/minizip"
	gcc $CFLAGS -D_FILE_OFFSET_BITS=64 -I"$SRC/zlib-1.3.1" -shared \
		-o "$PREFIX/lib/libminizip.so.1" \
		"$mz/ioapi.c" "$mz/unzip.c" "$mz/zip.c" -lz
	ln -sfn libminizip.so.1 "$PREFIX/lib/libminizip.so"
	mkdir -p "$PREFIX/include/minizip"
	cp "$mz/ioapi.h" "$mz/unzip.h" "$mz/zip.h" "$PREFIX/include/minizip/"
	cat > "$PREFIX/lib/pkgconfig/minizip.pc" << EOF
prefix=$PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: minizip
Description: Minizip
Version: 1.3.1
Libs: -L\${libdir} -lminizip
Cflags: -I\${includedir}
Requires: zlib
EOF
	mark minizip
fi

STAGE=rnnoise
if ! stage_done rnnoise; then
	fetch https://github.com/xiph/rnnoise/archive/1cbdbcf1283499bbb2230a6b0f126eb9b236defd.tar.gz "$SRC/rnnoise.tar.gz"
	rm -rf "$SRC/rnnoise-1cbdbcf1283499bbb2230a6b0f126eb9b236defd"
	extract "$SRC/rnnoise.tar.gz" "$SRC"
	rn="$SRC/rnnoise-1cbdbcf1283499bbb2230a6b0f126eb9b236defd"
	mapfile -t rnsrcs < <(find "$rn/src" -name '*.c' ! -name '*demo*' ! -name '*example*')
	gcc $CFLAGS -I"$rn/include" -I"$rn/src" -shared -o "$PREFIX/lib/librnnoise.so.0" "${rnsrcs[@]}" -lm
	ln -sfn librnnoise.so.0 "$PREFIX/lib/librnnoise.so"
	cp "$rn/include/rnnoise.h" "$PREFIX/include/"
	cat > "$PREFIX/lib/pkgconfig/rnnoise.pc" << EOF
prefix=$PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: rnnoise
Description: RNNoise
Version: 0.4.1
Libs: -L\${libdir} -lrnnoise -lm
Cflags: -I\${includedir}
EOF
	mark rnnoise
fi

STAGE=host-tools
if ! stage_done host-tools; then
	# BusyBox diff has no --version, and libvpx refuses to configure without it.
	cat > "$PREFIX/bin/diff" << 'EOF'
#!/bin/sh
if [ "$1" = "--version" ]; then
	echo "diff (GNU diffutils) 3.8"
	exit 0
fi
exec /usr/bin/diff "$@"
EOF
	chmod +x "$PREFIX/bin/diff"
	if ! perl --version >/dev/null 2>&1; then
		fetch https://www.cpan.org/src/5.0/perl-5.38.2.tar.gz "$SRC/perl-5.38.2.tar.gz"
		rm -rf "$SRC/perl-5.38.2"
		extract "$SRC/perl-5.38.2.tar.gz" "$SRC"
		(
			cd "$SRC/perl-5.38.2"
			./Configure -des \
				-Dprefix="$PREFIX" \
				-Dvendorprefix="$PREFIX" \
				-Duseshrplib \
				-Dcc=gcc \
				-Doptimize="$CFLAGS" \
				-Dinc_version_list=none \
				-Aldflags="-Wl,-rpath,$PREFIX/lib"
			make -j"$JOBS"
			make install
		)
	fi
	perl --version >/dev/null
	mark host-tools
fi

STAGE=libvpx
if ! stage_done libvpx; then
	fetch https://github.com/webmproject/libvpx/archive/refs/tags/v1.14.1.tar.gz "$SRC/libvpx-1.14.1.tar.gz"
	rm -rf "$SRC/libvpx-1.14.1"
	extract "$SRC/libvpx-1.14.1.tar.gz" "$SRC"
	(
		cd "$SRC/libvpx-1.14.1"
		./configure --prefix="$PREFIX" --target=generic-gnu --enable-pic \
			--disable-examples --disable-tools --disable-docs --disable-unit-tests \
			--enable-vp8 --enable-vp9 --as=auto
		make -j"$JOBS"
		make install
	)
	mark libvpx
fi

STAGE=openh264
if ! stage_done openh264; then
	fetch https://github.com/cisco/openh264/archive/refs/tags/v2.5.0.tar.gz "$SRC/openh264-2.5.0.tar.gz"
	rm -rf "$SRC/openh264-2.5.0"
	extract "$SRC/openh264-2.5.0.tar.gz" "$SRC"
	make -C "$SRC/openh264-2.5.0" -j"$JOBS" libraries \
		OS=linux ARCH=x86_64 USE_ASM=No PREFIX="$PREFIX" CFLAGS="$CFLAGS"
	make -C "$SRC/openh264-2.5.0" install-shared \
		OS=linux ARCH=x86_64 USE_ASM=No PREFIX="$PREFIX"
	mark openh264
fi

STAGE=openal
if ! stage_done openal; then
	fetch https://github.com/kcat/openal-soft/archive/refs/tags/1.23.1.tar.gz "$SRC/openal-soft-1.23.1.tar.gz"
	rm -rf "$SRC/openal-soft-1.23.1"
	extract "$SRC/openal-soft-1.23.1.tar.gz" "$SRC"
	cmake -S "$SRC/openal-soft-1.23.1" -B "$SRC/openal-build" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" \
		-DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_C_FLAGS="$CFLAGS" \
		-DCMAKE_CXX_FLAGS="$CXXFLAGS" \
		-DALSOFT_BACKEND_ALSA=ON \
		-DALSOFT_BACKEND_PULSEAUDIO=OFF \
		-DALSOFT_BACKEND_PIPEWIRE=OFF \
		-DALSOFT_EXAMPLES=OFF \
		-DALSOFT_UTILS=OFF \
		-DALSOFT_NO_CONFIG_UTIL=ON
	ninja -C "$SRC/openal-build" -j"$JOBS"
	ninja -C "$SRC/openal-build" install
	mark openal
fi

STAGE=boost-regex
if ! stage_done boost-regex; then
	fetch https://archives.boost.io/release/1.86.0/source/boost_1_86_0.tar.gz "$SRC/boost_1_86_0.tar.gz"
	if [ ! -d "$SRC/boost_1_86_0" ]; then
		extract "$SRC/boost_1_86_0.tar.gz" "$SRC"
	fi
	(
		cd "$SRC/boost_1_86_0"
		if [ ! -x ./b2 ]; then
			./bootstrap.sh --prefix="$PREFIX" --with-libraries=regex
		fi
		./b2 -j"$JOBS" variant=release link=shared runtime-link=shared threading=multi \
			cxxflags="$CXXFLAGS" cflags="$CFLAGS" install
	)
	mark boost-regex
fi

STAGE=opus
if ! stage_done opus; then
	fetch https://github.com/xiph/opus/releases/download/v1.5.2/opus-1.5.2.tar.gz "$SRC/opus-1.5.2.tar.gz"
	rm -rf "$SRC/opus-1.5.2"
	check 65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1 "$SRC/opus-1.5.2.tar.gz"
	extract "$SRC/opus-1.5.2.tar.gz" "$SRC"
	(
		cd "$SRC/opus-1.5.2"
		./configure --prefix="$PREFIX" --disable-static --disable-doc \
			--disable-extra-programs --disable-intrinsics
		make -j"$JOBS"
		make install
	)
	mark opus
fi

STAGE=lz4
if ! stage_done lz4; then
	fetch https://github.com/lz4/lz4/releases/download/v1.9.4/lz4-1.9.4.tar.gz "$SRC/lz4-1.9.4.tar.gz"
	rm -rf "$SRC/lz4-1.9.4"
	check 0b0e3aa07c8c063ddf40b082bdf7e37a1562bda40a0ff5272957f3e987e0e54b "$SRC/lz4-1.9.4.tar.gz"
	extract "$SRC/lz4-1.9.4.tar.gz" "$SRC"
	make -C "$SRC/lz4-1.9.4/lib" -j"$JOBS" install PREFIX="$PREFIX"
	mark lz4
fi

STAGE=ffmpeg
if ! stage_done ffmpeg; then
	fetch https://ffmpeg.org/releases/ffmpeg-6.1.2.tar.xz "$SRC/ffmpeg-6.1.2.tar.xz"
	rm -rf "$SRC/ffmpeg-6.1.2"
	extract "$SRC/ffmpeg-6.1.2.tar.xz" "$SRC"
	(
		cd "$SRC/ffmpeg-6.1.2"
		./configure --prefix="$PREFIX" \
			--enable-shared --disable-static \
			--disable-programs --disable-doc \
			--disable-x86asm \
			--disable-sse3 --disable-ssse3 --disable-sse4 --disable-sse42 \
			--disable-avx --disable-avx2 --disable-xop --disable-fma4 --disable-avx512 \
			--disable-sdl2 --disable-xlib \
			--enable-libopus --enable-libvpx --enable-libopenh264 \
			--extra-cflags="$CFLAGS" --extra-cxxflags="$CXXFLAGS" \
			--extra-ldflags="-L$PREFIX/lib"
		make -j"$JOBS"
		make install
	)
	mark ffmpeg
fi

STAGE=meson
if ! stage_done meson; then
	fetch https://github.com/mesonbuild/meson/releases/download/1.4.0/meson-1.4.0.tar.gz "$SRC/meson-1.4.0.tar.gz"
	rm -rf "$SRC/meson-1.4.0"
	extract "$SRC/meson-1.4.0.tar.gz" "$SRC"
	mark meson
fi
MESON="python3 $SRC/meson-1.4.0/meson.py"

build_glib() {
	rm -rf "$SRC/glib-build"
	$MESON setup "$SRC/glib-build" "$SRC/glib-2.80.5" \
		--prefix="$PREFIX" --libdir=lib --buildtype=release \
		-Dtests=false -Dnls=disabled -Dselinux=disabled -Dlibmount=disabled \
		-Dman-pages=disabled -Ddocumentation=false -Dintrospection="$1"
	$MESON compile -C "$SRC/glib-build" -j "$JOBS"
	$MESON install -C "$SRC/glib-build"
}

# Telegram wants a newer GLib than Kanso OS has, and GLib's GIR files. The
# introspection tools need GLib, and the GIR files need the tools.
STAGE=glib
if ! stage_done glib; then
	fetch https://download.gnome.org/sources/glib/2.80/glib-2.80.5.tar.xz "$SRC/glib-2.80.5.tar.xz"
	rm -rf "$SRC/glib-2.80.5"
	check 9f23a9de803c695bbfde7e37d6626b18b9a83869689dd79019bf3ae66c3e6771 "$SRC/glib-2.80.5.tar.xz"
	extract "$SRC/glib-2.80.5.tar.xz" "$SRC"
	build_glib disabled
	mark glib
fi

STAGE=gobject-introspection
if ! stage_done gobject-introspection; then
	fetch https://download.gnome.org/sources/gobject-introspection/1.80/gobject-introspection-1.80.1.tar.xz "$SRC/gobject-introspection-1.80.1.tar.xz"
	rm -rf "$SRC/gobject-introspection-1.80.1" "$SRC/gi-build"
	extract "$SRC/gobject-introspection-1.80.1.tar.xz" "$SRC"
	# Tools only. The GLib stage after this one writes GLib's GIR files.
	python3 "$SRC/meson-1.4.0/meson.py" setup "$SRC/gi-build" "$SRC/gobject-introspection-1.80.1" \
		--prefix="$PREFIX" --libdir=lib \
		-Dgtk_doc=false \
		-Dcairo=disabled \
		-Ddoctool=disabled \
		-Dbuild_introspection_data=false \
		-Dpython=python3
	python3 "$SRC/meson-1.4.0/meson.py" compile -C "$SRC/gi-build" -j "$JOBS"
	python3 "$SRC/meson-1.4.0/meson.py" install -C "$SRC/gi-build"
	test -x "$PREFIX/bin/g-ir-scanner"
	mark gobject-introspection
fi

STAGE=glib-gir
if ! stage_done glib-gir; then
	build_glib enabled
	test -f "$PREFIX/share/gir-1.0/Gio-2.0.gir"
	mark glib-gir
fi

STAGE=tdlib
if ! stage_done tdlib; then
	fetch https://github.com/tdlib/td/archive/022d60202e446ad1287b9fb68e687c8a0760788b.tar.gz "$SRC/tdlib.tar.gz"
	rm -rf "$SRC/td-022d60202e446ad1287b9fb68e687c8a0760788b"
	extract "$SRC/tdlib.tar.gz" "$SRC"
	td="$SRC/td-022d60202e446ad1287b9fb68e687c8a0760788b"
	cmake -S "$td" -B "$SRC/td-e2e" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" \
		-DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_C_FLAGS="$CFLAGS" \
		-DCMAKE_CXX_FLAGS="$CXXFLAGS" \
		-DTD_INSTALL_STATIC_LIBRARIES=ON \
		-DTD_INSTALL_SHARED_LIBRARIES=OFF \
		-DTD_ENABLE_JNI=OFF \
		-DTD_ENABLE_DOTNET=OFF \
		-DTD_ENABLE_LTO=OFF \
		-DTD_E2E_ONLY=ON \
		-DBUILD_TESTING=OFF
	ninja -C "$SRC/td-e2e" -j"$JOBS"
	ninja -C "$SRC/td-e2e" install
	mark tdlib
fi

STAGE=tg_owt
if ! stage_done tg_owt; then
	if [ ! -d "$SRC/tg_owt/.git" ]; then
		rm -rf "$SRC/tg_owt"
		mkdir -p "$SRC/tg_owt"
		git -C "$SRC/tg_owt" init
		git -C "$SRC/tg_owt" remote add origin https://github.com/desktop-app/tg_owt.git
		git -C "$SRC/tg_owt" fetch --depth 1 origin 19d51d3c19632a63fdbe17c62f10332d978cb940
		git -C "$SRC/tg_owt" checkout FETCH_HEAD
	fi
	git -C "$SRC/tg_owt" submodule update --init --depth 1
	cmake -S "$SRC/tg_owt" -B "$SRC/tg_owt-build" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" \
		-DCMAKE_INSTALL_LIBDIR=lib \
		-DCMAKE_C_FLAGS="$CFLAGS" \
		-DCMAKE_CXX_FLAGS="$CXXFLAGS" \
		-DCMAKE_CXX_STANDARD=20 \
		-DBUILD_SHARED_LIBS=OFF \
		-DTG_OWT_PACKAGED_BUILD=ON \
		-DTG_OWT_BUILD_AUDIO_BACKENDS=OFF \
		-DTG_OWT_USE_PROTOBUF=FALSE \
		-DTG_OWT_USE_PIPEWIRE=FALSE \
		-DTG_OWT_USE_X11=FALSE
	ninja -C "$SRC/tg_owt-build" -j"$JOBS"
	ninja -C "$SRC/tg_owt-build" install
	mark tg_owt
fi

STAGE=bison
if ! stage_done bison; then
	if ! bison --version >/dev/null 2>&1; then
		fetch https://ftp.gnu.org/gnu/bison/bison-3.8.2.tar.gz "$SRC/bison-3.8.2.tar.gz"
		rm -rf "$SRC/bison-3.8.2"
		extract "$SRC/bison-3.8.2.tar.gz" "$SRC"
		(
			cd "$SRC/bison-3.8.2"
			./configure --prefix="$PREFIX" --disable-nls
			make -j"$JOBS"
			make install
		)
	fi
	bison --version >/dev/null
	mark bison
fi

STAGE=libudev
if ! stage_done libudev; then
	# No udev daemon on this machine. libfido2 only needs the symbols so
	# the link succeeds. Enumeration returns nothing, so security keys
	# are not listed.
	mkdir -p "$SRC/libudev-stub" "$PREFIX/include" "$PREFIX/lib/pkgconfig"
	cat > "$SRC/libudev-stub/libudev.h" << 'EOF'
#ifndef _LIBUDEV_H_
#define _LIBUDEV_H_
#ifdef __cplusplus
extern "C" {
#endif
struct udev;
struct udev_device;
struct udev_enumerate;
struct udev_list_entry;
struct udev *udev_new(void);
struct udev *udev_unref(struct udev *udev);
struct udev_enumerate *udev_enumerate_new(struct udev *udev);
struct udev_enumerate *udev_enumerate_unref(struct udev_enumerate *udev_enumerate);
int udev_enumerate_add_match_subsystem(struct udev_enumerate *udev_enumerate, const char *subsystem);
int udev_enumerate_scan_devices(struct udev_enumerate *udev_enumerate);
struct udev_list_entry *udev_enumerate_get_list_entry(struct udev_enumerate *udev_enumerate);
struct udev_list_entry *udev_list_entry_get_next(struct udev_list_entry *list_entry);
const char *udev_list_entry_get_name(struct udev_list_entry *list_entry);
#define udev_list_entry_foreach(list_entry, first_entry) \
	for (list_entry = first_entry; list_entry != NULL; list_entry = udev_list_entry_get_next(list_entry))
struct udev_device *udev_device_new_from_syspath(struct udev *udev, const char *syspath);
struct udev_device *udev_device_unref(struct udev_device *udev_device);
const char *udev_device_get_devnode(struct udev_device *udev_device);
const char *udev_device_get_sysnum(struct udev_device *udev_device);
const char *udev_device_get_sysattr_value(struct udev_device *udev_device, const char *sysattr);
struct udev_device *udev_device_get_parent_with_subsystem_devtype(struct udev_device *udev_device, const char *subsystem, const char *devtype);
#ifdef __cplusplus
}
#endif
#endif
EOF
	cat > "$SRC/libudev-stub/udev.c" << 'EOF'
#include "libudev.h"
#include <stdlib.h>
struct udev { int unused; };
struct udev_device { int unused; };
struct udev_enumerate { int unused; };
struct udev_list_entry { int unused; };
struct udev *udev_new(void) { return calloc(1, sizeof(struct udev)); }
struct udev *udev_unref(struct udev *udev) { free(udev); return NULL; }
struct udev_enumerate *udev_enumerate_new(struct udev *udev) {
	(void)udev;
	return calloc(1, sizeof(struct udev_enumerate));
}
struct udev_enumerate *udev_enumerate_unref(struct udev_enumerate *e) { free(e); return NULL; }
int udev_enumerate_add_match_subsystem(struct udev_enumerate *e, const char *s) { (void)e; (void)s; return 0; }
int udev_enumerate_scan_devices(struct udev_enumerate *e) { (void)e; return 0; }
struct udev_list_entry *udev_enumerate_get_list_entry(struct udev_enumerate *e) { (void)e; return NULL; }
struct udev_list_entry *udev_list_entry_get_next(struct udev_list_entry *e) { (void)e; return NULL; }
const char *udev_list_entry_get_name(struct udev_list_entry *e) { (void)e; return NULL; }
struct udev_device *udev_device_new_from_syspath(struct udev *u, const char *p) { (void)u; (void)p; return NULL; }
struct udev_device *udev_device_unref(struct udev_device *d) { free(d); return NULL; }
const char *udev_device_get_devnode(struct udev_device *d) { (void)d; return NULL; }
const char *udev_device_get_sysnum(struct udev_device *d) { (void)d; return NULL; }
const char *udev_device_get_sysattr_value(struct udev_device *d, const char *a) { (void)d; (void)a; return NULL; }
struct udev_device *udev_device_get_parent_with_subsystem_devtype(struct udev_device *d, const char *s, const char *t) {
	(void)d; (void)s; (void)t; return NULL;
}
EOF
	gcc $CFLAGS -I"$SRC/libudev-stub" -shared -Wl,-soname,libudev.so.1 \
		-o "$PREFIX/lib/libudev.so.1" "$SRC/libudev-stub/udev.c"
	ln -sfn libudev.so.1 "$PREFIX/lib/libudev.so"
	cp "$SRC/libudev-stub/libudev.h" "$PREFIX/include/libudev.h"
	cat > "$PREFIX/lib/pkgconfig/libudev.pc" << EOF
prefix=$PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: libudev
Description: Empty udev enumeration for libfido2
Version: 0
Libs: -L\${libdir} -ludev
Cflags: -I\${includedir}
EOF
	mark libudev
fi

STAGE=keysyms
if ! stage_done keysyms; then
	# Telegram uses only the key constants of xkbcommon, not the library.
	fetch https://github.com/xkbcommon/libxkbcommon/archive/refs/tags/xkbcommon-1.6.0.tar.gz "$SRC/xkbcommon-1.6.0.tar.gz"
	check 4aa6c1cad7dce1238d6f48b6729f1998c7e3f0667a21100d5268c91a5830ad7b "$SRC/xkbcommon-1.6.0.tar.gz"
	extract "$SRC/xkbcommon-1.6.0.tar.gz" "$SRC"
	mkdir -p "$PREFIX/include/xkbcommon"
	cp "$SRC/libxkbcommon-xkbcommon-1.6.0/include/xkbcommon/xkbcommon-keysyms.h" "$PREFIX/include/xkbcommon/"
	mark keysyms
fi

STAGE=gl-headers
if ! stage_done gl-headers; then
	# Qt was built for desktop OpenGL and its headers include GL/gl.h.
	fetch https://github.com/NVIDIA/libglvnd/archive/refs/tags/v1.7.0.tar.gz "$SRC/libglvnd-1.7.0.tar.gz"
	check 073e7292788d4d3eeb45ea6c7bdcce9bfdb3b3eef8d7dbd47f2f30dce046ef98 "$SRC/libglvnd-1.7.0.tar.gz"
	extract "$SRC/libglvnd-1.7.0.tar.gz" "$SRC"
	mkdir -p "$PREFIX/include/GL"
	cp "$SRC"/libglvnd-1.7.0/include/GL/{gl,glext,glcorearb}.h "$PREFIX/include/GL/"
	mark gl-headers
fi

echo "=== DEPS READY $(date) ==="

STAGE=telegram-configure
if ! stage_done telegram-configure; then
	for _i in $(seq 1 60); do
		[ -f "$QT/lib/libQt6Core.so" ] && [ -f "$QTX/lib/libQt6Svg.so" ] && break
		echo "waiting for Qt copy $_i"
		sleep 30
	done
	[ -f "$QT/lib/libQt6Core.so" ]
	[ -f "$QTX/lib/libQt6Svg.so" ]
	fetch https://github.com/telegramdesktop/tdesktop/releases/download/v7.1.3/tdesktop-7.1.3-full.tar.gz "$SRC/tdesktop-7.1.3-full.tar.gz"
	echo "92facc0dd84736210190ddd04bb5ba93cc36af878d08f55a65272b901401f2fe  $SRC/tdesktop-7.1.3-full.tar.gz" | sha256sum -c
	rm -rf "$SRC/tdesktop-7.1.3-full" "$ROOT/tdesktop-build"
	extract "$SRC/tdesktop-7.1.3-full.tar.gz" "$SRC"
	python3 "$ROOT/patch-qrc.py"
	export PATH="$QTX/bin:$QT/bin:$PREFIX/bin:$PATH"
	export LIBRARY_PATH="$HOSTLIBS:$PREFIX/lib:${LIBRARY_PATH:-}"
	export LD_LIBRARY_PATH="$PREFIX/lib:$HOSTLIBS:$QSB:$QT/lib:${LD_LIBRARY_PATH:-}"
	cmake -S "$SRC/tdesktop-7.1.3-full" -B "$ROOT/tdesktop-build" -G Ninja \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_PREFIX_PATH="$PREFIX;$QT;$QTX" \
		-DQT_ADDITIONAL_PACKAGES_PREFIX_PATH="$QTX" \
		-DQt6_DIR="$QT/lib/cmake/Qt6" \
		-DQt6Svg_DIR="$QTX/lib/cmake/Qt6Svg" \
		-DQSB_EXECUTABLE="$QSB/qsb" \
		-DOPENGL_INCLUDE_DIR="$PREFIX/include" \
		-DOpenGL_GL_PREFERENCE=LEGACY \
		-DCMAKE_C_FLAGS="$CFLAGS" \
		-DCMAKE_CXX_FLAGS="$CXXFLAGS" \
		-DCMAKE_EXE_LINKER_FLAGS="-L$HOSTLIBS -L$PREFIX/lib -Wl,-rpath,$HOSTLIBS -Wl,-rpath,$PREFIX/lib -Wl,-rpath,$QT/lib -Wl,-rpath,$QTX/lib" \
		-DTDESKTOP_API_TEST=OFF \
		-DTDESKTOP_API_ID="${TELEGRAM_API_ID:?get one at https://my.telegram.org}" \
		-DTDESKTOP_API_HASH="${TELEGRAM_API_HASH:?get one at https://my.telegram.org}" \
		-DDESKTOP_APP_DISABLE_AUTOUPDATE=ON \
		-DDESKTOP_APP_DISABLE_CRASH_REPORTS=ON \
		-DDESKTOP_APP_DISABLE_DBUS_INTEGRATION=ON \
		-DDESKTOP_APP_DISABLE_GTK_INTEGRATION=ON \
		-DDESKTOP_APP_DISABLE_JEMALLOC=ON \
		-DDESKTOP_APP_DISABLE_WEBKITGTK=ON \
		-DDESKTOP_APP_DISABLE_SCUDO=ON \
		-DDESKTOP_APP_DISABLE_WAYLAND_INTEGRATION=ON \
		-DDESKTOP_APP_DISABLE_X11_INTEGRATION=ON \
		-DDESKTOP_APP_DISABLE_QT_PLUGINS=ON \
		-DDESKTOP_APP_USE_PACKAGED_FONTS=ON \
		-DDESKTOP_APP_ENABLE_LTO=OFF
	mark telegram-configure
fi

STAGE=telegram-build
if ! stage_done telegram-build; then
	export PATH="$QTX/bin:$QT/bin:$PREFIX/bin:$PATH"
	export LIBRARY_PATH="$HOSTLIBS:$PREFIX/lib:${LIBRARY_PATH:-}"
	export LD_LIBRARY_PATH="$PREFIX/lib:$HOSTLIBS:$QSB:$QT/lib:${LD_LIBRARY_PATH:-}"
	export GI_GIR_PATH="$PREFIX/share/gir-1.0${GI_GIR_PATH:+:$GI_GIR_PATH}"
	# gdbus-codegen imports packaging.version. This Python has no pip.
	export PYTHONPATH="$ROOT/py-packaging${PYTHONPATH:+:$PYTHONPATH}"
	# Python was configured with the buildroot host compiler path.
	export CC=/usr/bin/gcc
	export CXX=/usr/bin/g++
	export AR=/usr/bin/ar
	# Qt 6.10 has no QAccessible::Attribute::Orientation (added in 6.11).
	python3 "$ROOT/patch-qt610.py"
	python3 "$ROOT/patch-qrc.py"
	ninja -C "$ROOT/tdesktop-build" -j"$JOBS" -k 0
	mark telegram-build
fi

echo "DONE: telegram $(date)"
