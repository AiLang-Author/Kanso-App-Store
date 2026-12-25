#!/bin/bash
# g-ir-scanner for the Telegram configure. Uses the Ardour glib 2.80.
# SSE2 ceiling. Two jobs.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -euo pipefail
set -o errtrace
ROOT=$KANSO_PORT_WORK/telegram
SRC=$ROOT/src
PREFIX=$ROOT/prefix
ARD=$KANSO_PORT_WORK/ardour/prefix
STAGE=preflight
trap 'echo "FAILED: gir ${STAGE} line ${LINENO}"; exit 1' ERR

export PATH="$PREFIX/bin:$ARD/bin:$PATH"
export PKG_CONFIG_PATH="$ARD/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export CFLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed -mno-3dnow -mno-3dnowa"
export CXXFLAGS="$CFLAGS"

fetch() {
	local url="$1" out="$2"
	if [ -f "$out" ]; then
		return
	fi
	echo "fetch $url"
	curl -L --fail --retry 3 -o "$out.partial" "$url"
	mv "$out.partial" "$out"
}

extract() {
	local arc="$1" dest="$2" tmp
	tmp="$SRC/.extract.tar"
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

STAGE=mako
if ! python3 -c 'import mako' 2>/dev/null; then
	fetch https://files.pythonhosted.org/packages/source/M/Mako/Mako-1.3.5.tar.gz "$SRC/Mako-1.3.5.tar.gz"
	rm -rf "$SRC/Mako-1.3.5"
	extract "$SRC/Mako-1.3.5.tar.gz" "$SRC"
fi
export PYTHONPATH="$SRC/Mako-1.3.5${PYTHONPATH:+:$PYTHONPATH}"
python3 -c 'import mako; print("mako", mako.__version__)'

STAGE=gi-fetch
fetch https://download.gnome.org/sources/gobject-introspection/1.80/gobject-introspection-1.80.1.tar.xz "$SRC/gobject-introspection-1.80.1.tar.xz"
if [ ! -f "$SRC/gobject-introspection-1.80.1/meson.build" ]; then
	rm -rf "$SRC/gobject-introspection-1.80.1"
	extract "$SRC/gobject-introspection-1.80.1.tar.xz" "$SRC"
fi

STAGE=gi-setup
MESON="$SRC/meson-1.4.0/meson.py"
cd "$SRC/gobject-introspection-1.80.1"
python3 "$MESON" setup "$SRC/gi-build" . \
	--prefix="$PREFIX" \
	--buildtype=release \
	-Dcairo=disabled \
	-Ddoctool=disabled \
	-Dgtk_doc=false
STAGE=gi-build
python3 "$MESON" compile -C "$SRC/gi-build" -j 2
STAGE=gi-install
python3 "$MESON" install -C "$SRC/gi-build"
command -v g-ir-scanner
g-ir-scanner --version
echo "DONE: g-ir-scanner $(date)"
