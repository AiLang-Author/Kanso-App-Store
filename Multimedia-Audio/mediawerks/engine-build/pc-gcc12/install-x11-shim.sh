#!/bin/sh
# Install the in-process libX11 into the Ardour prefix.
# Real Xorg headers are used so YDK can compile. The .so is the Kanso
# shim plus zero-returning stubs for every other Xlib symbol.
set -eu

ROOT=/data/sandboxes/ardour
PREFIX=$ROOT/prefix
WORK=$ROOT/work
SRC=$WORK/src
SHIM=/var/tmp/kanso-src/src/kanso/libs/kanso_x11
KANSO_LIB=/var/tmp/kanso-build/kanso-lib
KANSO_SO=/var/tmp/kanso-build/src/kanso/libs/libkanso
MESON=$SRC/meson-1.5.1/meson.py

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

extract_to() {
	archive=$1
	top=$2
	if [ -d "$SRC/$top" ]; then
		return 0
	fi
	log "extract $top"
	rm -rf "$SRC/tmp-extract"
	mkdir -p "$SRC/tmp-extract"
	python3 - "$archive" "$SRC/tmp-extract" << 'PY'
import subprocess, sys, tarfile, os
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
			found=$d
		fi
	done
	if [ -z "$found" ]; then
		echo "extract produced no directory for $archive" >&2
		exit 1
	fi
	mv "$found" "$SRC/$top"
	rm -rf "$SRC/tmp-extract"
}

mkdir -p "$PREFIX/include/X11" "$PREFIX/lib/pkgconfig" "$PREFIX/lib" "$WORK/build"

if [ ! -f "$WORK/build/xorgproto-2024.1.stamp" ]; then
	fetch https://xorg.freedesktop.org/archive/individual/proto/xorgproto-2024.1.tar.xz
	extract_to "$SRC/xorgproto-2024.1.tar.xz" xorgproto-2024.1
	rm -rf "$WORK/build/xorgproto-2024.1"
	python3 "$MESON" setup \
		"$WORK/build/xorgproto-2024.1" "$SRC/xorgproto-2024.1" \
		--prefix="$PREFIX" --libdir=lib --buildtype=release \
		--native-file="$WORK/native.ini"
	python3 "$MESON" compile -C "$WORK/build/xorgproto-2024.1" -j2
	python3 "$MESON" install -C "$WORK/build/xorgproto-2024.1"
	touch "$WORK/build/xorgproto-2024.1.stamp"
fi

copy_includes() {
	url=$1
	top=$2
	fetch "$url"
	extract_to "$SRC/$(basename "$url")" "$top"
	cp -a "$SRC/$top/include/X11/." "$PREFIX/include/X11/"
}

copy_includes https://xorg.freedesktop.org/archive/individual/lib/libX11-1.8.10.tar.xz libX11-1.8.10
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXext-1.3.6.tar.xz libXext-1.3.6
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXrender-0.9.11.tar.xz libXrender-0.9.11
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXfixes-6.0.1.tar.xz libXfixes-6.0.1
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXrandr-1.5.4.tar.xz libXrandr-1.5.4
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXi-1.8.2.tar.xz libXi-1.8.2
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXcomposite-0.4.6.tar.xz libXcomposite-0.4.6
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXdamage-1.1.6.tar.xz libXdamage-1.1.6
copy_includes https://xorg.freedesktop.org/archive/individual/lib/libXinerama-1.1.5.tar.xz libXinerama-1.1.5

# Classic Xlib, no xcb. Empty thread macros keep YDK off an xcb Display.
cat > "$PREFIX/include/X11/XlibConf.h" << 'EOF'
#ifndef _XLIBCONF_H_
#define _XLIBCONF_H_
#define X_HAVE_UTF8_STRING 1
#endif
EOF

python3 "$WORK/gen-x11-stubs.py" "$WORK/build/x11-stubs" "$PREFIX/include"

gcc -c -fPIC -I"$PREFIX/include" -D_GNU_SOURCE \
	-o "$WORK/build/x11-stubs/x11-extra.o" \
	"$WORK/build/x11-stubs/x11-extra.c"

g++ -shared -fPIC -std=c++17 \
	-I"$SHIM/include" -I"$SHIM/src" \
	-I/var/tmp/kanso-src/src/kanso/libs/include/flat \
	"$SHIM/src/Shim.cpp" "$SHIM/src/Plugin.cpp" \
	"$WORK/build/x11-stubs/x11-extra.o" \
	-L"$KANSO_LIB" -L"$KANSO_SO" \
	-Wl,-rpath,"$KANSO_LIB" -Wl,-rpath,"$KANSO_SO" -Wl,-rpath,"$PREFIX/lib" \
	-Wl,-soname,libX11.so.6 \
	-lbe -lkanso \
	-o "$PREFIX/lib/libX11.so.6"
ln -sfn libX11.so.6 "$PREFIX/lib/libX11.so"

for lib in Xext Xfixes Xrender Xrandr Xi Xcomposite Xdamage Xinerama; do
	case $lib in
		Xext) pc=xext; ver=1.3.6 ;;
		Xfixes) pc=xfixes; ver=6.0.1 ;;
		Xrender) pc=xrender; ver=0.9.11 ;;
		Xrandr) pc=xrandr; ver=1.5.4 ;;
		Xi) pc=xi; ver=1.8.2 ;;
		Xcomposite) pc=xcomposite; ver=0.4.6 ;;
		Xdamage) pc=xdamage; ver=1.1.6 ;;
		Xinerama) pc=xinerama; ver=1.1.5 ;;
	esac
	gcc -shared -fPIC -I"$PREFIX/include" -D_GNU_SOURCE \
		-Wl,-soname,"lib${lib}.so.6" \
		"$WORK/build/x11-stubs/${lib}.c" \
		-L"$PREFIX/lib" -Wl,-rpath,"$PREFIX/lib" -lX11 \
		-o "$PREFIX/lib/lib${lib}.so.6"
	ln -sfn "lib${lib}.so.6" "$PREFIX/lib/lib${lib}.so"
	cat > "$PREFIX/lib/pkgconfig/${pc}.pc" << EOF
prefix=$PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: $lib
Description: $lib stubs for the Kanso X11 shim
Version: $ver
Requires: x11
Libs: -L\${libdir} -l$lib
Cflags: -I\${includedir}
EOF
done

cat > "$PREFIX/lib/pkgconfig/x11.pc" << EOF
prefix=$PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: X11
Description: Kanso in-process Xlib
Version: 1.8.10
Requires:
Libs: -L\${libdir} -lX11
Cflags: -I\${includedir}
EOF

log "libX11 shim installed"
pkg-config --modversion x11
pkg-config --exists xext xrender xrandr xi xfixes xcomposite xdamage xinerama
