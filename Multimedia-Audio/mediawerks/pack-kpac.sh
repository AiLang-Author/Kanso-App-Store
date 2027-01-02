#!/bin/sh
# Stage MediaWerks with its engine and write an unsigned .kpac.
# Run the four engine-build steps and make first. Does not sign or publish.
#
# ENGINE_OUT            work folder of the build (default ~/kanso-mediawerks-out)
# KANSO_BR_OUT          buildroot output folder (strip, readelf, patchelf)
# KANSO_BASE_PROVIDES   list of the libraries Kanso OS itself has
# KANSO_REPO_PROVIDES   list of the libraries the store's library packages have
# KPAC                  kpac program (default: kpac on PATH)
# PACKAGE_REVISION      another last number, for a rebuild of the same version
#
# Everything lands in /usr/lib/kanso/mediawerks. The program finds the engine
# from its own place there, so /usr/bin/MediaWerks only starts it.
set -eu

HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STORE=$(CDPATH= cd -- "$HERE/../.." && pwd)
ENGINE_OUT=${ENGINE_OUT:-$HOME/kanso-mediawerks-out}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
CROSS=${CROSS:-$BR/host/bin/x86_64-buildroot-linux-gnu-}
PATCHELF=${PATCHELF:-$BR/host/bin/patchelf}
KPAC=${KPAC:-kpac}
P=$ENGINE_OUT/prefix
OUTDIR=$ENGINE_OUT/kpac
STAGE=$OUTDIR/stage
ROOT=$STAGE/usr/lib/kanso/mediawerks
NAME=mediawerks
VERSION=9.11.0.15
[ -z "${PACKAGE_REVISION:-}" ] || VERSION=9.11.0.$PACKAGE_REVISION

for f in "$P/bin/ardour-ui" "$P/bin/ardour-preview" "$P/share/ardour9" "$P/etc/ardour9"; do
	[ -e "$f" ] || { echo "pack-kpac: missing $f (build first)" >&2; exit 1; }
done
command -v "$KPAC" >/dev/null || { echo "pack-kpac: kpac not found" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$ROOT/bin" "$ROOT/lib" "$ROOT/share" "$ROOT/etc" "$STAGE/usr/bin"
cp "$P/bin/ardour-ui" "$ROOT/bin/MediaWerks"
cp "$P/bin/ardour-preview" "$ROOT/bin/"
cp -a "$P/lib/ardour9" "$ROOT/lib/"
[ ! -d "$P/lib/lv2" ] || cp -a "$P/lib/lv2" "$ROOT/lib/"
cp -a "$P/share/ardour9" "$ROOT/share/"
cp -a "$P/etc/ardour9" "$ROOT/etc/"
[ ! -d "$P/share/locale" ] || cp -a "$P/share/locale" "$ROOT/share/"
cp "$HERE/COPYING" "$ROOT/share/COPYING"
cp "$HERE/SOURCES" "$ROOT/share/SOURCES"

# Only the libraries something in the package asks for, by the name it asks.
# The rest of the prefix is build tools and headers.
# lib/libGL.so.1 and the X11 names are opened by plug-ins, not by us.
python3 - "$P/lib" "$ROOT" "${CROSS}readelf" <<'PY'
import os, re, shutil, subprocess, sys
prefix, root, readelf = sys.argv[1:]
lib = os.path.join(root, "lib")
def needed(path):
    out = subprocess.run([readelf, "-dW", path], capture_output=True, text=True).stdout
    return re.findall(r"\(NEEDED\).*\[(.*)\]", out)
have = set(os.listdir(os.path.join(lib, "ardour9")))
queue = []
for folder, _, names in os.walk(root):
    for name in names:
        path = os.path.join(folder, name)
        with open(path, "rb") as f:
            if f.read(4) == b"\x7fELF":
                queue.append(path)
extra = [n for n in os.listdir(prefix) if re.match(r"lib(GL|X[A-Za-z]*)\.so\.\d+$", n)]
def take(name):
    source = os.path.join(prefix, name)
    target = os.path.join(lib, name)
    if name in have or os.path.exists(target) or not os.path.exists(source):
        return
    shutil.copy(os.path.realpath(source), target)
    queue.append(target)
for name in extra:
    take(name)
while queue:
    for name in needed(queue.pop()):
        take(name)
PY

find "$ROOT" -type f | while read -r f; do
	[ "$(head -c 4 "$f" | od -An -tx1 | tr -d ' ')" = 7f454c46 ] || continue
	chmod u+w "$f"
	"${CROSS}strip" --strip-unneeded "$f"
	up=$(python3 -c 'import os, sys; print(os.path.relpath(sys.argv[1], os.path.dirname(sys.argv[2])))' "$ROOT/lib" "$f")
	"$PATCHELF" --force-rpath --set-rpath "\$ORIGIN/$up/ardour9:\$ORIGIN/$up" "$f"
done

"${CROSS}gcc" -O2 -s -Wall -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/MediaWerks" "$HERE/launcher.c"
chmod 755 "$STAGE/usr/bin/MediaWerks"

# The identity and the icon go into the programs. Kanso writes the attributes
# of /usr/bin anew from there, and drops what it does not find.
python3 -I - "$HERE/MediaWerks.hvif" > "$OUTDIR/MediaWerks.rdef" <<'PY'
import sys
print('resource app_signature "application/x-vnd.kanso-mediawerks";')
print('resource vector_icon $"%s";' % open(sys.argv[1], "rb").read().hex().upper())
PY
"$BR/host/bin/kanso-rc" -o "$OUTDIR/MediaWerks.rsrc" "$OUTDIR/MediaWerks.rdef"
for each in "$STAGE/usr/bin/MediaWerks" "$ROOT/bin/MediaWerks"; do
	"${CROSS}objcopy" --add-section ".kanso.rsrc=$OUTDIR/MediaWerks.rsrc" \
		--set-section-flags .kanso.rsrc=readonly,noload "$each"
done

# The same as attributes.
ICON=$(od -An -v -tx1 "$HERE/MediaWerks.hvif" | tr -d ' \n')
SIG=$(printf %s application/x-vnd.kanso-mediawerks | od -An -tx1 | tr -d ' \n')
META=$OUTDIR/$NAME-$VERSION.meta
cat > "$META" <<END
name $NAME
version $VERSION
architecture x86_64
summary Digital audio workstation with the Ardour engine
kind app
net no
provides $NAME = $VERSION
requires kanso_base >= 2026.4
applet	Graphics & Media	MediaWerks	/usr/bin/MediaWerks
attr	usr/bin/MediaWerks	BEOS:APP_SIG	4d494d53	$SIG
attr	usr/bin/MediaWerks	BEOS:ICON	5649434e	$ICON
attr	usr/lib/kanso/mediawerks/bin/MediaWerks	BEOS:APP_SIG	4d494d53	$SIG
attr	usr/lib/kanso/mediawerks/bin/MediaWerks	BEOS:ICON	5649434e	$ICON
END
"$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh" --stage "$STAGE" --append "$META" \
	--readelf "${CROSS}readelf" --private-dir usr/lib/kanso/mediawerks --origin "$HERE"

FILE=$OUTDIR/$NAME-$VERSION-x86_64.kpac
rm -f "$FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$FILE"
ls -lh "$FILE"
echo "pack-kpac: unsigned $FILE"
