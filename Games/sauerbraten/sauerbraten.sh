#!/bin/sh
# Start Sauerbraten. The maps, models and sounds may only be passed on in the
# original archive, so the package has none of them: the first start downloads
# that archive, checks it and unpacks it in the user's home.
#
# Every write to a home folder goes through Kanso's file server. In blocks of
# 1 MB that is thirty times faster than in the small ones of curl and tar.
set -u

version=2020.12.29
archive=sauerbraten_2020_12_29_linux.tar.bz2
size=985823440
sum=cdba7c4a47cefd30d0afdd6a912199a1384319cf1619923cb7189e72e468be70
urls="https://github.com/AiLang-Author/Kanso-App-Store/releases/download/sauerbraten-$version-original/$archive
https://sourceforge.net/projects/sauerbraten/files/sauerbraten/2020_11_29/$archive/download"

home=$HOME/.sauerbraten
game=$home/game-$version
part=$home/$archive.part
unpack=$home/unpack
app=/usr/lib/kanso/sauerbraten

# Reads the tar file, leaves out the source and the programs for other systems,
# and prints how much is done in percent. It does not set times and modes: each
# is one more request to the file server, for every one of 9800 files.
unpacker='
import os, sys, tarfile
folder, files, shown = sys.argv[1], 0, -5
with tarfile.open(fileobj=sys.stdin.buffer, mode="r|", bufsize=1 << 20) as archive:
    for member in archive:
        if member.name.split("/")[1:2] in (["src"], ["bin_unix"], ["sauerbraten_unix"]):
            continue
        path = os.path.join(folder, member.name)
        if member.isdir():
            os.makedirs(path, exist_ok=True)
        elif member.isfile():
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as file:
                file.write(archive.extractfile(member).read())
        else:
            sys.exit("unexpected entry " + member.name)
        files += 1
        percent = min(files * 100 // 9800, 100)
        if percent >= shown + 5:
            shown = percent
            print(percent, flush=True)
open(folder + "/complete", "w").close()
'

stop() {
	echo "sauerbraten: $1" >&2
	alert --stop "$1" "OK" >/dev/null 2>&1
	exit 1
}

have() {
	stat -c %s "$part" 2>/dev/null || echo 0
}

# progress DONE TEXT: DONE is 0 to 100.
progress() {
	notify --type progress --messageID sauerbraten --title "Sauerbraten" \
		--progress "$(printf '%d.%02d' $(($1 / 100)) $(($1 % 100)))" "$2" >/dev/null 2>&1
}

download() {
	for url in $urls; do
		[ "$(have)" -lt "$size" ] || return 0
		curl -fsSL --connect-timeout 20 --speed-limit 1 --speed-time 60 \
			-C "$(have)" "$url" \
			| dd of="$part" oflag=append conv=notrunc iflag=fullblock bs=1M 2>/dev/null &
		job=$!
		while kill -0 $job 2>/dev/null; do
			progress $(($(have) * 100 / size)) "Downloading the game"
			sleep 2
		done
	done
	[ "$(have)" -ge "$size" ]
}

fetch_game() {
	mkdir -p "$home" || stop "The folder $home could not be made."
	exec 9> "$home/lock"
	flock -n 9 || stop "The game is already being downloaded."
	[ ! -d "$game" ] || return 0

	alert --info "Sauerbraten downloads its maps, models and sounds once, about 940 MB. It needs 2.2 GB of free space while it does." \
		"Cancel" "Download" >/dev/null
	[ $? -eq 1 ] || exit 0
	free=$(df -Pk "$home" | awk 'NR == 2 { print $4 }')
	[ $((free + $(have) / 1024)) -ge 2200000 ] || stop "There is not enough free space for Sauerbraten. It needs 2.2 GB."

	download || stop "The game could not be downloaded. Start Sauerbraten again to go on from here."
	progress 100 "Checking the download"
	if ! echo "$sum  $part" | sha256sum -c >/dev/null 2>&1; then
		rm -f "$part"
		stop "The download was damaged and has been removed. Start Sauerbraten again."
	fi
	rm -rf "$unpack"
	mkdir "$unpack" || stop "The game could not be unpacked."
	bzip2 -dc "$part" | python3 -I -c "$unpacker" "$unpack" | while read -r percent; do
		progress "$percent" "Unpacking the game"
	done
	[ -f "$unpack/complete" ] || stop "The game could not be unpacked."
	mv "$unpack/sauerbraten" "$game" || stop "The game could not be unpacked."
	rm -rf "$unpack" "$part"
	notify --type information --messageID sauerbraten --title "Sauerbraten" --timeout 5 \
		"The game is ready." >/dev/null 2>&1
}

[ -d "$game" ] || fetch_game
exec 9>&-
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
# -k and not cd: SDL on Kanso changes to the folder of the program.
exec "$app/sauer_client" "-q$home" "-k$game" "$@"
