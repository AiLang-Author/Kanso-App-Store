#!/bin/bash
# Pack the two plug-ins that build.sh made, with their panels, into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
CARDINAL=$SRC/cardinal
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${CARDINAL_STAGE:-$TMP/cardinal-kpac-stage}
VERSION=26.02.1
OUT=${CARDINAL_KPAC_OUT:-$CARDINAL/bin/cardinal-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

for each in CardinalSynth CardinalFX; do
	[ -f "$CARDINAL/bin/$each.vst3/Contents/x86_64-linux/$each.so" ] \
		|| { echo "missing $each.vst3, run build.sh" >&2; exit 1; }
done

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
LICENSES=$STAGE/usr/share/kanso/cardinal/licenses
mkdir -p "$LICENSES"
for each in CardinalSynth CardinalFX; do
	so=$VST3/$each.vst3/Contents/x86_64-linux/$each.so
	mkdir -p "$(dirname "$so")"
	cp "$CARDINAL/bin/$each.vst3/Contents/x86_64-linux/$each.so" "$so"
	"$STRIP" --strip-unneeded "$so"
	chmod 755 "$so"
done

# Both plug-ins show the same panels, so the effect uses the ones of the instrument.
RES=$VST3/CardinalSynth.vst3/Contents/Resources
cp -rL "$CARDINAL/bin/CardinalSynth.vst3/Contents/Resources" "$RES"
ln -s ../../CardinalSynth.vst3/Contents/Resources "$VST3/CardinalFX.vst3/Contents/Resources"
for each in fonts/DejaVuSans.ttf ComponentLibrary PluginManifests/Fundamental.json \
	Fundamental/res surgext/build/surge-data patches/templates/synth.vcv \
	patches/templates/fx.vcv; do
	[ -e "$RES/$each" ] || { echo "missing $each in the resources" >&2; exit 1; }
done
find "$RES" -type d -exec chmod 755 {} +
find "$RES" -type f -exec chmod 644 {} +

# What each part and each panel may be used for, then the texts of the collections.
cp "$STORE/Multimedia-Audio/cardinal/LICENSE" "$LICENSES/"
cp "$CARDINAL/docs/LICENSES.md" "$CARDINAL/docs/LICENSE-PERMISSIONS.md" "$LICENSES/"
for each in "$CARDINAL"/plugins/*/LICENSE* "$CARDINAL"/plugins/*/COPYING*; do
	[ -f "$each" ] || continue
	cp -L "$each" "$LICENSES/$(basename "$(dirname "$each")")-$(basename "$each")"
done
cp "$CARDINAL/dpf/LICENSE" "$LICENSES/DPF"
SND=$CARDINAL/kanso-sndfile/src
cp "$SND/libsndfile/COPYING" "$LICENSES/libsndfile"
cp "$SND/flac/COPYING.Xiph" "$LICENSES/flac"
for each in libogg libvorbis opus; do
	cp "$SND/$each/COPYING" "$LICENSES/$each"
done
DEP=$CARDINAL/src/Rack/dep
cp "$DEP/jansson-2.12/LICENSE" "$LICENSES/jansson"
cp "$DEP/zstd-1.4.5/LICENSE" "$LICENSES/zstd"
cp "$DEP/libarchive-3.4.3/COPYING" "$LICENSES/libarchive"
cp "$DEP/libsamplerate-0.1.9/COPYING" "$LICENSES/libsamplerate"
cp "$DEP/speexdsp/COPYING" "$LICENSES/speexdsp"
cp "$DEP/nanovg/LICENSE.txt" "$LICENSES/nanovg"
cp "$DEP/nanosvg/LICENSE.txt" "$LICENSES/nanosvg"
find "$LICENSES" -type f -exec chmod 644 {} +

# Older versions of MediaWerks do not give an instrument sound outputs.
cat > "$META" <<EOF
name cardinal
version $VERSION
architecture x86_64
summary A modular synthesizer in a rack, an instrument and an effect for MediaWerks
provides cardinal = $VERSION
requires kanso_base >= 2026.4
requires mediawerks >= 9.11.0.9
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/cardinal" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
