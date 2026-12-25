#!/bin/sh
# Stage the sandbox Ardour runtime and write an unsigned .kpac plus a
# source tarball. Does not sign and does not publish.
#
#   pack-kpac.sh
#
# The binary, private libraries, and the X11 shim come from the sandbox
# prefix. Library rpaths are rewritten to $ORIGIN so the package does not
# keep the sandbox path. Install lands at /usr/bin/Ardour and
# /usr/lib/kanso/ardour, which is the app-package layout.
set -eu

PREFIX=${ARDOUR_PREFIX:-/data/sandboxes/ardour/prefix}
SRC_TAR=${ARDOUR_SRC_TAR:-/data/sandboxes/ardour/work/src/Ardour-9.11.0.tar.bz2}
STAGE=${ARDOUR_STAGE:-/data/sandboxes/ardour/kpac-stage}
OUTDIR=${ARDOUR_KPAC_OUT:-/data/sandboxes/ardour/kpac}
KPAC=${KPAC:-kpac}
PATCHELF=${PATCHELF:-/data/sandboxes/ardour/prefix/bin/patchelf}
ROOT="$STAGE/usr/lib/kanso/ardour"
NAME=ardour
VERSION=9.11.0

[ -x "$PREFIX/lib/ardour9/ardour-9.11.0" ] || {
	echo "pack-kpac: missing $PREFIX/lib/ardour9/ardour-9.11.0" >&2
	exit 1
}
[ -x "$PATCHELF" ] || { echo "pack-kpac: patchelf not found" >&2; exit 1; }
command -v "$KPAC" >/dev/null 2>&1 || { echo "pack-kpac: kpac not found" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$ROOT/lib" "$ROOT/bin" "$ROOT/etc" "$ROOT/share" \
	"$STAGE/usr/bin" "$OUTDIR"

# Runtime tree. Headers, static archives, and the paint probe stay out.
# cp -a keeps the soname symlinks.
cd "$PREFIX/lib"
find . -type d ! -path './pkgconfig*' ! -path './cmake*' -print | while read -r d; do
	mkdir -p "$ROOT/lib/$d"
done
find . \( -type f -o -type l \) \
	! -name '*.a' ! -name '*.la' ! -name '*.pc' \
	! -name 'libkanso-probe.so' \
	! -path './pkgconfig/*' ! -path './cmake/*' \
	-print | while read -r f; do
	cp -a "$f" "$ROOT/lib/$f"
done
# lib64 holds the real aubio object. The lib/ soname link points at it.
if [ -d "$PREFIX/lib64" ]; then
	mkdir -p "$ROOT/lib64"
	find "$PREFIX/lib64" \( -type f -o -type l \) -name 'lib*.so*' -print | while read -r f; do
		cp -a "$f" "$ROOT/lib64/$(basename "$f")"
	done
fi
cd /tmp

cp -a "$PREFIX/share/ardour9" "$ROOT/share/ardour9"
cp -a "$PREFIX/etc/ardour9" "$ROOT/etc/ardour9"

cat > "$ROOT/etc/fonts.conf" <<'EOF'
<?xml version="1.0"?>
<fontconfig>
  <dir>/usr/share/fonts</dir>
  <dir>/usr/lib/kanso/ardour/share/ardour9</dir>
</fontconfig>
EOF

cat > "$ROOT/bin/ffmpeg_harvid" <<'EOF'
#!/bin/sh
ROOT=/usr/lib/kanso/ardour
exec "$ROOT/lib/ffmpeg-mp3/ffmpeg" "$@"
EOF
cat > "$ROOT/bin/ffprobe_harvid" <<'EOF'
#!/bin/sh
ROOT=/usr/lib/kanso/ardour
exec "$ROOT/lib/ffmpeg-mp3/ffprobe" "$@"
EOF
chmod 755 "$ROOT/bin/ffmpeg_harvid" "$ROOT/bin/ffprobe_harvid"

cat > "$STAGE/usr/bin/Ardour" <<'EOF'
#!/bin/sh
ROOT=/usr/lib/kanso/ardour
export FONTCONFIG_FILE="$ROOT/etc/fonts.conf"
export GDK_NO_XSETTINGS=1
export GTK_PATH="$ROOT/etc/ardour9:$ROOT/lib/ardour9"
export ARDOUR_DATA_PATH="$ROOT/share/ardour9"
export ARDOUR_CONFIG_PATH="$ROOT/etc/ardour9"
export ARDOUR_DLL_PATH="$ROOT/lib/ardour9"
export VAMP_PATH="$ROOT/lib/ardour9/vamp"
export UBUNTU_MENUPROXY=""
export ARDOUR_SELF=ardour9
export ARDOUR_ALSA_DEVICE=default
export ARDOUR_ALSA_DEBUG=512
export PATH="$ROOT/bin:$PATH"
exec "$ROOT/lib/ardour9/ardour-9.11.0" "$@"
EOF
chmod 755 "$STAGE/usr/bin/Ardour"

echo "pack-kpac: stripping"
find "$ROOT" -type f -print | while read -r f; do
	if readelf -h "$f" >/dev/null 2>&1; then
		strip --strip-unneeded "$f" || true
	fi
done

echo "pack-kpac: rpath"
python3 - "$ROOT" "$PATCHELF" <<'PY'
import os, subprocess, sys
root, patchelf = sys.argv[1:]
lib = os.path.join(root, "lib")
ardour = os.path.join(lib, "ardour9")
for dirpath, _, names in os.walk(root):
    for name in names:
        path = os.path.join(dirpath, name)
        if os.path.islink(path):
            continue
        try:
            with open(path, "rb") as fh:
                if fh.read(4) != b"\x7fELF":
                    continue
        except OSError:
            continue
        rel_lib = os.path.relpath(lib, dirpath)
        rel_ardour = os.path.relpath(ardour, dirpath)
        rpath = ":".join(
            "$ORIGIN/" + rel if rel != "." else "$ORIGIN"
            for rel in (rel_lib, rel_ardour)
        )
        subprocess.check_call(
            [patchelf, "--set-rpath", rpath, path],
            stdout=subprocess.DEVNULL)
        print(path, rpath)
PY

SIG=$(printf '%s' 'application/x-vnd.kanso-ardour' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
cat > "$META" <<EOF
name $NAME
version $VERSION
architecture x86_64
summary Digital audio workstation
kind app
net no
provides $NAME = $VERSION
requires kanso_base >= 2026.4
applet	Graphics & Media	Ardour	/usr/bin/Ardour
attr	usr/bin/Ardour	BEOS:APP_SIG	4d494d53	$SIG
EOF

DEPS=${KANSO_DEPS:-$HOME/kanso-wt/main/scripts/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --private-dir usr/lib/kanso/ardour

KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
echo "pack-kpac: creating $KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"

# Source beside the package: upstream tarball plus this port.
SRCROOT="$OUTDIR/srcpack/ardour-$VERSION"
rm -rf "$OUTDIR/srcpack"
mkdir -p "$SRCROOT/kanso"
cp -a "$SRC_TAR" "$SRCROOT/Ardour-$VERSION.tar.bz2"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
cp -a "$SCRIPT_DIR/ardour-$VERSION.recipe" "$SRCROOT/kanso/"
cp -a "$SCRIPT_DIR/pack-kpac.sh" "$SRCROOT/kanso/"
SRCTAR="$OUTDIR/$NAME-$VERSION-src.tar.gz"
tar -C "$OUTDIR/srcpack" -cf - "ardour-$VERSION" | gzip -c > "$SRCTAR"
rm -rf "$OUTDIR/srcpack"
ls -lh "$KPAC_FILE" "$SRCTAR"
echo "pack-kpac: unsigned $KPAC_FILE"
