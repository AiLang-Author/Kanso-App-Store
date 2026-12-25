# LibreOffice

The office suite.

- Upstream: https://www.libreoffice.org, version 24.8.7.2
- Licence: MPL v2, the text comes with the upstream source
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps. It is in the store.

## Build

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder
export QTBASE_PREFIX=/path/to/qt6                # from System-Libraries/qt/qt6/build-qtbase.sh
Productivity-Office/libreoffice/scripts/build-deps.sh
Productivity-Office/libreoffice/scripts/build-kanso.sh   # wants the source archive beside it; it checks the checksum
LO_TREE=... QT_TREE=... Productivity-Office/libreoffice/kanso/pack-kpac.sh
```

The Kanso edits are `kanso/kanso-build.patch`.

## Dependencies

Qt 6 from `System-Libraries/qt/qt6`; `build-deps.sh` builds CUPS, NSS and Kerberos.

## Test

Open Writer and Calc, type, save, and open the file again.

## What does not work

Nobody has rerun these scripts from this folder.

## Notes

The `.recipe` files are the HaikuPorts ones and did not make the store package.
