# KMyMoney 5.2.2.3 on Kanso

Unknown quality. Do not treat this package as finished.

The program is stock KMyMoney 5.2.2 linked to one Qt stand-in,
`libkf6qt.so`, instead of KDE Frameworks. The HaikuPorts recipe in the
parent directory is not the build that produced the store package.
Built with Buildroot GCC 13.2.0. The link line passes
`-Wl,--allow-shlib-undefined` because Qt 6.10.3 and the host libglvnd
refer to libraries that are not in the buildroot sysroot (ICU, HarfBuzz,
D-Bus, PCRE2, GL dispatch). The project still passes `--no-undefined`
for this tree's own objects.

## Why 5.2.2 exited with no window

`KMyMoneyPlugin::pluginInterfaces()` is one function-local static in
`interfaceloader.cpp`. The stand-in `KDECMakeSettings.cmake` did not set
`BUILD_SHARED_LIBS`, so `add_library(kmm_plugin)` and
`add_library(kmm_mymoney)` were static. Each plugin linked its own copy
of that function and of `Plugin`'s QMetaObject. The application filled
its copy. Inside a plugin, `viewInterface()` was null and `Q_CHECK_PTR`
called `abort()`. The sweep counts that as EXIT, not CRASH: CRASH is only
a dmesg segfault. After the abort was avoided by leaving CSV and QIF out,
`qobject_cast` still failed on the other plugins because the metaobject
address differed, and the log said "This is not KMyMoney plugin".

CSV import, CSV export, QIF import, and QIF export call `viewInterface()`
from the constructor (`createActions`). That is the load-time abort.
OFX and iCalendar do the same and are not in this build. Reconciliation
calls it from `plug()`, which does not run when the cast fails.

## 5.2.2.3

The same program as 5.2.2.2, on the shared packages `qt6-base`, `qt6-svg` and
`bglstub` instead of its own Qt. With `qt6-svg` the icons show. Settings are
kept now: the old Qt plug-in destroyed the environment, so the settings path
was wrong. Its developer files (CMake, `.prl`, `.a`) are gone.

Run on Kanso R4.1 in a VM: installed and upgraded from 5.2.2.1 through the
installer, new-file wizard, saved, quit, and the next start opened that file.
R4.1's installer leaves the old version's files behind on an upgrade, so the
program looks in the shared Qt first.

The two sections below describe 5.2.2.2, which carried its own Qt.

## 5.2.2.2

`KDECMakeSettings.cmake` sets `BUILD_SHARED_LIBS` ON. One
`libkmm_plugin.so.5` holds `pluginInterfaces()` and the `Plugin`
QMetaObject. One `libkmm_mymoney.so.5` holds `MyMoneyFile::instance()`.
Plugins are linked against those shared libraries. CSV and QIF are
installed. Targets that are explicitly STATIC stay static.

`libQt6Gui` needs `libOpenGL.so.0` and `libGLX.so.0`. The base image
provides `libGL.so.1`, not those sonames. Qt Core also needs ICU 74 and
PCRE2, Qt Gui needs HarfBuzz, and Qt DBus needs libdbus which needs
libsystemd. A jailed program is resolved through its RUNPATH, so those
objects are copied into this package's lib directory from the unsigned
library packages already in `r4` (libglvnd, icu74, pcre2-16, harfbuzz,
graphite2, brotli, dbus, libsystemd, libcap, libgcrypt, libgpg-error,
liblz4, liblzma). Wayland, EGLFS, and linuxfb Qt plugins are left out
because their libraries are not in that set. The GTK platform theme and
the evdev input plugins are left out for the same reason. The haiku
platform stays.

## Why 5.2.2.1 did not start

It was only run with `QT_QPA_PLATFORM=offscreen`. On a Kanso desktop
`libqhaiku.so` could not load: `undefined symbol:
BGLView::GetGLProcAddress`. No system library defines the four `BGLView`
functions it uses. 5.2.2.2 ships `libbglstub.so`, and `pack-kpac.sh` adds
it to the plugin's NEEDED list.

The window also had no menu bar, because `kmymoneyui.rc` and the plugin
menu files were not in the package. `menus/` holds them unchanged from
the KMyMoney 5.2.2 source, and they install to `share/kxmlgui5/kmymoney`.

5.2.2.2 was run on Kanso R4.1 in a VM: installed through the installer,
new-file wizard finished, file saved, and the file opened again with the
right balance.

## What was run on 5.2.2.1

On the host, `QT_QPA_PLATFORM=offscreen` kept the process up for the
12 second timeout (exit 124). stderr showed csvimporter, csvexporter,
qifimporter, and qifexporter loaded, along with the other plugins that
were built. There was no `Q_CHECK_PTR` abort and no "not a KMyMoney
plugin" line. That is not the guest sweep.

The guest on port 2225 was up, `who` was empty, and Tracker was running.
`kpac install` of this unsigned package printed `Installing kmymoney.
Total 40 MB.` and then stopped at `kpac: name [root]:`. That attempt was
not repeated. The sweep was not run, and no file was saved or opened on
the guest.

## Stand-in holes

- Menu XML merge is incomplete: import and export show up more than once
  in the File menu, some titles are raw names ("kmmtools"), and the
  context menus appear in the menu bar.
- Online quotes do not fetch prices. `AlkOnlineQuote::launch` reports
  failure, and the HTTP POST helper does not POST. The details page has
  an Accept button so Preferences Apply can call `animateClick()` on it.
- `KCModule::addConfig` and `KConfigDialogManager` updates do nothing.
- Spellcheck highlighting is empty.
- The plugin settings page does not save or restore plugin choices.
- `KAboutData::processCommandLine` does not print authors.
- The emergency-save function is stored and never called.
- Removing a settings page does not refresh the sidebar.
- The ledger filter label stays "Search:".

## Not built

Spellcheck, AqBanking, OFX, iCalendar, GnuPG, reports (KChart), Akonadi,
holidays, activities, and the Python quote bridge are off. SQLCipher is
off. Qt SQL is on.
