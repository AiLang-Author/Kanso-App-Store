#!/bin/bash
# Pack the five pedals that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${RPEDALS_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/rations-pedals-build}
BUNDLES=$BUILD/plugin/VST3/Release
PEDALS="RationsBoost RationsChorus RationsFlanger RationsDelay RationsReverb"
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${RPEDALS_STAGE:-$TMP/rations-pedals-kpac-stage}
VERSION=0.2.0.2
OUT=${RPEDALS_KPAC_OUT:-$BUILD/rations-pedals-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

for pedal in $PEDALS; do
	[ -f "$BUNDLES/$pedal.vst3/Contents/x86_64-haiku/$pedal.so" ] \
		|| { echo "missing $pedal, run build.sh" >&2; exit 1; }
done

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/rations-pedals/licenses"
for pedal in $PEDALS; do
	cp -a "$BUNDLES/$pedal.vst3" "$VST3/"
	so=$VST3/$pedal.vst3/Contents/x86_64-haiku/$pedal.so
	"$STRIP" --strip-unneeded "$so"
	chmod 755 "$so"
done
LICENSES=$STAGE/usr/share/kanso/rations-pedals/licenses
cp "$STORE/Multimedia-Audio/rations-pedals/LICENSE" "${KANSO_SOURCES_DIR:-$STORE/sources}/rations-pedals/NOTICE" "$LICENSES/"
cp "$BUILD/src/cairo/COPYING-MPL-1.1" "$LICENSES/cairo-MPL-1.1"
cp "$BUILD/src/pixman/COPYING" "$LICENSES/pixman"

cat > "$META" <<EOF
name rations-pedals
version $VERSION
architecture x86_64
summary Five guitar pedal plug-ins for MediaWerks: boost, chorus, flanger, delay, reverb
provides rations-pedals = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/rations-pedals" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
