#!/bin/bash
# Pack the four reverbs that build.sh made into one unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${DRAGONFLY_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/dragonfly-reverb-build}
BUNDLES=$BUILD/plugin/VST3/Release
NAMES="DragonflyHallReverb DragonflyRoomReverb DragonflyPlateReverb DragonflyEarlyReflections"
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${DRAGONFLY_STAGE:-$TMP/dragonfly-reverb-kpac-stage}
VERSION=3.2.11.1
OUT=${DRAGONFLY_KPAC_OUT:-$BUILD/dragonfly-reverb-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

for name in $NAMES; do
	[ -f "$BUNDLES/$name.vst3/Contents/x86_64-haiku/$name.so" ] \
		|| { echo "missing $name.vst3, run build.sh" >&2; exit 1; }
done

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/dragonfly-reverb/licenses"
for name in $NAMES; do
	cp -a "$BUNDLES/$name.vst3" "$VST3/"
	so=$VST3/$name.vst3/Contents/x86_64-haiku/$name.so
	"$STRIP" --strip-unneeded "$so"
	chmod 755 "$so"
done
LICENSES=$STAGE/usr/share/kanso/dragonfly-reverb/licenses
cp "$STORE/Multimedia-Audio/dragonfly-reverb/LICENSE" "$LICENSES/"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/dragonfly-reverb/common/freeverb/COPYING" "$LICENSES/freeverb3"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/dragonfly-reverb/common/kiss_fft/COPYING.txt" "$LICENSES/kiss_fft"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"

cat > "$META" <<EOF
name dragonfly-reverb
version $VERSION
architecture x86_64
summary Hall, room, plate and early reflection reverb plug-ins for MediaWerks
provides dragonfly-reverb = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/dragonfly-reverb" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
