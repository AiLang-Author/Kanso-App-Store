#!/bin/bash
# Pack the result of build.sh as an unsigned kanso-sdk .kpac.
# Does not sign or publish.
#
# OUT                   work folder of build.sh (default ~/kanso-sdk-out)
# KANSO_OS_DIR          Kanso OS checkout, for the Kanso headers and examples
# BR_OUT                buildroot output folder (readelf)
# KANSO_BASE_PROVIDES   list of the libraries Kanso OS itself has
# KPAC                  kpac program (default: kpac on PATH)
# VERSION               package version (default 2.0.3)
STORE_CATEGORY=Development-Engineering
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../.." && pwd)
OUT=${OUT:-$HOME/kanso-sdk-out}
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
READELF=${BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-readelf
KPAC=${KPAC:-kpac}
VERSION=${VERSION:-2.0.3}
FILES=$HERE/buildroot/package/kanso-sdk
T=x86_64-buildroot-linux-gnu
S=$OUT/kpac/stage

for s in gcc runtime binutils make cmake ninja perl; do
	[ -e "$OUT/done/$s" ] || { echo "pack-kpac: $s is not built, run build.sh" >&2; exit 1; }
done
rm -rf "$OUT/kpac"; mkdir -p "$S"
cp -a "$OUT/stage/usr" "$S/usr"
U=$S/usr

# Not needed to compile, or a second copy of a program in /usr/bin.
rm -rf "$U/$T" "$U"/share/{info,man,doc,aclocal,emacs,vim,bash-completion} "$U/lib/bfd-plugins" \
	"$U/share/kanso/sdk"/{info,man,doc}
rm -f "$U"/lib/*.la "$U"/lib/lib{bfd,opcodes,ctf,ctf-nobfd,sframe}.a "$U"/lib/libfl* "$U"/lib/libpkgconf* "$U"/lib/libcc1*
rm -rf "$U/lib/pkgconfig"
find "$U" -name '*.la' -delete
rm -f "$U/bin/$T-gcc-13.2.0" "$U/bin/perl5.38.2"
for f in "$U/bin/$T"-*; do ln -sfn "${f##*/"$T"-}" "$f"; done
ln -sfn g++ "$U/bin/c++"
# Perl remembers the cross compiler it was built with. On Kanso that is gcc.
chmod -R u+w "$U/lib/kanso/sdk/perl5"
{ grep -rlI "/$T-" "$U/lib/kanso/sdk/perl5/arch" || true; } | xargs -r sed -i -E "s|/[^ '\"]*/$T-||g"
# Strip any remaining build-machine paths from perl config.
for f in "$U"/lib/kanso/sdk/perl5/arch/{Config.pm,Config_heavy.pl,CORE/config.h}; do
	[ -f "$f" ] && sed -i -E "s|/home/bob/[^ '\"]*||g" "$f"
done
# A glibc header copied by GCC's build. The real one is in /usr/include.
rm -f "$U/lib/gcc/$T/13.2.0/include-fixed/pthread.h"
# Two names of one file: keep the first and link the second to it.
ln -sfn ld.bfd "$U/bin/ld"

# The system lists its headers for programs written for Kanso here.
mkdir -p "$U/include/kanso" "$U/lib/cmake/Kanso" "$U/lib/kanso" "$U/share/kanso/examples/selfhost" "$S/etc/profile.d"
cp -aL "$OS/src/kanso/libs/include/flat/." "$U/include/kanso/"
install -m644 "$FILES/KansoConfig.cmake" "$U/lib/cmake/Kanso/"
install -m644 "$FILES/kanso-sdk.cmake" "$U/share/kanso/"
install -m755 "$OS/scripts/kanso-jobs" "$U/lib/kanso/"
install -m644 "$FILES/profile.sh" "$S/etc/profile.d/kanso-sdk.sh"
cp -a "$OS"/tests/selfhost/{hello.c,hello.cpp,autotools,hello-kanso} "$U/share/kanso/examples/selfhost/"
for t in make cmake ninja; do
	mv "$U/bin/$t" "$U/bin/$t.kanso"; install -m755 "$FILES/wrap-$t" "$U/bin/$t"
done

mkdir -p "$U/share/kanso/kanso-sdk/licenses"
install -m644 "$HERE"/licenses/* "$U/share/kanso/kanso-sdk/licenses/"

# Not "kind cli". For that kind kpac-activate installs only the commands in
# usr/bin, so gcc cannot find cc1, the headers or the start files. Without a
# kind, the files go to their real places, which the installer allows for
# kanso-sdk.
META=$OUT/kpac/kanso-sdk.meta
cat > "$META" <<END
name kanso-sdk
version $VERSION
architecture x86_64
summary GCC 13.2 compiler and build tools for making programs on Kanso
net no
provides kanso-sdk = $VERSION
requires kanso_base >= 2026.4
END
"$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh" --stage "$S" --append "$META" --readelf "$READELF" --origin "$HERE"
FILE=$OUT/kpac/kanso-sdk-$VERSION-x86_64.kpac
"$KPAC" create --stage "$S" --meta "$META" --output "$FILE"
ls -lh "$FILE"
echo "pack-kpac: unsigned $FILE"
