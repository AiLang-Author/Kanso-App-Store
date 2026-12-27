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
LO_TREE=... QT_TREE=... BGLSTUB=... CUPSLIB=... KANSO_SRC=... Productivity-Office/libreoffice/kanso/pack-kpac.sh
```

The Kanso edits are `kanso/kanso-build.patch`.

## Dependencies

The package requires `kanso_base` and `qt6-base` 6.10.3.2 or later: the
installer fetches Qt from the store. An older `qt6-base` drops quit requests. The Qt haiku plug-in uses four `BGLView` functions no system library
has, so the package carries `libbglstub.so` and the launcher preloads it.
ICU 74 and the X11 libraries cairo links are in the package.

To build: Qt 6 from `System-Libraries/qt/qt6`; `build-deps.sh` builds CUPS, NSS and Kerberos.

## Test

Open Writer and Calc, type, save, and open the file again.

## What does not work

- Printing needs a Kanso with printer support, which is later than R4.1. On
  R4.1 the print window offers only "Generic Printer", and printing says that
  the printer could not be started. Export to PDF works everywhere.
- With several printers, the print window starts on the first one by name, not
  on the default from the Printers preferences.
- Base has no Java, so Java database drivers (JDBC) do not work.
- Nobody has rerun the full build from this folder. The packages come from an
  older tree in which only the changed parts were rebuilt: `configmgr` for
  24.8.7.2.2; Firebird, Base and the Qt 6 part for 24.8.7.2.3; `vcl` and
  `i18nutil` for 24.8.7.2.4.

## Notes

- LibreOffice prints through CUPS. The package has its own `libcups.so.2`,
  from the Kanso image build, because R4.1 has none.
- New pages are US Letter or A4 according to the region in the Locale
  preferences; the launcher passes it on as `LC_PAPER`. The print window uses
  the paper the printer reports.
- Base uses the built-in Firebird engine. A database made with the older HSQLDB
  engine is converted when its tables are opened; Base asks first.
- Alt+Q, `hey ... quit` and the system's shutdown ask about unsaved documents.
  LibreOffice answers after the user has chosen.

Why earlier packages did not start:

- 24.8.7.2 looked for Qt and `libbglstub.so` in library packages it did not
  require, so nothing installed them.
- 24.8.7.2.1 (never published) had a `libdconf` from the build PC that needs a
  newer GLib than Kanso has. The configuration library did not load.
- On its first start LibreOffice sets up a profile and exits with 81 to be
  started again. The launcher now does that.

The `.recipe` files are the HaikuPorts ones and did not make the store package.
