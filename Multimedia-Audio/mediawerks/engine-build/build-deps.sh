#!/bin/bash
# Build the libraries the Ardour engine needs with the Kanso GCC 13 toolchain.
# No GTK, cairo or pango: only the GTK GUI used those. X11: see build-x11.sh.
#
#   build-deps.sh fetch     download the sources and check them (sources.sha256)
#   build-deps.sh           build what is not built yet, into $OUT/prefix
#
# OUT            work folder (sources, builds, prefix)
# KANSO_TOOLCHAIN  folder with the x86_64-buildroot-linux-gnu-* tools
# JOBS           parallel jobs per library (default 2)
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:?set OUT to a work folder}
TC=${KANSO_TOOLCHAIN:-$HOME/kanso-br/host/bin}
JOBS=${JOBS:-2}
T=x86_64-buildroot-linux-gnu
P=$OUT/prefix SRC=$OUT/src DL=$OUT/dl B=$OUT/build
mkdir -p "$P/lib/pkgconfig" "$SRC" "$DL" "$B"

if [ "${1:-}" = fetch ]; then
	while read -r _ name url; do
		[ -f "$DL/$name" ] || curl -fL --retry 3 -o "$DL/$name" "$url"
	done < "$HERE/sources.sha256"
	awk '{print $1"  "$2}' "$HERE/sources.sha256" | (cd "$DL" && sha256sum -c --quiet)
	exit
fi

awk '{print $1"  "$2}' "$HERE/sources.sha256" | (cd "$DL" && sha256sum -c --quiet)
case $("$TC/$T-gcc" -dumpfullversion) in 13.*) ;; *) echo "not GCC 13: $TC" >&2; exit 1;; esac

export CC="$TC/$T-gcc" CXX="$TC/$T-g++" AR="$TC/$T-gcc-ar" RANLIB="$TC/$T-gcc-ranlib"
export PKG_CONFIG_LIBDIR="$P/lib/pkgconfig" PKG_CONFIG_PATH=
export CPPFLAGS="-I$P/include" LDFLAGS="-L$P/lib -Wl,-rpath-link,$P/lib"
export PATH="$P/bin:$PATH"
SYSROOT=$("$CC" -print-sysroot)

# Libraries the Kanso image already has. The compiler finds them in its
# sysroot, so these files carry no paths.
sys_pc() {
	printf 'Name: %s\nDescription: from the Kanso image\nVersion: %s\nLibs: %s\nCflags:\n' \
		"$1" "$2" "$3" > "$P/lib/pkgconfig/$1.pc"
}
ver() { sed -n 's/^Version: *//p' "$SYSROOT/usr/lib/pkgconfig/$1.pc"; }
sys_pc alsa "$(ver alsa)" -lasound
sys_pc libcurl "$(ver libcurl)" -lcurl
sys_pc zlib "$(ver zlib)" -lz
sys_pc libffi "$(ver libffi)" -lffi
sys_pc ogg "$(ver ogg)" -logg
sys_pc vorbis "$(ver vorbis)" -lvorbis
sys_pc vorbisenc "$(ver vorbisenc)" "-lvorbisenc -lvorbis"
sys_pc libzstd "$(ver libzstd)" -lzstd

cat > "$OUT/cross.ini" <<EOF
[binaries]
c = '$CC'
cpp = '$CXX'
ar = '$AR'
strip = '$TC/$T-strip'
pkg-config = 'pkg-config'
[built-in options]
c_args = ['-I$P/include']
cpp_args = ['-I$P/include']
c_link_args = ['-L$P/lib', '-Wl,-rpath-link,$P/lib']
cpp_link_args = ['-L$P/lib', '-Wl,-rpath-link,$P/lib']
[properties]
needs_exe_wrapper = true
pkg_config_libdir = '$P/lib/pkgconfig'
have_c99_vsnprintf = true
have_c99_snprintf = true
have_unix98_printf = true
growing_stack = false
[host_machine]
system = 'linux'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
EOF
cat > "$OUT/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER $CC)
set(CMAKE_CXX_COMPILER $CXX)
set(CMAKE_FIND_ROOT_PATH $P $SYSROOT)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
EOF

unpack() { # archive folder
	[ -d "$SRC/$2" ] && return
	local t; t=$(mktemp -d "$SRC/x.XXXX")
	tar xf "$DL/$1" -C "$t"
	mv "$t"/*/ "$SRC/$2"; rm -rf "$t"
}
have() { [ -f "$B/$1.ok" ]; }
ok() { touch "$B/$1.ok"; rm -rf "${B:?}/$1"; echo "built $1"; }
meson_b() { local n=$1; shift; have "$n" && return
	python3 "$SRC/meson/meson.py" setup "$B/$n" "$SRC/$n" --cross-file "$OUT/cross.ini" \
		--prefix="$P" --libdir=lib --buildtype=release --default-library=shared "$@"
	ninja -C "$B/$n" -j"$JOBS"; ninja -C "$B/$n" install; ok "$n"; }
cmake_b() { local n=$1; shift; have "$n" && return
	cmake -S "$SRC/$n" -B "$B/$n" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$OUT/toolchain.cmake" \
		-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$P" -DCMAKE_INSTALL_LIBDIR=lib \
		-DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 "$@"
	ninja -C "$B/$n" -j"$JOBS"; ninja -C "$B/$n" install; ok "$n"; }
conf_b() { local n=$1 s=$2; shift 2; have "$n" && return
	mkdir -p "$B/$n"; cd "$B/$n"
	"$SRC/$s/configure" --host=$T --prefix="$P" --enable-shared --disable-static "$@"
	make -j"$JOBS"; make install; cd "$OUT"; ok "$n"; }

unpack meson-1.5.1.tar.gz meson
unpack glib-2.80.5.tar.xz glib;            unpack flac-1.4.3.tar.xz flac
unpack opus-1.5.2.tar.gz opus;             unpack libsndfile-1.2.2.tar.xz libsndfile
unpack libsamplerate-0.2.2.tar.xz libsamplerate; unpack fftw-3.3.10.tar.gz fftw
unpack libxml2-2.13.5.tar.xz libxml2;      unpack libarchive-3.7.7.tar.xz libarchive
unpack liblo-0.32.tar.gz liblo;            unpack taglib-2.0.2.tar.gz taglib
unpack rubberband-3.3.0.tar.bz2 rubberband; unpack vamp-plugin-sdk-2.10.0.tar.gz vamp
unpack zix-0.6.2.tar.xz zix;               unpack lv2-v1.18.10.tar.gz lv2
unpack serd-0.32.4.tar.xz serd;            unpack sord-0.16.18.tar.xz sord
unpack sratom-0.6.18.tar.xz sratom;        unpack lilv-0.24.26.tar.xz lilv
unpack libsigc++-2.12.1.tar.xz sigc;       unpack glibmm-2.66.8.tar.xz glibmm
unpack aubio-0.4.9.tar.bz2 aubio;          unpack utfcpp-4.0.6.tar.gz utfcpp
unpack boost_1_86_0.tar.gz boost

group_glib() {
	meson_b glib -Dtests=false -Dinstalled_tests=false -Dintrospection=disabled \
		-Dnls=disabled -Dman-pages=disabled -Dlibmount=disabled -Dselinux=disabled \
		-Dxattr=false -Dsysprof=disabled -Dglib_debug=disabled
	meson_b sigc -Dbuild-documentation=false -Dbuild-examples=false -Dbuild-tests=false -Dvalidation=false
	meson_b glibmm -Dbuild-documentation=false -Dbuild-examples=false
}
group_audio() {
	cmake_b flac -DBUILD_CXXLIBS=OFF -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOCS=OFF \
		-DWITH_OGG=ON -DINSTALL_MANPAGES=OFF -DOGG_INCLUDE_DIR="$SYSROOT/usr/include" -DOGG_LIBRARY="$SYSROOT/usr/lib/libogg.so"
	cmake_b opus -DOPUS_BUILD_SHARED_LIBRARY=ON -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF
	cmake_b libsndfile -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DENABLE_EXTERNAL_LIBS=ON \
		-DENABLE_MPEG=OFF -DINSTALL_MANPAGES=OFF
	cmake_b libsamplerate -DLIBSAMPLERATE_EXAMPLES=OFF
	conf_b fftw-double fftw --enable-sse2 --disable-fortran
	conf_b fftw-float fftw --enable-float --enable-sse2 --enable-threads --disable-fortran
	meson_b rubberband -Dfft=fftw -Dresampler=libsamplerate -Dtests=disabled -Djni=disabled \
		-Dcmdline=disabled -Dladspa=disabled -Dlv2=disabled -Dvamp=disabled
	have aubio || build_aubio
	have vamp || build_vamp
}
build_aubio() {
	# Its old waf passes open mode rU, which newer Python refuses. Its tests
	# and examples are built with the library, so leave them out.
	cd "$SRC/aubio"
	grep -q "m.replace('U','')" waflib/Utils.py ||
		sed -i "s/^\(def readf(fname,m='r',encoding='latin-1'):\)\$/\1\n\tm=m.replace('U','')/" waflib/Utils.py
	sed -i "s/bld.recurse('examples')/pass/; s/bld.recurse('tests')/pass/" wscript
	python3 waf configure --prefix="$P" --libdir="$P/lib" --enable-fftw3f \
		--enable-sndfile --disable-jack --disable-avcodec --disable-docs
	python3 waf build -j"$JOBS"
	python3 waf install
	ok aubio
}
build_vamp() {
	cd "$SRC/vamp"
	./configure --host=$T --prefix="$P"
	make -j"$JOBS" sdk sdkstatic
	make install
	ok vamp
}
group_misc() {
	cmake_b libxml2 -DLIBXML2_WITH_PYTHON=OFF -DLIBXML2_WITH_LZMA=OFF -DLIBXML2_WITH_ZLIB=ON \
		-DLIBXML2_WITH_ICONV=ON -DLIBXML2_WITH_PROGRAMS=OFF -DLIBXML2_WITH_TESTS=OFF
	cmake_b libarchive -DENABLE_TEST=OFF -DENABLE_CAT=OFF -DENABLE_CPIO=OFF -DENABLE_TAR=OFF -DENABLE_UNZIP=OFF \
		-DENABLE_OPENSSL=OFF -DENABLE_LIBB2=OFF -DENABLE_LZMA=OFF -DENABLE_BZip2=OFF -DENABLE_ZLIB=ON \
		-DENABLE_ZSTD=ON -DENABLE_LZ4=OFF -DENABLE_LIBXML2=OFF -DENABLE_EXPAT=OFF \
		-DENABLE_PCREPOSIX=OFF -DENABLE_PCRE2POSIX=OFF
	conf_b liblo liblo --disable-tests --disable-examples --disable-tools --disable-network-tests
	have utfcpp || { mkdir -p "$P/include/utf8cpp"; cp -a "$SRC/utfcpp/source/"* "$P/include/utf8cpp/"; ok utfcpp; }
	cmake_b taglib -DBUILD_EXAMPLES=OFF -DBUILD_BINDINGS=OFF -Dutf8cpp_INCLUDE_DIR="$P/include/utf8cpp" \
		-DCMAKE_CXX_FLAGS="-I$P/include/utf8cpp"
	meson_b serd -Ddocs=disabled -Dtests=disabled -Dtools=disabled -Dman=disabled
	meson_b zix -Ddocs=disabled -Dtests=disabled -Dtests_cpp=disabled -Dbenchmarks=disabled
	meson_b sord -Ddocs=disabled -Dtests=disabled -Dtools=disabled -Dman=disabled
	meson_b lv2 -Ddocs=disabled -Dtests=disabled -Dplugins=disabled
	meson_b sratom -Ddocs=disabled -Dtests=disabled
	meson_b lilv -Ddocs=disabled -Dtests=disabled -Dtools=disabled
	# Ardour uses only Boost headers.
	have boost || { cp -a "$SRC/boost/boost" "$P/include/"; ok boost; }
}

pids=()
for g in glib audio misc; do
	( set -e; group_$g ) > "$OUT/$g.log" 2>&1 & pids+=($!)
done
rc=0; for p in "${pids[@]}"; do wait "$p" || rc=1; done
grep -h '^built ' "$OUT"/{glib,audio,misc}.log || true
[ $rc = 0 ] && echo "all libraries built" || { echo "failed, see $OUT/*.log" >&2; exit 1; }
