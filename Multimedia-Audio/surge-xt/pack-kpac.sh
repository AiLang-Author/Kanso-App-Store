#!/bin/bash
# Pack the plug-in that build.sh made, with its sounds, into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
BUILD=${SURGE_OUT:-$SRC/surge-xt-build}
BUNDLES=$BUILD/plugin/VST3/Release
NAME=SurgeXT
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${SURGE_STAGE:-$TMP/surge-xt-kpac-stage}
VERSION=1.4.2.1
OUT=${SURGE_KPAC_OUT:-$BUILD/surge-xt-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLES/$NAME.vst3/Contents/x86_64-haiku/$NAME.so" ] \
	|| { echo "missing $NAME.vst3, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
LICENSES=$STAGE/usr/share/kanso/surge-xt/licenses
mkdir -p "$VST3" "$LICENSES"
cp -a "$BUNDLES/$NAME.vst3" "$VST3/"
so=$VST3/$NAME.vst3/Contents/x86_64-haiku/$NAME.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"

# The sounds, all but the pictures of the original window. The Voxengo impulses may only be
# passed on complete, unaltered, with their licence and free of charge.
DATA=$VST3/$NAME.vst3/Contents/Resources/Data
rm -rf "$DATA"
mkdir -p "$DATA"
tar -C "$SRC/surge/resources/data" --exclude=./skins -cf - . | tar -C "$DATA" -xf -
[ -f "$DATA/impulses_3rdparty/Voxengo/license.txt" ] \
	|| { echo "the licence of the Voxengo impulses is missing" >&2; exit 1; }
find "$DATA" -type d -exec chmod 755 {} +
find "$DATA" -type f -exec chmod 644 {} +

cp "$STORE/Multimedia-Audio/surge-xt/LICENSE" "$LICENSES/"
cp "$SRC/surge/AUTHORS" "$LICENSES/AUTHORS"
cp "$DATA/impulses_3rdparty/Voxengo/license.txt" "$LICENSES/voxengo-impulses"
cp "$SRC/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"
libs=$SRC/surge/libs
for each in airwindows/LICENSE binn/LICENSE eurorack/eurorack/stmlib/LICENSE fmt/LICENSE \
	PEGTL/LICENSE r8brain-free-src/LICENSE simde/COPYING tuning-library/LICENSE.md \
	zstd/LICENSE sst/sst-basic-blocks/LICENSE.md sst/sst-cpputils/LICENSE.md \
	sst/sst-effects/LICENSE.md sst/sst-filters/LICENSE.md \
	sst/sst-plugininfra/LICENSE.md sst/sst-waveshapers/LICENSE.md; do
	name=$(basename "$(dirname "$each")")
	cp "$libs/$each" "$LICENSES/$name"
done
# These have their terms inside a source file.
sed -n '1,/\*\//p' "$libs/pffft/pffft.h" > "$LICENSES/pffft"
sed -n '/^\* Copyright (C)/,/^\*\*\*/p' "$libs/lua/lua-5.2.4/src/lua.h" > "$LICENSES/lua"
[ -s "$LICENSES/pffft" ] && [ -s "$LICENSES/lua" ]

# Older versions of MediaWerks do not give it sound outputs.
cat > "$META" <<EOF
name surge-xt
version $VERSION
architecture x86_64
summary A synthesizer with thousands of sounds, an instrument for MediaWerks
provides surge-xt = $VERSION
requires kanso_base >= 2026.4
requires mediawerks >= 9.11.0.9
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/surge-xt" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
