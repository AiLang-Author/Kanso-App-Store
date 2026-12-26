#!/bin/sh
# Pack the guest Atomo123 launcher and module. Does not sign.
# The spreadsheet engine is Sum-It, BSD 4-clause with the advertising
# clause. The notice file in this package carries that acknowledgement.
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}
TMP=${TMPDIR:-/tmp}
BIN=${ATOMO123_BIN:-$TMP/Atomo123}
MOD=${ATOMO123_SO:-$TMP/Atomo123.so}
STAGE=${ATOMO123_STAGE:-$TMP/atomo123-kpac-stage}
OUTDIR=${ATOMO123_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=atomo123
VERSION=0.9.1
[ -f "$BIN" ] && [ -f "$MOD" ] || { echo "pack-kpac: missing $BIN or $MOD" >&2; exit 1; }
rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" \
	"$STAGE/usr/share/doc/atomo123" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/Atomo123"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/Atomo123.so"
chmod 755 "$STAGE/usr/bin/Atomo123" "$STAGE/usr/lib/kanso/apps/Atomo123.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/Atomo123" \
	"$STAGE/usr/lib/kanso/apps/Atomo123.so"
cat > "$STAGE/usr/share/doc/atomo123/NOTICE" << 'EOF'
Atomo123
Copyright (c) 2026 Andrea Bernardi
The user interface is under the MIT license.

The spreadsheet engine is derived from Sum-It,
Copyright 1996-2000 Hekkelman Programmatuur B.V.
This product includes software developed by Hekkelman Programmatuur B.V.
The engine remains under the BSD 4-clause license with the advertising clause.
EOF
SIG=$(printf '%s' 'application/x-vnd.Atomo-Atomo123' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Office spreadsheet and formula calc\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net no\n'
	printf 'applet\tProductivity\tAtomo123\t/usr/bin/Atomo123\n'
	printf 'attr\tusr/bin/Atomo123\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/Atomo123\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/Atomo123\tBEOS:APP_FLAGS\t4c4f4e47\t00000000\n'
} > "$META"
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Productivity-Office/atomo123" --private-dir usr/lib/kanso/apps
KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
