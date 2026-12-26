#!/bin/sh
# Pack the guest LocalSend launcher and module into an unsigned .kpac.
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

BIN=${LOCALSEND_BIN:-$TMP/LocalSend}
MOD=${LOCALSEND_SO:-$TMP/LocalSend.so}
STAGE=${LOCALSEND_STAGE:-$TMP/localsend-kpac-stage}
OUTDIR=${LOCALSEND_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=localsend
VERSION=1.6.0

[ -f "$BIN" ] && [ -f "$MOD" ] || {
	echo "pack-kpac: missing $BIN or $MOD" >&2
	exit 1
}
command -v "$KPAC" >/dev/null 2>&1 || { echo "pack-kpac: kpac not found" >&2; exit 1; }
[ -x "$STRIP" ] || { echo "pack-kpac: strip not found" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/LocalSend"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/LocalSend.so"
chmod 755 "$STAGE/usr/bin/LocalSend" "$STAGE/usr/lib/kanso/apps/LocalSend.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/LocalSend" "$STAGE/usr/lib/kanso/apps/LocalSend.so"

SIG=$(printf '%s' 'application/x-vnd.LocalSend' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Share files with devices on your LAN\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net yes\n'
	printf 'applet\tInternet & Networking\tLocalSend\t/usr/bin/LocalSend\n'
	printf 'attr\tusr/bin/LocalSend\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/LocalSend\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/LocalSend\tBEOS:APP_FLAGS\t4c4f4e47\t04000000\n'
} > "$META"

"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Internet-Networking/localsend" \
	--private-dir usr/lib/kanso/apps

KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
ls -lh "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
