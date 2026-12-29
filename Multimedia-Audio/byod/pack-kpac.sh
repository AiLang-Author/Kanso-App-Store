#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${BYOD_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/byod-build}
BUNDLES=$BUILD/plugin/VST3/Release
NAME=BYOD
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${BYOD_STAGE:-$TMP/byod-kpac-stage}
VERSION=1.3.1.1
OUT=${BYOD_KPAC_OUT:-$BUILD/byod-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLES/$NAME.vst3/Contents/x86_64-haiku/$NAME.so" ] \
	|| { echo "missing $NAME.vst3, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/byod/licenses"
cp -a "$BUNDLES/$NAME.vst3" "$VST3/"
so=$VST3/$NAME.vst3/Contents/x86_64-haiku/$NAME.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/byod/licenses
cp "$STORE/Multimedia-Audio/byod/LICENSE" "$LICENSES/"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"
MODULES=${KANSO_SOURCES_DIR:-$STORE/sources}/byod/modules
for m in JUCE chowdsp_utils chowdsp_wdf RTNeural math_approx magic_enum ea_variant sst-cpputils \
	RTNeural/modules/xsimd; do
	for f in "$MODULES/$m"/LICENSE*; do
		[ -f "$f" ] || { echo "no license in $m" >&2; exit 1; }
		cp "$f" "$LICENSES/$(basename "$m")"
	done
done

cat > "$META" <<EOF
name byod
version $VERSION
architecture x86_64
summary Pedalboard with 69 pedals for guitar and bass, a plug-in for MediaWerks
provides byod = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/byod" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
