#!/bin/bash
# Stage the rktuner LV2 bundle and write an unsigned .kpac.
# Does not sign or publish. There is no Deskbar app in this package.
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
TMP=${TMPDIR:-/tmp}

BUNDLE="${RKTUNER_BUNDLE:-$OS/build/ports/rktuner/rktuner.lv2}"
KANSO_BUILD="${KANSO_BUILD:-$OS/build}"
STAGE="${RKTUNER_STAGE:-$TMP/rktuner-kpac-stage}"
OUT="${RKTUNER_KPAC_OUT:-$OS/build/kpac/rktuner-1.0.0-x86_64.kpac}"
KPAC="${KPAC:-/usr/local/bin/kpac}"
PATCHELF="${PATCHELF:-$(command -v patchelf || true)}"
if [[ -z "$PATCHELF" && -x $BR/host/bin/patchelf ]]; then
	PATCHELF=$BR/host/bin/patchelf
fi
META="$STAGE.kpacmeta"
PRIV="$STAGE/usr/lib/kanso/rktuner"

if [[ ! -f "$BUNDLE/rktuner.so" || ! -f "$BUNDLE/rktuner_ui.so" ]]; then
	echo "missing $BUNDLE" >&2
	exit 1
fi
if [[ -z "$PATCHELF" || ! -x "$PATCHELF" ]]; then
	echo "patchelf not found" >&2
	exit 1
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/lib/kanso/add-ons/media/LV2" "$PRIV"
cp -a "$BUNDLE" "$STAGE/usr/lib/kanso/add-ons/media/LV2/rktuner.lv2"
DSP="$STAGE/usr/lib/kanso/add-ons/media/LV2/rktuner.lv2/rktuner.so"
UI="$STAGE/usr/lib/kanso/add-ons/media/LV2/rktuner.lv2/rktuner_ui.so"
chmod 755 "$DSP" "$UI"

# Same MIBenum clash as DRUMku: Kasen.so and the system libtranslation.so
# both free one character-set table. The UI keeps a -Bsymbolic private copy.
install_private_translation() {
	local trans="$KANSO_BUILD/src/kanso/kits/translation/libkanso_translation.a"
	local text="$KANSO_BUILD/src/kanso/kits/textencoding/libkanso_textencoding.a"
	local ver="$KANSO_BUILD/kanso-symbol-versions.ver"
	local anchor="$KANSO_BUILD/CMakeFiles/kanso_translation_so.dir/cmake/kanso_shared_anchor.cpp.o"
	local catalog="$KANSO_BUILD/CMakeFiles/kanso_translation_so.dir/src/kanso/kits/locale/CatalogStub.cpp.o"
	local icon="$KANSO_BUILD/src/kanso/kits/shared/CMakeFiles/kanso_shared.dir/IconButton.cpp.o"
	local bmp="$KANSO_BUILD/src/kanso/kits/shared/CMakeFiles/kanso_shared.dir/BitmapButton.cpp.o"
	for f in "$trans" "$text" "$ver" "$anchor" "$catalog" "$icon" "$bmp" \
		"$KANSO_BUILD/kanso-lib/libbe.so" "$KANSO_BUILD/src/kanso/libs/libkanso/libkanso.so"; do
		if [[ ! -f "$f" ]]; then
			echo "missing $f" >&2
			exit 1
		fi
	done
	/usr/bin/c++ -fPIC -shared -Wl,-z,defs -Wl,-Bsymbolic \
		-Wl,--version-script="$ver" \
		-Wl,--whole-archive "$trans" "$text" -Wl,--no-whole-archive \
		-Wl,-soname,libtranslation.so \
		-o "$PRIV/libtranslation.so" \
		"$anchor" "$catalog" \
		-Wl,-rpath,'$ORIGIN' \
		"$KANSO_BUILD/kanso-lib/libbe.so" \
		"$KANSO_BUILD/src/kanso/libs/libkanso/libkanso.so" \
		-licui18n -licuuc -licudata \
		"$icon" "$bmp"
	if ! readelf -d "$PRIV/libtranslation.so" | grep -q 'SYMBOLIC'; then
		echo "libtranslation.so is not symbolic" >&2
		exit 1
	fi
	"$PATCHELF" --set-rpath '$ORIGIN' "$PRIV/libtranslation.so"
	chmod 755 "$PRIV/libtranslation.so"
}

skip() {
	case "$1" in
		libc.so.6|libm.so.6|libmvec.so.1|libdl.so.2|libpthread.so.0|librt.so.1|libbe.so|libkanso.so)
			return 0 ;;
		ld-linux-*)
			return 0 ;;
	esac
	return 1
}

find_soname() {
	ldconfig -p | awk -v s="$1" '$1 == s && $0 ~ /x86-64/ { print $NF; exit }'
}

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
queue="$work/q"
seen="$work/seen"
touch "$queue" "$seen"
install_private_translation
echo libtranslation.so >> "$seen"
echo "$PRIV/libtranslation.so" >> "$queue"
echo "$DSP" >> "$queue"
echo "$UI" >> "$queue"

while [[ -s "$queue" ]]; do
	bin=$(head -n 1 "$queue")
	tail -n +2 "$queue" > "$queue.next"
	mv "$queue.next" "$queue"
	readelf -d "$bin" | awk '/NEEDED/ { gsub(/[\[\]]/, "", $5); print $5 }' > "$work/need"
	while IFS= read -r soname; do
		[[ -z "$soname" ]] && continue
		if grep -qxF "$soname" "$seen"; then
			continue
		fi
		echo "$soname" >> "$seen"
		if skip "$soname"; then
			continue
		fi
		src=$(find_soname "$soname")
		if [[ -z "$src" || ! -e "$src" ]]; then
			echo "cannot find $soname" >&2
			exit 1
		fi
		real=$(readlink -f "$src")
		cp -a "$real" "$PRIV/$soname"
		chmod 755 "$PRIV/$soname"
		class=$(readelf -h "$PRIV/$soname" | awk '/Class:/ { print $2; exit }')
		if [[ "$class" != ELF64 ]]; then
			echo "$soname from $real is $class, want ELF64" >&2
			exit 1
		fi
		"$PATCHELF" --set-rpath '$ORIGIN' "$PRIV/$soname"
		echo "$PRIV/$soname" >> "$queue"
	done < "$work/need"
done

# lv2 dir -> LV2 -> media -> add-ons -> kanso
"$PATCHELF" --set-rpath '$ORIGIN/../../../../rktuner' "$DSP"
"$PATCHELF" --set-rpath '$ORIGIN/../../../../rktuner' "$UI"

cat > "$META" <<'EOF'
name rktuner
version 1.0.0
architecture x86_64
summary Chromatic tuner for Kasen
provides rktuner = 1.0.0
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/rktuner" \
	--private-dir usr/lib/kanso/rktuner --private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | awk 'NR==1 || /signature/'
echo "unsigned $OUT"
