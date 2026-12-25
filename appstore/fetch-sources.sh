#!/bin/bash
# Fetch the outside sources an app folder names in its SOURCES file.
#
# usage: fetch-sources.sh <category>/<app> [...]
#
# Sources go to KANSO_SOURCES_DIR (default: sources/ in this repository,
# which git ignores). The app's build looks there. Run it again at any time:
# a source that is already there at the right version is left alone.
#
# SOURCES has one entry per line, # starts a comment:
#   git   <folder> <address> <commit>    a checkout at that commit
#   file  <name> <address> <sha256>      one download, checked
#   patch <folder> <patch>               apply a patch from the app folder
#   use   <folder of this repository>    also fetch that folder's SOURCES
#   bundled <path> <name>                code of that project kept in the app
#                                        folder. Nothing is fetched. The
#                                        folder check marks it as upstream.
set -euo pipefail

STORE=${KANSO_APP_STORE_DIR:-$(cd "$(dirname "$0")/.." && pwd)}
DEST=${KANSO_SOURCES_DIR:-$STORE/sources}
[ $# -gt 0 ] || { sed -n '2,19s/^# \{0,1\}//p' "$0" >&2; exit 2; }
declare -A done_folders

fail() { echo "fetch-sources: $*" >&2; exit 1; }

fetch_git() {
	local dir=$DEST/$1 url=$2 commit=$3
	[[ $commit =~ ^[0-9a-f]{40}$ ]] || fail "$1: give the full commit"
	if [ ! -d "$dir/.git" ]; then
		git init -q "$dir"
		git -C "$dir" remote add origin "$url"
	fi
	if [ "$(cat "$dir/.git/kanso-commit" 2>/dev/null)" = "$commit" ]; then
		echo "have  $1"
		return
	fi
	[ ! -f "$dir/.git/kanso-commit" ] || [ -z "$(git -C "$dir" status --porcelain)" ] || fail "$dir has changes in it"
	git -C "$dir" fetch -q --depth 1 origin "$commit"
	git -C "$dir" checkout -q --force --detach "$commit"
	rm -f "$dir"/.git/kanso-patch-*
	git -C "$dir" submodule -q update --init --recursive --depth 1
	echo "$commit" > "$dir/.git/kanso-commit"
	echo "got   $1 ${commit:0:12}"
}

fetch_file() {
	local out=$DEST/$1 url=$2 sum=$3
	if [ -f "$out" ] && echo "$sum  $out" | sha256sum -c --quiet - 2>/dev/null; then
		echo "have  $1"
		return
	fi
	curl -fL --retry 3 -sS -o "$out.part" "$url"
	echo "$sum  $out.part" | sha256sum -c --quiet - || fail "$1: wrong checksum"
	mv "$out.part" "$out"
	echo "got   $1"
}

apply_patch() {
	local dir=$DEST/$1 patch=$STORE/$2/$3
	local stamp=$dir/.git/kanso-patch-$(basename "$3")
	[ ! -f "$stamp" ] || return 0
	patch -d "$dir" -p1 -s --no-backup-if-mismatch < "$patch" \
		|| fail "$2/$3 does not apply"
	touch "$stamp"
}

fetch_folder() {
	local folder=$1 kind a b c
	[ -z "${done_folders[$folder]:-}" ] || return 0
	done_folders[$folder]=1
	[ -f "$STORE/$folder/SOURCES" ] || fail "$folder has no SOURCES file"
	while read -r kind a b c; do
		case $kind in
			""|"#"*) ;;
			git) fetch_git "$a" "$b" "$c" ;;
			file) fetch_file "$a" "$b" "$c" ;;
			patch) apply_patch "$a" "$folder" "$b" ;;
			use) fetch_folder "$a" ;;
			bundled) [ -e "$STORE/$folder/$a" ] || fail "$folder has no $a" ;;
			*) fail "$folder/SOURCES: unknown entry $kind" ;;
		esac
	done < "$STORE/$folder/SOURCES"
}

mkdir -p "$DEST"
for app in "$@"; do
	fetch_folder "${app%/}"
done
echo "sources are in $DEST"
