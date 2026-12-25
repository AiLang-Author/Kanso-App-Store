# KMyMoney 5.2.2 on Kanso

Unknown quality. The new-file wizard was seen once on the dev guest.
Preferences Apply was not tried again after the fix below. Nothing else
was exercised. Do not treat this package as finished.

The program is stock KMyMoney 5.2.2 linked to one Qt stand-in,
`libkf6qt.so`, instead of KDE Frameworks. The HaikuPorts recipe in the
parent directory is not the build that produced the store package.

## Left out of the package

CSV import, CSV export, QIF import, and QIF export abort while loading.
Each plugin has its own copy of `pluginInterfaces()`, so `viewInterface()`
is null inside the plugin and `Q_CHECK_PTR` ends the process. Those four
modules are not installed. The other plugins load and are then rejected
as "not a KMyMoney plugin", so ledgers, SQL storage, and the importers
that remain on disk do not stay loaded.

## Stand-in holes

- Menu XML merge is incomplete.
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

Spellcheck, AqBanking, OFX, GnuPG, reports (KChart), Akonadi, holidays,
and the Python quote bridge are off. SQLCipher is off. Qt SQL is on.
