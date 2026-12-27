#!/bin/sh
# LibreOffice 24.8.7.2 for Kanso.
# The window is Qt 6 VCL. Qt loads libqhaiku.so. GTK stays off.
# SSE2 is the ceiling, same as the Qt build. Do not pass -march=native.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname "$0")" && pwd)"
SRC="$ROOT/src"
BUILD="$ROOT/build"
TARBALL="$ROOT/libreoffice-24.8.7.2.tar.gz"
QT="${QTBASE_PREFIX:?the Qt 6 folder System-Libraries/qt/qt6/build-qtbase.sh installs}"
EXPECTED=133c38d42c35680016a08e7cc3fb575a7bd686447df1583c3519f722e6408115

SSE2_MAX="-march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed"

if [ ! -f "$TARBALL" ]; then
	echo "missing $TARBALL" >&2
	exit 1
fi
got=$(sha256sum "$TARBALL" | awk '{print $1}')
if [ "$got" != "$EXPECTED" ]; then
	echo "checksum mismatch for $TARBALL" >&2
	echo "got $got" >&2
	exit 1
fi

if [ ! -f "$SRC/configure.ac" ]; then
	mkdir -p "$SRC"
	tar -C "$ROOT" -xzf "$TARBALL"
	# GitHub archive unpacks as core-libreoffice-24.8.7.2
	top=$(find "$ROOT" -mindepth 1 -maxdepth 1 -type d -name 'core-libreoffice-*' | head -1)
	if [ -z "$top" ]; then
		echo "unpacked source directory not found" >&2
		exit 1
	fi
	rm -rf "$SRC"
	mv "$top" "$SRC"
fi

# --without-x clears every X11 test, including Qt 6. Put the plugin back.
if ! grep -q 'Kanso has no X server' "$SRC/configure.ac"; then
	echo "configure.ac is missing the Kanso Qt 6 exception" >&2
	exit 1
fi

export PATH="$ROOT/tools/bin:$QT/bin:$PATH"
export PKG_CONFIG_PATH="$QT/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export CFLAGS="$SSE2_MAX -O2 -fPIC"
export CXXFLAGS="$CFLAGS"
export QT_QPA_PLATFORM=haiku

cd "$SRC"
./autogen.sh \
	--prefix=/usr/local/libreoffice \
	--enable-qt6 \
	--disable-qt6-multimedia \
	--without-x \
	--disable-gtk3 \
	--disable-gtk4 \
	--enable-cairo-canvas \
	--enable-release-build \
	--disable-ccache \
	--disable-dependency-tracking \
	--disable-cups \
	--disable-dbus \
	--disable-dconf \
	--disable-gio \
	--disable-gstreamer-1-0 \
	--disable-nss \
	--disable-opencl \
	--disable-skia \
	--disable-firebird-sdbc \
	--disable-postgresql-sdbc \
	--disable-odk \
	--disable-zxing \
	--enable-python=no \
	--with-system-cairo \
	--with-system-openssl \
	--without-system-libxml \
	--with-system-icu \
	--with-system-curl \
	--without-system-harfbuzz \
	--with-system-libpng \
	--with-system-zlib \
	--with-system-jpeg \
	--with-system-libtiff \
	--with-system-expat \
	--with-tls=openssl \
	--without-java \
	--without-junit \
	--without-help \
	--without-helppack-integration \
	--without-doxygen \
	--with-vendor="Kanso" \
	--with-parallelism="${JOBS:-8}"

echo "libreoffice configured under $SRC"
