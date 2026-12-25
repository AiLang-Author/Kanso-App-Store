#!/bin/bash
# Build the in-process X11 that plug-in windows use: System-Libraries/x11/kanso_x11 plus
# stubs that return 0 for the rest of Xlib and its extension libraries.
# Needs build-deps.sh fetch first. Same OUT and KANSO_TOOLCHAIN.
#
# KANSO_OS_DIR   Kanso OS checkout (headers)
# KANSO_LIBS     folder with the target's libbe.so and libkanso.so
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:?set OUT to a work folder}
TC=${KANSO_TOOLCHAIN:-$HOME/kanso-br/host/bin}
OS=${KANSO_OS_DIR:-$HOME/kanso-wt/main}
LIBS=${KANSO_LIBS:-$HOME/kanso-br/target/usr/lib}
T=x86_64-buildroot-linux-gnu
P=$OUT/prefix B=$OUT/build/x11
SHIM=$HERE/../../../System-Libraries/x11/kanso_x11
rm -rf "$B"; mkdir -p "$B/src" "$P/include/X11" "$P/lib"

for a in xorgproto-2024.1 libX11-1.8.10 libXext-1.3.6 libXrender-0.9.11 libXfixes-6.0.1 \
	libXrandr-1.5.4 libXi-1.8.2 libXcomposite-0.4.6 libXdamage-1.1.6 libXinerama-1.1.5; do
	mkdir "$B/src/$a"; tar xf "$OUT/dl/$a.tar.xz" -C "$B/src/$a" --strip-components=1
	cp -a "$B/src/$a/include/." "$P/include/"
done
find "$P/include" -type f \( -name 'Makefile*' -o -name '*.in' -o -name meson.build \) -delete
# Classic Xlib, no xcb.
printf '#ifndef _XLIBCONF_H_\n#define _XLIBCONF_H_\n#define X_HAVE_UTF8_STRING 1\n#endif\n' > "$P/include/X11/XlibConf.h"

python3 "$HERE/gen-x11-stubs.py" "$B/stubs" "$P/include"
"$TC/$T-gcc" -c -fPIC -I"$P/include" -D_GNU_SOURCE -o "$B/extra.o" "$B/stubs/x11-extra.c"
# The shim may define some of these too. Its version wins.
"$TC/$T-objcopy" --weaken "$B/extra.o"
"$TC/$T-gcc" -c -fPIC -I"$P/include" -o "$B/hostdisplay.o" "$SHIM/src/HostDisplay.c"
"$TC/$T-g++" -shared -fPIC -std=c++17 -I"$SHIM/include" -I"$SHIM/src" \
	-I"$OS/src/kanso/libs/include/flat" "$SHIM/src/Shim.cpp" "$SHIM/src/Plugin.cpp" "$B/hostdisplay.o" "$B/extra.o" \
	-L"$LIBS" -Wl,-rpath-link,"$LIBS" -Wl,-soname,libX11.so.6 -lbe -lkanso -o "$P/lib/libX11.so.6"
ln -sfn libX11.so.6 "$P/lib/libX11.so"
for l in Xext Xfixes Xrender Xrandr Xi Xcomposite Xdamage Xinerama; do
	"$TC/$T-gcc" -shared -fPIC -I"$P/include" -D_GNU_SOURCE -Wl,-soname,"lib$l.so.6" "$B/stubs/$l.c" \
		-L"$P/lib" -L"$LIBS" -Wl,-rpath-link,"$LIBS" -lX11 -o "$P/lib/lib$l.so.6"
	ln -sfn "lib$l.so.6" "$P/lib/lib$l.so"
done
rm -rf "$B"
echo "X11 stand-in installed in $P"
