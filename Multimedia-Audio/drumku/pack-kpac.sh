#!/bin/bash
# Stage DRUMku and write an unsigned .kpac. Does not sign or publish.
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
TMP=${TMPDIR:-/tmp}

ROOT="${DRUMKU_BUILD:-$OS/build/ports/drumku-host}"
KANSO_BUILD="${KANSO_BUILD:-$OS/build}"
BUNDLE="$ROOT/VST3/Release/DRUMku.vst3"
SO="$BUNDLE/Contents/x86_64-haiku/DRUMku.so"
APP="$ROOT/bin/Release/DRUMku"
STAGE="${DRUMKU_STAGE:-$TMP/drumku-kpac-stage}"
OUT="${DRUMKU_KPAC_OUT:-$OS/build/kpac/drumku-1.0.0-x86_64.kpac}"
KPAC="${KPAC:-/usr/local/bin/kpac}"
PATCHELF="${PATCHELF:-$(command -v patchelf || true)}"
if [[ -z "$PATCHELF" && -x $BR/host/bin/patchelf ]]; then
	PATCHELF=$BR/host/bin/patchelf
fi
META="$STAGE.kpacmeta"
PRIV="$STAGE/usr/lib/kanso/drumku"

if [[ ! -f "$SO" || ! -f "$APP" ]]; then
	echo "missing $SO or $APP" >&2
	exit 1
fi
if [[ -z "$PATCHELF" || ! -x "$PATCHELF" ]]; then
	echo "patchelf not found" >&2
	exit 1
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/add-ons/media/VST3" "$PRIV"
cp -a "$BUNDLE" "$STAGE/usr/lib/kanso/add-ons/media/VST3/DRUMku.vst3"
cp -a "$APP" "$STAGE/usr/bin/DRUMku"
INSTALLED_SO="$STAGE/usr/lib/kanso/add-ons/media/VST3/DRUMku.vst3/Contents/x86_64-haiku/DRUMku.so"
INSTALLED_APP="$STAGE/usr/bin/DRUMku"
chmod 755 "$INSTALLED_SO" "$INSTALLED_APP"

# Kasen.so already contains kanso_textencoding. The system libtranslation.so
# runs a second MIBenumArrayInitializer on that same pointer, and both
# destructors delete it when a scan helper exits. A -Bsymbolic private copy
# keeps its own table. libtracker needs libtranslation, so it has to come
# from this directory too, or the guest copy loads the system one first.
install_private_kits() {
	local trans="$KANSO_BUILD/src/kanso/kits/translation/libkanso_translation.a"
	local text="$KANSO_BUILD/src/kanso/kits/textencoding/libkanso_textencoding.a"
	local ver="$KANSO_BUILD/kanso-symbol-versions.ver"
	local anchor="$KANSO_BUILD/CMakeFiles/kanso_translation_so.dir/cmake/kanso_shared_anchor.cpp.o"
	local catalog="$KANSO_BUILD/CMakeFiles/kanso_translation_so.dir/src/kanso/kits/locale/CatalogStub.cpp.o"
	local icon="$KANSO_BUILD/src/kanso/kits/shared/CMakeFiles/kanso_shared.dir/IconButton.cpp.o"
	local bmp="$KANSO_BUILD/src/kanso/kits/shared/CMakeFiles/kanso_shared.dir/BitmapButton.cpp.o"
	local trackera="$KANSO_BUILD/src/kanso/kits/tracker/libkanso_tracker.a"
	local tanchor="$KANSO_BUILD/CMakeFiles/kanso_tracker_so.dir/cmake/kanso_shared_anchor.cpp.o"
	local tcatalog="$KANSO_BUILD/CMakeFiles/kanso_tracker_so.dir/src/kanso/kits/locale/CatalogStub.cpp.o"
	local query="$KANSO_BUILD/src/kanso/kits/shared/CMakeFiles/kanso_shared.dir/QueryFile.cpp.o"
	for f in "$trans" "$text" "$ver" "$anchor" "$catalog" "$icon" "$bmp" \
		"$trackera" "$tanchor" "$tcatalog" "$query" \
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
	# Kasen.so also contains the tracker kit. A normal libtracker.so shares
	# gPeriodicUpdatePoses with it, and both destructors delete one lock.
	/usr/bin/c++ -fPIC -shared -Wl,-z,defs -Wl,-Bsymbolic \
		-Wl,--version-script="$ver" \
		-Wl,--whole-archive "$trackera" -Wl,--no-whole-archive \
		-Wl,-soname,libtracker.so \
		-o "$PRIV/libtracker.so" \
		"$tanchor" "$tcatalog" \
		-Wl,-rpath,'$ORIGIN' \
		"$PRIV/libtranslation.so" \
		-lm \
		"$query" \
		"$KANSO_BUILD/kanso-lib/libbe.so" \
		"$KANSO_BUILD/src/kanso/libs/libkanso/libkanso.so"
	if ! readelf -d "$PRIV/libtranslation.so" | grep -q 'SYMBOLIC'; then
		echo "libtranslation.so is not symbolic" >&2
		exit 1
	fi
	if ! readelf -d "$PRIV/libtracker.so" | grep -q 'SYMBOLIC'; then
		echo "libtracker.so is not symbolic" >&2
		exit 1
	fi
	"$PATCHELF" --set-rpath '$ORIGIN' "$PRIV/libtranslation.so" "$PRIV/libtracker.so"
	chmod 755 "$PRIV/libtranslation.so" "$PRIV/libtracker.so"
}

skip() {
	case "$1" in
		libc.so.6|libm.so.6|libmvec.so.1|libdl.so.2|libpthread.so.0|librt.so.1|libbe.so|libkanso.so|libkanso_media_plugin.so|libasound.so.2)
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
install_private_kits
echo libtranslation.so >> "$seen"
echo libtracker.so >> "$seen"
echo "$PRIV/libtranslation.so" >> "$queue"
echo "$PRIV/libtracker.so" >> "$queue"
echo "$INSTALLED_SO" >> "$queue"
echo "$INSTALLED_APP" >> "$queue"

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

"$PATCHELF" --set-rpath '$ORIGIN/../../../../../../drumku' "$INSTALLED_SO"
"$PATCHELF" --set-rpath '$ORIGIN/../lib/kanso/drumku' "$INSTALLED_APP"

cat > "$META" <<'EOF'
name drumku
version 1.0.0
architecture x86_64
summary MIDI drum sampler for Kasen
provides drumku = 1.0.0
requires kanso_base >= 2026.4
net no
applet	Graphics & Media	DRUMku	/usr/bin/DRUMku
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/drumku" \
	--private-dir usr/lib/kanso/drumku --private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | awk 'NR==1 || /applet|signature/'
echo "unsigned $OUT"
