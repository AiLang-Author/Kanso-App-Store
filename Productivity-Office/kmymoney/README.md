# KMyMoney

Personal accounts and budgets.

- Upstream: https://kmymoney.org, version 5.2.2
- Licence: GPL v2 or later, the text comes with the upstream source
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps. It is in the store.

## Build

KMyMoney links `libkf6qt.so`, a stand-in for the KDE libraries. Its source is `kanso/qt-k`.

```sh
cmake -S Productivity-Office/kmymoney/kanso/qt-k -B qt-k-build -DCMAKE_PREFIX_PATH=/path/to/qt6
cmake --build qt-k-build
# build KMyMoney 5.2.2 against it, then
KMM_TREE=... QT_LIBS=... Productivity-Office/kmymoney/kanso/pack-kpac.sh
```

## Dependencies

The packages `qt6-base`, `qt6-svg` and `bglstub` from `System-Libraries/qt`.

## Test

Make a new file with the wizard, add an account, save, and open it again.

## What does not work

See `kanso/HOLES.md`: CSV and QIF import and export are left out, and the other plug-ins are rejected at load.
The exact configure command for KMyMoney itself was never written down.

## Notes

The `.recipe` files are the HaikuPorts ones and did not make the store package.
