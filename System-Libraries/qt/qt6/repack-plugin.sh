#!/bin/sh
# Make a new qt6-base package from the published one with a rebuilt
# libqhaiku.so. Qt itself is not touched.
#
#   QT_KPAC=/path/to/qt6-base-6.10.3-x86_64.kpac \
#   OUT=/path/to/qt6-base-6.10.3.2-x86_64.kpac ./repack-plugin.sh
#
# Needs a Kanso OS checkout with its build folder (KANSO_OS_DIR), the
# buildroot host tools (KANSO_BR) and the Qt headers and moc that
# build-qtbase.sh installs (QTBASE_PREFIX). The plug-in is compiled with the
# SDK compiler and linked against the libraries in the package.
set -eu

VERSION=6.10.3.2
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STORE=$(CDPATH= cd -- "$ROOT/../../.." && pwd)
QT_KPAC=${QT_KPAC:?set QT_KPAC to the published qt6-base package}
OUT=${OUT:?set OUT to the package to write}
KANSO_OS_DIR=${KANSO_OS_DIR:-$HOME/kanso-wt/main}
BR=${KANSO_BR:-$HOME/kanso-br}/host
PREFIX=${QTBASE_PREFIX:-$HOME/kanso-qt/install}
KPAC=${KPAC:-$KANSO_OS_DIR/build/src/kanso/tools/kpac/kpac}
GL=${GL_LIB_DIR:-/usr/lib/x86_64-linux-gnu}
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
# The sysroot has no OpenGL headers. Take only those from the build PC.
ln -s /usr/include/GL "$WORK/gl/GL"
ln -s /usr/include/KHR "$WORK/gl/KHR"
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
	"$GL/libGLX.so.0" "$GL/libOpenGL.so.0" "$Q/lib/libQt6Core.so.6"
"$STRIP" --strip-unneeded libqhaiku.so
"$BR/bin/patchelf" --set-rpath '$ORIGIN:$ORIGIN/../../lib' libqhaiku.so

# The new plug-in may not need a symbol the published one did not, and may
# not lose one that it had. Kanso or Qt may lack the first kind.
abi() { nm -D "$1" | awk '{ print $(NF-1), $NF }' | sort; }
abi "$Q/plugins/platforms/libqhaiku.so" > "$WORK/old"
abi libqhaiku.so > "$WORK/new"
if diff "$WORK/old" "$WORK/new" | grep -E '^(> U|< [^U])' >&2; then
	echo "repack-plugin: these symbols differ from the published plug-in" >&2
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
