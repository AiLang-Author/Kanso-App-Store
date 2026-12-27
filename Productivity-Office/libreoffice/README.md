# LibreOffice

The office suite.

- Upstream: https://www.libreoffice.org, version 24.8.7.2
- Licence: MPL v2, the text comes with the upstream source
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## Build

```sh
export KANSO_PORT_WORK=/path/to/a/work/folder
export QTBASE_PREFIX=/path/to/qt6                # from System-Libraries/qt/qt6/build-qtbase.sh
Productivity-Office/libreoffice/scripts/build-deps.sh
Productivity-Office/libreoffice/scripts/build-kanso.sh   # wants the source archive beside it; it checks the checksum
LO_TREE=... QT_TREE=... BGLSTUB=... Productivity-Office/libreoffice/kanso/pack-kpac.sh
```

The Kanso edits are `kanso/kanso-build.patch`.

## Dependencies

The package requires `kanso_base` and `qt6-base`: the installer fetches Qt from
the store. The Qt haiku plug-in uses four `BGLView` functions no system library
has, so the package carries `libbglstub.so` and the launcher preloads it.
ICU 74 and the X11 libraries cairo links are in the package.

To build: Qt 6 from `System-Libraries/qt/qt6`; `build-deps.sh` builds CUPS, NSS and Kerberos.

## Test

Open Writer and Calc, type, save, and open the file again.

## What does not work

- Base cannot create a new database (no HSQLDB or Firebird in this build). It
  can open or connect to one.
- Nobody has rerun the full build from this folder. For 24.8.7.2.2 only
  `configmgr` was rebuilt, with dconf off, in the tree the earlier packages
  came from.

## Notes

Why earlier packages did not start:

- 24.8.7.2 looked for Qt and `libbglstub.so` in library packages it did not
  require, so nothing installed them.
- 24.8.7.2.1 (never published) had a `libdconf` from the build PC that needs a
  newer GLib than Kanso has. The configuration library did not load.
- On its first start LibreOffice sets up a profile and exits with 81 to be
  started again. The launcher now does that.

The `.recipe` files are the HaikuPorts ones and did not make the store package.
