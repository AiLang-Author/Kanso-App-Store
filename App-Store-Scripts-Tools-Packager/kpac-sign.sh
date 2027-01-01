#!/bin/sh
# Check, sign and verify KPac files.
#   App-Store-Scripts-Tools-Packager/kpac-sign.sh <kpac>... [--key <pem>] [--pub <raw public key>]
# Each unsigned package is unpacked and checked with kpac-self-contained.py
# --check before anything is signed: every ELF is built by the Kanso GCC
# major version (13, buildroot's and the SDK's), finds its own libraries, and needs
# no symbol version the base system lacks. Only the package "chromium" may hold
# files from Chromium's own clang (COMPILER_EXCEPTIONS there). kpac-install-check.py then refuses
# what the installer would refuse: a file outside the folders a package may
# write in, or a directory that two packages of the run both claim. One
# failing package stops the run, and nothing is signed. The App Store folder
# it was built from, at the
# commit recorded in the package, is checked with app-folder-check.py too:
# its findings are printed as a warning and do not stop the run. A program of
# the Kanso OS repository, such as the App Store itself, records that instead:
# its commit has to be in KANSO_OS_DIR (default ~/kanso-wt/main), and the app
# folder check, which is for App Store folders, is not run on it. A package
# that records no folder, or was built with uncommitted changes in it, is
# refused. A package that already has a signature is
# verified only.
# The private key is read by kpac and is not copied.
# KANSO_APP_STORE_DIR is the checkout that has those commits (default: the
# one this script is in). KPAC names the kpac binary (default: kpac on PATH). KPAC_CHECK_DIR is
# where packages are unpacked for the check (default /dev/shm: tmpfs keeps
# the large icon attributes that a host ext4 refuses).

set -eu

tools=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
os_dir=${KANSO_OS_DIR:-$HOME/kanso-wt/main}
key=${HOME}/kanso-keys/kanso-packages-2026.key
pub=$os_dir/config/buildroot/board/kanso/qemu-x86_64/rootfs_overlay/usr/share/kanso/keys/kanso-packages-2026.pub
kpac=${KPAC:-kpac}
check_dir=${KPAC_CHECK_DIR:-/dev/shm}
checker=$tools/kpac-self-contained.py
store=${KANSO_APP_STORE_DIR:-$(dirname "$tools")}

usage() {
	echo "kpac-sign: usage: kpac-sign.sh <kpac>... [--key <pem>] [--pub <raw>]" >&2
	exit 1
}

files=
while [ $# -gt 0 ]; do
	case $1 in
	--key)
		[ $# -ge 2 ] || usage
		key=$2
		shift 2
		;;
	--pub)
		[ $# -ge 2 ] || usage
		pub=$2
		shift 2
		;;
	-*)
		usage
		;;
	*)
		files="$files
$1"
		shift
		;;
	esac
done
[ -n "$files" ] || usage
command -v "$kpac" >/dev/null 2>&1 || {
	echo "kpac-sign: no kpac binary; set KPAC=<path to kpac>" >&2
	exit 1
}

signed() {
	[ "$("$kpac" info "$1" | awk -F '	' '$1 == "signature" { print $2; exit }')" = present ]
}

# The folder is checked as it was in the recorded commit, not as it is now.
check_folder() {
	origin=$(KPAC=$kpac python3 -I "$tools/kpac-origin.py" read "$1") || return 1
	folder=${origin% *}
	commit=${origin#* }
	case $commit in
	*-dirty)
		echo "kpac-sign: $1: $folder had uncommitted changes when it was packed" >&2
		return 1
		;;
	esac
	case $folder in
	kanso-os:*)
		if ! git -C "$os_dir" cat-file -e \
				"$commit:${folder#kanso-os:}" 2>/dev/null; then
			echo "kpac-sign: $1: $os_dir has no ${folder#kanso-os:} at commit $commit" >&2
			return 1
		fi
		return 0
		;;
	esac
	tree=$(mktemp -d "$check_dir/kpac-folder-XXXXXX")
	folder_status=0
	if ! git -C "$store" archive --output="$tree/folder.tar" "$commit" \
			-- "$folder" THIRD_PARTY.md; then
		echo "kpac-sign: $1: $store has no $folder at commit $commit" >&2
		folder_status=1
	elif ! mkdir "$tree/store" \
			|| ! tar -xf "$tree/folder.tar" -C "$tree/store"; then
		folder_status=1
	elif ! KANSO_APP_STORE_DIR=$tree/store \
			python3 -I "$tools/app-folder-check.py" "$folder"; then
		echo "kpac-sign: warning: $1: $folder fails the app folder check above" >&2
	fi
	rm -rf "$tree"
	return $folder_status
}

check_one() {
	dir=$(mktemp -d "$check_dir/kpac-sign-XXXXXX")
	status=0
	if ! "$kpac" extract "$1" --dest "$dir" >/dev/null; then
		echo "kpac-sign: $1: cannot unpack for the check" >&2
		status=1
	elif ! python3 -I "$checker" "$dir" --check --package "$("$kpac" info "$1" \
		| awk -F '	' '$1 == "kpac" { print $3; exit }')" --requires "$("$kpac" info "$1" \
		| awk -F '	' '$1 == "requires" { printf "%s ", $2 }')"; then
		echo "kpac-sign: $1: fails the package check above" >&2
		status=1
	fi
	rm -rf "$dir"
	check_folder "$1" || status=1
	return $status
}

oldifs=$IFS
IFS='
'
need=
bad=0
for f in $files; do
	[ -n "$f" ] || continue
	if signed "$f"; then
		continue
	fi
	if check_one "$f"; then
		need="$need
$f"
	else
		bad=1
	fi
done
# All files of the run together, signed ones too: two packages that cannot be
# installed side by side are only seen side by side.
set --
for f in $files; do
	[ -n "$f" ] || continue
	set -- "$@" "$f"
done
IFS=$oldifs
if { [ -n "$need" ] || [ $bad -ne 0 ]; } \
		&& ! KPAC=$kpac python3 -I "$tools/kpac-install-check.py" "$@"; then
	echo "kpac-sign: the installer would refuse the package above" >&2
	bad=1
fi
if [ $bad -ne 0 ]; then
	echo "kpac-sign: nothing signed" >&2
	exit 1
fi

if [ -n "$need" ]; then
	set --
	IFS='
'
	for f in $need; do
		[ -n "$f" ] || continue
		set -- "$@" "$f"
	done
	IFS=$oldifs
	"$kpac" sign --key "$key" "$@"
fi

IFS='
'
for f in $files; do
	[ -n "$f" ] || continue
	"$kpac" verify --key "$pub" "$f"
done
