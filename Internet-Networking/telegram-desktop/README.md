# Telegram Desktop

The Telegram chat program.

- Upstream: https://desktop.telegram.org, version 7.1.3
- Licence: GPL v3 with the OpenSSL exception, the text comes with the upstream source
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps. Version 7.1.3.1 is in the store. 7.1.3.2 is packed on the shared Qt and starts, but cannot be signed yet: the program was built with GCC 12.

## Build

`scripts/` holds the scripts that built it on the Kanso PC. Start with `scripts/build.sh`; it calls the others.

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder       # needs qt6/ in it, from System-Libraries/qt/qt6
export TELEGRAM_API_ID=... TELEGRAM_API_HASH=...    # your own, from https://my.telegram.org
Internet-Networking/telegram-desktop/scripts/build.sh
TG_TREE=... QT_LIBS=... Internet-Networking/telegram-desktop/kanso/pack-kpac.sh
```

## Dependencies

The packages `qt6-base`, `qt6-svg`, `qt6-imageformats` and `bglstub` from `System-Libraries/qt`; the script builds the other libraries.

## Test

Start Telegram and sign in.

## What does not work

The scripts are as they were run on the PC, with its paths turned into settings. Nobody has rerun them from this folder.
The script also takes some headers and libraries from the old Ardour folder on the PC (`$KANSO_PORT_WORK/ardour/prefix`).

## Notes

The `.recipe` files are the HaikuPorts ones and did not make the store package. The source address and checksum in them are right.
