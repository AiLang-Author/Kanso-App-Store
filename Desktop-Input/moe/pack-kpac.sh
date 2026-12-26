#!/bin/sh
# Pack the guest Moe launcher and module. Does not sign.
# This build is the window sitter. Chat does not call Claude.
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}
TMP=${TMPDIR:-/tmp}
BIN=${MOE_BIN:-$TMP/Moe-AI}
MOD=${MOE_SO:-$TMP/Moe-AI.so}
PNG=${MOE_PNG:-$(CDPATH= cd -- "$(dirname "$0")" && pwd)/mascots/moe.png}
STAGE=${MOE_STAGE:-$TMP/moe-kpac-stage}
OUTDIR=${MOE_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=moe
VERSION=2.0.0
[ -f "$BIN" ] && [ -f "$MOD" ] && [ -f "$PNG" ] || {
	echo "pack-kpac: missing $BIN, $MOD, or $PNG" >&2
	exit 1
}
rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" \
	"$STAGE/usr/share/kanso/Moe-AI/mascots" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/Moe-AI"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/Moe-AI.so"
cp -a "$PNG" "$STAGE/usr/share/kanso/Moe-AI/mascots/moe.png"
chmod 755 "$STAGE/usr/bin/Moe-AI" "$STAGE/usr/lib/kanso/apps/Moe-AI.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/Moe-AI" \
	"$STAGE/usr/lib/kanso/apps/Moe-AI.so"
SIG=$(printf '%s' 'application/x-vnd.atomozero.Moe-AI' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Desktop mascot that sits on the active window\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net no\n'
	printf 'applet\tDesktop applets\tMoe-AI\t/usr/bin/Moe-AI\n'
	printf 'attr\tusr/bin/Moe-AI\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/Moe-AI\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/Moe-AI\tBEOS:APP_FLAGS\t4c4f4e47\t06000000\n'
} > "$META"
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Desktop-Input/moe" --private-dir usr/lib/kanso/apps
KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
