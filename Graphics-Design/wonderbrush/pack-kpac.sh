#!/bin/sh
# Pack the guest WonderBrush launcher and module into an unsigned .kpac.
# Does not sign and does not publish.
#
#   pack-kpac.sh
#
# Defaults are the side-build binaries in /tmp. The module is stripped in
# the stage copy. The running guest keeps the copy it already has.
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}
TMP=${TMPDIR:-/tmp}

BIN=${WONDERBRUSH_BIN:-$TMP/WonderBrush}
MOD=${WONDERBRUSH_SO:-$TMP/WonderBrush.so}
STAGE=${WONDERBRUSH_STAGE:-$TMP/wonderbrush-kpac-stage}
OUTDIR=${WONDERBRUSH_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=wonderbrush
VERSION=2.1.2

[ -f "$BIN" ] && [ -f "$MOD" ] || {
	echo "pack-kpac: missing $BIN or $MOD" >&2
	exit 1
}
command -v "$KPAC" >/dev/null 2>&1 || { echo "pack-kpac: kpac not found" >&2; exit 1; }
[ -x "$STRIP" ] || { echo "pack-kpac: strip not found" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/WonderBrush"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/WonderBrush.so"
chmod 755 "$STAGE/usr/bin/WonderBrush" "$STAGE/usr/lib/kanso/apps/WonderBrush.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/WonderBrush" "$STAGE/usr/lib/kanso/apps/WonderBrush.so"

SIG=$(printf '%s' 'application/x.vnd-YellowBites.WonderBrush' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Paint and illustration\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net no\n'
	printf 'applet\tGraphics & Media\tWonderBrush\t/usr/bin/WonderBrush\n'
	printf 'attr\tusr/bin/WonderBrush\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/WonderBrush\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/WonderBrush\tBEOS:APP_FLAGS\t4c4f4e47\t01000000\n'
} > "$META"

"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Graphics-Design/wonderbrush" \
	--private-dir usr/lib/kanso/apps

KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
ls -lh "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
