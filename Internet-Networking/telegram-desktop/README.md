# Telegram Desktop

The Telegram chat program.

- Upstream: https://desktop.telegram.org, version 7.1.3
- Licence: GPL v3 with the OpenSSL exception, the text comes with the upstream source
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps. Version 7.1.3.1 is in the store. 7.1.3.2 is built with GCC 13 on the shared Qt and has our own Telegram app ID.

## Build

`scripts/build.sh` built it on a Kanso PC. It fetches and builds everything it needs, and carries on after the last finished stage when it is started again.

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder       # see below
export TELEGRAM_API_ID=... TELEGRAM_API_HASH=...    # your own, from https://my.telegram.org
Internet-Networking/telegram-desktop/scripts/build.sh
TG_TREE=... QT_LIBS=... Internet-Networking/telegram-desktop/kanso/pack-kpac.sh
```

The work folder needs `telegram/` with these in it:

- `build.sh`, `patch-qrc.py` and `patch-qt610.py` from `scripts/`
- `qt/` and `qt-extra/`: qtbase, and qtsvg with qtimageformats, from `System-Libraries/qt/qt6`
- `qsb/`: `qsb` and `libQt6ShaderTools.so.6` from qtshadertools 6.10.3. It compiles Telegram's shaders and is not packed.
- `host-libs/`: the libraries that `moc`, `rcc`, `uic` and `qsb` need when Qt was built on another machine. Not packed.

It also needs the `kanso-sdk` compiler, the headers of Kanso's libraries, and a Python with zlib, expat and `packaging`.
Never put the app ID or hash in this repository.

## Dependencies

The packages `qt6-base`, `qt6-svg`, `qt6-imageformats` and `bglstub` from `System-Libraries/qt`; the script builds the other libraries.

## Test

Start Telegram and sign in.

## What does not work

Signing in and calls are not tested with 7.1.3.2. It starts and shows the sign-in code that Telegram's servers send.

## Notes

The `.recipe` files are the HaikuPorts ones and did not make the store package. The source address and checksum in them are right.
