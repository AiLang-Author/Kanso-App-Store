#!/bin/sh
# Make a new qt6-base package from the published one with a rebuilt
# libqhaiku.so. Qt itself is not touched.
#
#   QT_KPAC=/path/to/qt6-base-6.10.3.3-x86_64.kpac \
#   OUT=/path/to/qt6-base-6.10.3.4-x86_64.kpac ./repack-plugin.sh
#
# Needs a Kanso OS checkout with its build folder (KANSO_OS_DIR), the
# buildroot host tools (KANSO_BR) and the Qt headers and moc that
# build-qtbase.sh installs (QTBASE_PREFIX). The plug-in is compiled with the
# SDK compiler and linked against the libraries in the package.
set -eu
export LC_ALL=C

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=$(sed -n 's/^VERSION=//p' "$ROOT/../build.sh")
[ -n "$VERSION" ] || { echo "repack-plugin: no VERSION in build.sh" >&2; exit 1; }
STORE=$(CDPATH= cd -- "$ROOT/../../.." && pwd)
QT_KPAC=${QT_KPAC:?set QT_KPAC to the published qt6-base package}
OUT=${OUT:?set OUT to the package to write}
KANSO_OS_DIR=${KANSO_OS_DIR:-$HOME/kanso-wt/main}
BR=${KANSO_BR:-$HOME/kanso-br}/host
PREFIX=${QTBASE_PREFIX:-$HOME/kanso-qt/install}
KPAC=${KPAC:-$KANSO_OS_DIR/build/src/kanso/tools/kpac/kpac}
JOBS=${JOBS:-5}
QTV=6.10.3

CXX=$BR/bin/x86_64-buildroot-linux-gnu-g++
STRIP=$BR/bin/x86_64-buildroot-linux-gnu-strip
SYSROOT=$BR/x86_64-buildroot-linux-gnu/sysroot
for f in "$CXX" "$KPAC" "$PREFIX/libexec/moc" "$QT_KPAC"; do
	[ -e "$f" ] || { echo "repack-plugin: missing $f" >&2; exit 1; }
done

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
STAGE=$WORK/stage
O=$WORK/obj
mkdir -p "$STAGE" "$O" "$WORK/gl"
"$KPAC" extract --dest "$STAGE" "$QT_KPAC" > /dev/null
"$KPAC" info "$QT_KPAC" > "$WORK/info"
Q=$STAGE/usr/lib/kanso/lib/qt6-base
[ -f "$Q/plugins/platforms/libqhaiku.so" ] || {
	echo "repack-plugin: no libqhaiku.so in $QT_KPAC" >&2; exit 1; }

# SSE2 is the ceiling, as in build-qtbase.sh.
SSE2_MAX="-march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed"
K=$KANSO_OS_DIR/src/kanso
INC="-I$O -I$ROOT/platform -I$ROOT/3rdparty/simplecrypt -I$K/libs/include -I$K/libs/include/flat"
for k in support app interface storage locale textencoding shared translation \
	tracker network media; do
	INC="$INC -I$K/kits/$k"
done
INC="$INC -I$K/libs/libkanso -isystem $PREFIX/include"
for m in Core Gui Widgets; do
	i=$PREFIX/include/Qt$m
	INC="$INC -isystem $i -isystem $i/$QTV -isystem $i/$QTV/Qt$m"
done
# The sysroot has no OpenGL or EGL headers. Take only those from the build PC.
ln -s /usr/include/GL "$WORK/gl/GL"
ln -s /usr/include/KHR "$WORK/gl/KHR"
ln -s /usr/include/EGL "$WORK/gl/EGL"
INC="$INC -isystem $SYSROOT/usr/include/freetype2 -idirafter $WORK/gl"
MOCINC=$(echo "$INC" | sed 's/-isystem /-I/g; s/-idirafter /-I/g')
DEFS="-DQT_CORE_LIB -DQT_GUI_LIB -DQT_WIDGETS_LIB -DQT_NO_DEBUG -DNDEBUG -Dqhaiku_EXPORTS"

cd "$O"
cp "$ROOT/platform/haiku.json" .
for h in "$ROOT"/platform/*.h; do
	if grep -q "Q_OBJECT\|Q_GADGET" "$h"; then
		"$PREFIX/libexec/moc" $DEFS $MOCINC "$h" -o "moc_$(basename "$h" .h).cpp"
	fi
done
for c in "$ROOT"/platform/*.cpp; do
	b=$(basename "$c" .cpp)
	if grep -q "include \"$b.moc\"" "$c"; then
		"$PREFIX/libexec/moc" $DEFS $MOCINC "$c" -o "$b.moc"
	fi
done
ls "$ROOT"/platform/*.cpp "$ROOT"/3rdparty/simplecrypt/simplecrypt.cpp \
	"$O"/moc_*.cpp > sources.txt
export CXX
export FLAGS="-O3 -std=gnu++17 -fPIC -Wno-multichar -w $SSE2_MAX $DEFS $INC"
xargs -P "$JOBS" -n 1 sh -c '$CXX $FLAGS -c "$1" -o "$(basename "$1" .cpp).o"' sh \
	< sources.txt
"$CXX" -shared -o libqhaiku.so ./*.o -Wl,--allow-shlib-undefined \
	-L"$KANSO_OS_DIR/build/kanso-lib" \
	-L"$KANSO_OS_DIR/build/src/kanso/libs/libkanso" \
	-lfreetype -lfontconfig -lbe -ltracker -lkanso \
	"$Q/lib/libQt6Widgets.so.6" "$Q/lib/libQt6Gui.so.6" \
	"$Q/lib/libQt6Core.so.6"
"$STRIP" --strip-unneeded libqhaiku.so
"$BR/bin/patchelf" --set-rpath '$ORIGIN:$ORIGIN/../../lib' libqhaiku.so

# Whatever the new plug-in needs and the published one did not has to be in
# this package or in the base system. And it may not lose a function that the
# published one had, apart from its own OpenGL class. The compiler's copies of
# inline functions from Qt's headers (weak symbols) do not count as its own.
defined() { nm -D --defined-only "$@" 2> /dev/null | awk 'NF >= 3 { print $NF }' \
	| sed 's/@@/@/' | sort -u; }
functions() { nm -D --defined-only "$1" | awk '$(NF-1) != "W" && $(NF-1) != "V" { print $NF }' \
	| sort -u; }
needed() { nm -D --undefined-only "$1" | awk '$(NF-1) == "U" { print $NF }' | sort -u; }
OLD=$Q/plugins/platforms/libqhaiku.so
needed "$OLD" > "$WORK/old.needed"
needed libqhaiku.so > "$WORK/new.needed"
defined "$Q"/lib/*.so.* "$BR"/../target/lib/*.so* "$BR"/../target/usr/lib/*.so* \
	> "$WORK/provided"
comm -13 "$WORK/old.needed" "$WORK/new.needed" | comm -23 - "$WORK/provided" \
	> "$WORK/missing"
functions "$OLD" > "$WORK/old.defined"
defined libqhaiku.so > "$WORK/new.defined"
comm -23 "$WORK/old.defined" "$WORK/new.defined" \
	| grep -v -i 'osmesa\|QHaikuGLContext\|QHaikuNativeGLContext' > "$WORK/lost" || true
if [ -s "$WORK/missing" ] || [ -s "$WORK/lost" ]; then
	sed 's/^/repack-plugin: nothing provides /' "$WORK/missing" >&2
	sed 's/^/repack-plugin: no longer defined: /' "$WORK/lost" >&2
	exit 1
fi
install -m 755 libqhaiku.so "$Q/plugins/platforms/libqhaiku.so"

META=$WORK/meta
cat > "$META" << EOF
name qt6-base
version $VERSION
architecture x86_64
summary Qt 6 base libraries
kind lib
provides qt6-base = $VERSION
EOF
tr '\t' ' ' < "$WORK/info" | grep -E '^(requires|provides so:)' >> "$META"
python3 -I "$STORE/App-Store-Scripts-Tools-Packager/kpac-origin.py" write \
	--folder "$ROOT/.." --stage "$STAGE" --append "$META"
rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | grep -v "^member"
ls -l "$OUT"
