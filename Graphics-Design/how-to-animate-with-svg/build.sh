#!/bin/bash
# Pack the how-to as an unsigned .kpac.
# The player's source, the converted sheets and the song come from the First
# Night folder of this checkout, so there is one copy of each in git.
#
# KPAC_OUT              folder for the package (default ~/kanso-kpac-out)
# KPAC                  kpac program (default: kpac on PATH)
# BR_OUT                buildroot output folder (compiler, readelf)
set -euo pipefail

NAME=how-to-animate-with-svg
VERSION=${VERSION:-1.0.0}
STORE_CATEGORY=Graphics-Design
HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../.." && pwd)
FILM=$STORE/Multimedia-Audio/first-night
KPAC=${KPAC:-kpac}
TOOL=${BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu
OUT=${KPAC_OUT:-$HOME/kanso-kpac-out}
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
S=$WORK/stage; T=$S/usr/share/kanso/$NAME

[ -z "$(git -C "$STORE" status --porcelain -- Multimedia-Audio/first-night)" ] \
	|| { echo "build.sh: uncommitted changes in $FILM" >&2; exit 1; }
mkdir -p "$T"/{player,window} "$S/usr/bin" "$OUT"
cp -r "$HERE"/{assets,reference,tools,preview,data} "$T/"
cp "$HERE"/{HOWTO,ASSET_NOTES,ASSET_PROMPTS,CHARACTER,PROMPT}.md "$HERE/LICENSE" "$T/"
cp -r "$FILM/player/." "$T/player/"
cp -r "$FILM/assets_tvg" "$T/"
(cd "$FILM/data" && cp -- * "$T/data")
cp "$FILM/preview/song.mp3" "$T/preview/"
cp "$FILM/tvgkern.bin" "$T/player/"
cp "$FILM"/FirstNight.{cpp,rdef} "$T/window/"
"$TOOL-gcc" -O2 -Wall -s -o "$S/usr/bin/HowToAnimateSVG" "$HERE/launcher.c"
chmod 755 "$S/usr/bin/HowToAnimateSVG"
# The menu entry kpac makes at install points here.
mkdir -p "$S/usr/share/kanso/apps"
ln -s ../../../bin/HowToAnimateSVG "$S/usr/share/kanso/apps/How to Animate with SVG"
find "$S" -type d -exec chmod 755 {} +
find "$T" -type f -exec chmod 644 {} +

svg=$(find "$T/assets" -name '*.svg' | wc -l); tvg=$(find "$T/assets_tvg" -name '*.tvg' | wc -l)
[ "$svg" = "$tvg" ] || { echo "build.sh: $svg SVG sheets, $tvg converted" >&2; exit 1; }

META=$WORK/meta
cat > "$META" <<END
name $NAME
version $VERSION
architecture x86_64
summary Guide and full sources: animate a film with SVG drawings
net no
provides $NAME = $VERSION
requires kanso_base >= 2026.4
END
printf 'applet\tDevelopment\tHow to Animate with SVG\t/usr/bin/HowToAnimateSVG\n' >> "$META"
hex() { printf '%s' "$1" | od -An -tx1 | tr -d ' \n'; }
printf 'attr\tusr/bin/HowToAnimateSVG\tBEOS:APP_SIG\t4d494d53\t%s\n' \
	"$(hex application/x-vnd.Kanso-HowToAnimateSVG)" >> "$META"
printf 'attr\tusr/bin/HowToAnimateSVG\tBEOS:TYPE\t4d494d53\t%s\n' \
	"$(hex application/x-vnd.be-elfexecutable)" >> "$META"
"$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh" --stage "$S" --append "$META" --readelf "$TOOL-readelf" --origin "$HERE"
"$KPAC" create --stage "$S" --meta "$META" --output "$OUT/$NAME-$VERSION-x86_64.kpac"
ls -l "$OUT/$NAME-$VERSION-x86_64.kpac"
