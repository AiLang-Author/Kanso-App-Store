#!/bin/bash
# Build the Ardour engine in ../engine with the Kanso GCC 13 toolchain.
# Run build-deps.sh first, with the same OUT.
#
# OUT               work folder; the engine is installed in $OUT/prefix
# KANSO_TOOLCHAIN   folder with the x86_64-buildroot-linux-gnu-* tools
# JOBS              parallel jobs (default 4)
# "build-engine.sh configure" stops after the configure step.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:?set OUT to a work folder}
TC=${KANSO_TOOLCHAIN:-$HOME/kanso-br/host/bin}
T=x86_64-buildroot-linux-gnu
P=$OUT/prefix
export CC="$TC/$T-gcc" CXX="$TC/$T-g++" AR="$TC/$T-gcc-ar"
case $("$CC" -dumpfullversion) in 13.*) ;; *) echo "not GCC 13: $CC" >&2; exit 1;; esac
export PKG_CONFIG_LIBDIR="$P/lib/pkgconfig" PKG_CONFIG_PATH=
export CPPFLAGS="-I$P/include" LDFLAGS="-L$P/lib -Wl,-rpath-link,$P/lib"

# waf writes into its source folder, so build a copy.
mkdir -p "$OUT/engine"
rsync -a --delete --exclude=/build --exclude='/.waf*' --exclude='/.lock-waf*' \
	--exclude=/libs/ardour/revision.cc --exclude=/libs/ardour/config_text.cc \
	"$HERE/../engine/" "$OUT/engine/"
cp -n "$HERE/../engine/libs/ardour/revision.cc" "$HERE/../engine/libs/ardour/config_text.cc" \
	"$OUT/engine/libs/ardour/" 2>/dev/null || true
cd "$OUT/engine"
[ -f build/c4che/_cache.py ] || python3 waf configure --prefix="$P" --libdir="$P/lib" \
	--with-backends=alsa,pipewire --cxx17 --no-phone-home --noconfirm --no-lrdf --optimize \
	--boost-include="$P/include"
[ "${1:-}" = configure ] && exit
python3 waf build -j"${JOBS:-4}"
python3 waf install > "$OUT/engine-install.log"
echo "engine installed in $P"
