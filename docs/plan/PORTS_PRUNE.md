# Ports prune list and category map

Status: done on the `reorg` branch, not merged. The owner decides when it replaces master.
Name at cut-over: GitHub `Kanso-App-Store`, folder `~/Kanso-App-Store`. The owner calls the cut-over; the work is on `reorg` branches until then.
Checked 2026-12-24 against the store catalog (221 packages) and master 893eaec6f.

| | Count |
|---|---:|
| Native app folders in `src/kanso/apps` | 175 |
| ... in the store: keep | 135 |
| ... older copy of MediaWerks, replaced by the current one | 1 |
| ... not in the store yet: keep, to be published | 39 |
| Other ports to keep | 13 |
| Recipe folders that belong to a native app: merge into its folder | 162 |
| Recipe folders to delete | 1799 |
| Unfinished Kanso porting work: kept in `Unfinished/` | 3 |
| Unfinished Kanso porting work: deleted | 9 |
| Keep, frozen development project (Wine) | 1 |

No library recipe is kept. `kpac-port.sh` does not resolve recipe dependencies: libraries come from the buildroot sysroot, or from the shared library packages made by `kpac-pack-lib.py`.

## Where everything went

| Was | Is now |
|---|---|
| `app-arch/7zip` | `Command-Line-Tools/7zip` |
| `sys-apps/btop` | `Command-Line-Tools/btop` |
| `sys-apps/fd` | `Command-Line-Tools/fd` |
| `sys-apps/fzf` | `Command-Line-Tools/fzf` |
| `net-misc/mtr` | `Command-Line-Tools/mtr` |
| `sys-apps/ncdu` | `Command-Line-Tools/ncdu` |
| `src/kanso/apps/8dock` | `Desktop-Input/8dock` |
| `src/kanso/apps/bamkeys` | `Desktop-Input/bamkeys` |
| `src/kanso/apps/clipup` | `Desktop-Input/clipup` |
| `src/kanso/apps/deskbareyes` | `Desktop-Input/deskbareyes` |
| `src/kanso/apps/dockbert` | `Desktop-Input/dockbert` |
| `src/kanso/apps/hakidecors` | `Unfinished/hakidecors` |
| `src/kanso/apps/joystickutilizer` | `Desktop-Input/joystickutilizer` |
| `src/kanso/apps/keycursor` | `Desktop-Input/keycursor` |
| `src/kanso/apps/keymapswitcher` | `Desktop-Input/keymapswitcher` |
| `src/kanso/apps/minimizeall` | `Desktop-Input/minimizeall` |
| `src/kanso/apps/moe` | `Desktop-Input/moe` |
| `src/kanso/apps/nightandday` | `Desktop-Input/nightandday` |
| `src/kanso/apps/quicklaunch` | `Desktop-Input/quicklaunch` |
| `src/kanso/apps/replicat` | `Desktop-Input/replicat` |
| `src/kanso/apps/screenkeyboard` | `Desktop-Input/screenkeyboard` |
| `src/kanso/apps/thememanager` | `Desktop-Input/thememanager` |
| `src/kanso/apps/unicode_input_method` | `Desktop-Input/unicode_input_method` |
| `src/kanso/apps/universalscroller` | `Desktop-Input/universalscroller` |
| `src/kanso/apps/whereismymouse` | `Desktop-Input/whereismymouse` |
| `src/kanso/apps/workspacenumber` | `Desktop-Input/workspacenumber` |
| `src/kanso/apps/2dphysicsdemo` | `Development-Engineering/2dphysicsdemo` |
| `src/kanso/apps/app2png` | `Development-Engineering/app2png` |
| `src/kanso/apps/bebuilder` | `Development-Engineering/bebuilder` |
| `src/kanso/apps/bic` | deleted 2026-12-25 |
| `src/kanso/apps/brie` | `Development-Engineering/brie` |
| `src/kanso/apps/catkeyseditor` | `Development-Engineering/catkeyseditor` |
| `src/kanso/apps/debugmonitor` | `Development-Engineering/debugmonitor` |
| `src/kanso/apps/flyingtroll` | `Development-Engineering/flyingtroll` |
| `media-gfx/freecad` | `Development-Engineering/freecad` |
| `src/kanso/apps/globe` | deleted 2026-12-25 |
| `src/kanso/apps/hdialog` | `Development-Engineering/hdialog` |
| `src/kanso/apps/jammin` | `Development-Engineering/jammin` |
| `src/kanso/apps/microbe` | `Development-Engineering/microbe` |
| `src/kanso/apps/niue` | `Development-Engineering/niue` |
| `src/kanso/apps/ponpokodiff` | `Development-Engineering/ponpokodiff` |
| `src/kanso/apps/resourceedit` | `Development-Engineering/resourceedit` |
| `src/kanso/apps/resourcer` | `Development-Engineering/resourcer` |
| `app-emulation/wine` | `Development-Engineering/wine` |
| `src/kanso/apps/zookeeper` | `Development-Engineering/zookeeper` |
| `src/kanso/apps/aesaddon` | `Files-Backup/aesaddon` |
| `src/kanso/apps/attrify` | `Files-Backup/attrify` |
| `src/kanso/apps/backup` | `Files-Backup/backup` |
| `src/kanso/apps/bafx` | `Files-Backup/bafx` |
| `src/kanso/apps/batchrename` | `Files-Backup/batchrename` |
| `src/kanso/apps/befar` | `Files-Backup/befar` |
| `src/kanso/apps/copynametoclipboard` | `Files-Backup/copynametoclipboard` |
| `src/kanso/apps/filwip` | `Files-Backup/filwip` |
| `src/kanso/apps/foldershaper` | `Files-Backup/foldershaper` |
| `src/kanso/apps/genesis_commander` | `Files-Backup/genesis_commander` |
| `src/kanso/apps/openoriginpackage` | `Files-Backup/openoriginpackage` |
| `src/kanso/apps/pecorename` | `Files-Backup/pecorename` |
| `src/kanso/apps/ppviewer` | `Files-Backup/ppviewer` |
| `src/kanso/apps/querywatcher` | `Files-Backup/querywatcher` |
| `src/kanso/apps/rawaes` | `Files-Backup/rawaes` |
| `src/kanso/apps/rename` | `Files-Backup/rename` |
| `src/kanso/apps/shredder` | `Files-Backup/shredder` |
| `src/kanso/apps/simplebackup` | `Files-Backup/simplebackup` |
| `src/kanso/apps/snapshot` | `Files-Backup/snapshot` |
| `src/kanso/apps/trackrunner` | `Files-Backup/trackrunner` |
| `src/kanso/apps/trax` | `Files-Backup/trax` |
| `src/kanso/apps/2pow` | `Games/2pow` |
| `src/kanso/apps/babybe` | `Games/babybe` |
| `src/kanso/apps/bebattle` | `Games/bebattle` |
| `src/kanso/apps/becheckers` | `Games/becheckers` |
| `src/kanso/apps/belife` | `Games/belife` |
| `src/kanso/apps/bemines` | `Games/bemines` |
| `src/kanso/apps/benettris` | `Games/benettris` |
| `src/kanso/apps/bespider` | `Games/bespider` |
| `src/kanso/apps/bevexed` | `Games/bevexed` |
| `src/kanso/apps/bong` | `Games/bong` |
| `src/kanso/apps/bshisen` | `Games/bshisen` |
| `src/kanso/apps/bsnow` | `Games/bsnow` |
| `src/kanso/apps/connect4` | `Games/connect4` |
| `src/kanso/apps/conway` | `Games/conway` |
| `src/kanso/apps/fortuna` | `Games/fortuna` |
| `src/kanso/apps/gloom3d` | `Games/gloom3d` |
| `src/kanso/apps/hexvexed` | `Games/hexvexed` |
| `src/kanso/apps/lightsoff` | `Games/lightsoff` |
| `src/kanso/apps/matching-columns` | `Games/matching-columns` |
| `src/kanso/apps/minesweeper` | `Games/minesweeper` |
| `src/kanso/apps/peggy` | `Games/peggy` |
| `src/kanso/apps/scoundrel` | `Games/scoundrel` |
| `src/kanso/apps/superfreecell` | `Games/superfreecell` |
| `src/kanso/apps/animator` | `Graphics-Design/animator` |
| `src/kanso/apps/butterfly` | `Graphics-Design/butterfly` |
| `src/kanso/apps/colors` | `Graphics-Design/colors` |
| `src/kanso/apps/filecropper` | `Graphics-Design/filecropper` |
| `src/kanso/apps/fontboy` | `Graphics-Design/fontboy` |
| `src/kanso/apps/imagetoicon` | `Graphics-Design/imagetoicon` |
| `src/kanso/apps/peek` | `Graphics-Design/peek` |
| `src/kanso/apps/taresizer` | `Graphics-Design/taresizer` |
| `src/kanso/apps/wonderbrush` | `Graphics-Design/wonderbrush` |
| `src/kanso/apps/alivejournal` | `Internet-Networking/alivejournal` |
| `src/kanso/apps/bdirectconnect` | `Internet-Networking/bdirectconnect` |
| `src/kanso/apps/beshare` | `Internet-Networking/beshare` |
| `src/kanso/apps/emailviews` | `Internet-Networking/emailviews` |
| `src/kanso/apps/friss` | `Internet-Networking/friss` |
| `src/kanso/apps/ftppositive` | `Internet-Networking/ftppositive` |
| `src/kanso/apps/goingdown` | `Internet-Networking/goingdown` |
| `src/kanso/apps/haikuwebsearch` | `Internet-Networking/haikuwebsearch` |
| `www-client/iceweasel` | `Internet-Networking/iceweasel` |
| `src/kanso/apps/lanterna` | `Internet-Networking/lanterna` |
| `src/kanso/apps/localsend` | `Internet-Networking/localsend` |
| `src/kanso/apps/mailhound` | `Internet-Networking/mailhound` |
| `mail-client/icedove` | `Internet-Networking/mailhound/icedove` |
| `src/kanso/apps/netpulse` | `Internet-Networking/netpulse` |
| `src/kanso/apps/rdepartures` | `Internet-Networking/rdepartures` |
| `src/kanso/apps/remotecontrol` | `Internet-Networking/remotecontrol` |
| `src/kanso/apps/sotoportego` | `Internet-Networking/sotoportego` |
| `net-im/telegram-desktop` | `Internet-Networking/telegram-desktop` |
| `src/kanso/apps/vision` | `Internet-Networking/vision` |
| `src/kanso/apps/vncviewer` | `Internet-Networking/vncviewer` |
| `src/kanso/apps/vwget` | `Internet-Networking/vwget` |
| `src/kanso/apps/weather` | `Internet-Networking/weather` |
| `src/kanso/apps/webwatch` | `Internet-Networking/webwatch` |
| `src/kanso/apps/amc` | `Multimedia-Audio/amc` |
| `media-sound/ardour` | `Multimedia-Audio/ardour` |
| `src/kanso/apps/auralillusion` | `Multimedia-Audio/auralillusion` |
| `src/kanso/apps/beae` | deleted 2026-12-25 |
| `src/kanso/apps/cdplayer` | `Multimedia-Audio/cdplayer` |
| `src/kanso/apps/cinema` | `Multimedia-Audio/mediaplayer/cinema` |
| `src/kanso/apps/drumku` | `Multimedia-Audio/drumku` |
| `src/kanso/apps/kasen` | `Multimedia-Audio/kasen` |
| `src/kanso/apps/ardour` | `Multimedia-Audio/mediawerks` |
| `src/kanso/apps/melt` | `Multimedia-Audio/melt` |
| `src/kanso/apps/midikeyboard` | `Multimedia-Audio/midikeyboard` |
| `src/kanso/apps/namku` | `Multimedia-Audio/namku` |
| `src/kanso/apps/namp` | `Multimedia-Audio/namp` |
| `src/kanso/apps/nanodot` | `Multimedia-Audio/nanodot` |
| `src/kanso/apps/phantomlimb` | `Multimedia-Audio/phantomlimb` |
| `src/kanso/apps/q` | `Multimedia-Audio/q` |
| `src/kanso/apps/qscope` | deleted 2026-12-25 |
| `src/kanso/apps/rktuner` | `Multimedia-Audio/rktuner` |
| `src/kanso/apps/samedi` | `Multimedia-Audio/samedi` |
| `src/kanso/apps/sidplayer` | `Multimedia-Audio/sidplayer` |
| `src/kanso/apps/teslaviewer` | `Multimedia-Audio/teslaviewer` |
| `src/kanso/apps/toner` | `Multimedia-Audio/toner` |
| `src/kanso/apps/virtualbelive` | `Multimedia-Audio/virtualbelive` |
| `src/kanso/apps/a_book` | `Productivity-Office/a_book` |
| `src/kanso/apps/atomo123` | `Productivity-Office/atomo123` |
| `src/kanso/apps/bdhcalc` | `Productivity-Office/bdhcalc` |
| `src/kanso/apps/bephonebook` | deleted 2026-12-25 |
| `src/kanso/apps/betex` | `Productivity-Office/betex` |
| `src/kanso/apps/binaryclock` | `Productivity-Office/binaryclock` |
| `src/kanso/apps/bookmarkconverter` | `Productivity-Office/bookmarkconverter` |
| `src/kanso/apps/bsap` | `Productivity-Office/bsap` |
| `src/kanso/apps/coveredcalc` | `Productivity-Office/coveredcalc` |
| `src/kanso/apps/deeperpeople` | `Productivity-Office/deeperpeople` |
| `src/kanso/apps/desknotes` | `Productivity-Office/desknotes` |
| `src/kanso/apps/eventual` | `Productivity-Office/eventual` |
| `src/kanso/apps/finance` | `Productivity-Office/finance` |
| `src/kanso/apps/functionplotter` | `Productivity-Office/functionplotter` |
| `app-office/kmymoney` | `Productivity-Office/kmymoney` |
| `app-office/libreoffice` | `Productivity-Office/libreoffice` |
| `src/kanso/apps/lingua` | `Productivity-Office/lingua` |
| `src/kanso/apps/memochip` | `Productivity-Office/memochip` |
| `src/kanso/apps/mrpeeps` | `Productivity-Office/mrpeeps` |
| `src/kanso/apps/organizer` | `Productivity-Office/organizer` |
| `src/kanso/apps/pad` | `Productivity-Office/pad` |
| `src/kanso/apps/remember` | `Productivity-Office/remember` |
| `src/kanso/apps/romannumbers` | `Productivity-Office/romannumbers` |
| `src/kanso/apps/stylededitplus` | `Productivity-Office/stylededitplus` |
| `src/kanso/apps/takenotes` | `Productivity-Office/takenotes` |
| `src/kanso/apps/timebomb` | `Productivity-Office/timebomb` |
| `src/kanso/apps/timecop` | `Productivity-Office/timecop` |
| `src/kanso/apps/timetracker` | `Productivity-Office/timetracker` |
| `src/kanso/apps/tolmach` | `Productivity-Office/tolmach` |
| `src/kanso/apps/vcardpeople` | `Productivity-Office/vcardpeople` |
| `src/kanso/apps/wakeup` | `Productivity-Office/wakeup` |
| `src/kanso/apps/wordclock` | `Productivity-Office/wordclock` |
| `src/kanso/libs/kanso_x11` | `shared/kanso_x11` |
| `src/kanso/qt6` | `shared/qt6` |
| `src/kanso/apps/beostilink` | `System-Utilities/beostilink` |
| `src/kanso/apps/commandtimer` | `System-Utilities/commandtimer` |
| `src/kanso/apps/iff_catalog` | `Unfinished/iff_catalog` |
| `src/kanso/apps/lockworkstation` | deleted 2026-12-25 |
| `src/kanso/apps/randomizer` | `System-Utilities/randomizer` |
| `src/kanso/apps/runprogram` | `System-Utilities/runprogram` |
| `src/kanso/apps/serviceswatcher` | `System-Utilities/serviceswatcher` |
| `src/kanso/apps/slayer` | `System-Utilities/slayer` |
| `src/kanso/apps/superprefs` | `System-Utilities/superprefs` |
| `src/kanso/apps/systeminfo` | `System-Utilities/systeminfo` |
| `src/kanso/apps/taskmanager` | `System-Utilities/taskmanager` |
| `src/kanso/apps/tipster` | `System-Utilities/tipster` |
| `src/kanso/apps/transplus` | `Unfinished/transplus` |
| `net-misc/freerdp` | `Unfinished/freerdp` |
| `games-engines/instead` | deleted 2026-12-25 |
| `x11-libs/iup` | deleted 2026-12-25 |
| `media-sound/milkytracker` | deleted 2026-12-25 |
| `media-video/mplayer` | deleted 2026-12-25 |
| `media-video/mpv` | `Unfinished/mpv` |
| `games-strategy/opendune` | deleted 2026-12-25 |
| `app-emulation/qemu` | `Unfinished/qemu` |
| `net-misc/rdesktop` | deleted 2026-12-25 |
| `app-emulation/unreal_speccy_portable` | deleted 2026-12-25 |
| `media-video/vlc` | deleted 2026-12-25 |
| `media-sound/waveedit` | deleted 2026-12-25 |

The apps not in the store on 2026-12-24 still have to build, pack and show their window before they are published: batchrename, bebuilder, bemines, beshare, betex, binaryclock, catkeyseditor, coveredcalc, emailviews, eventual, foldershaper, fontboy, hexvexed, minesweeper, minimizeall, mrpeeps, organizer, peek, phantomlimb, rdepartures, resourceedit, scoundrel, screenkeyboard, snapshot, stylededitplus, superfreecell, takenotes, taskmanager, thememanager, timecop, trax, unicode_input_method, vncviewer.

## Merge: recipe folders of native apps

The recipe (licence, home page, checksum) moves into the app folder.

- app-text/pad -> pad
- dev-util/app2png -> app2png
- games-board/scoundrel -> scoundrel
- haiku-apps/8dock -> 8dock
- haiku-apps/a_book -> a_book
- haiku-apps/aesaddon -> aesaddon
- haiku-apps/alivejournal -> alivejournal
- haiku-apps/animator -> animator
- haiku-apps/attrify -> attrify
- haiku-apps/babybe -> babybe
- haiku-apps/backup -> backup
- haiku-apps/bafx -> bafx
- haiku-apps/bamkeys -> bamkeys
- haiku-apps/batchrename -> batchrename
- haiku-apps/bdhcalc -> bdhcalc
- haiku-apps/bdirectconnect -> bdirectconnect
- haiku-apps/beae -> beae
- haiku-apps/bebuilder -> bebuilder
- haiku-apps/befar -> befar
- haiku-apps/belife -> belife
- haiku-apps/beostilink -> beostilink
- haiku-apps/bephonebook -> bephonebook
- haiku-apps/beshare -> beshare
- haiku-apps/betex -> betex
- haiku-apps/bic -> bic
- haiku-apps/binaryclock -> binaryclock
- haiku-apps/bookmarkconverter -> bookmarkconverter
- haiku-apps/brie -> brie
- haiku-apps/bsap -> bsap
- haiku-apps/bshisen -> bshisen
- haiku-apps/bsnow -> bsnow
- haiku-apps/butterfly -> butterfly
- haiku-apps/catkeyseditor -> catkeyseditor
- haiku-apps/cdplayer -> cdplayer
- haiku-apps/clipup -> clipup
- haiku-apps/colors -> colors
- haiku-apps/commandtimer -> commandtimer
- haiku-apps/conway -> conway
- haiku-apps/copynametoclipboard -> copynametoclipboard
- haiku-apps/coveredcalc -> coveredcalc
- haiku-apps/debugmonitor -> debugmonitor
- haiku-apps/deeperpeople -> deeperpeople
- haiku-apps/deskbareyes -> deskbareyes
- haiku-apps/desknotes -> desknotes
- haiku-apps/dockbert -> dockbert
- haiku-apps/emailviews -> emailviews
- haiku-apps/eventual -> eventual
- haiku-apps/filecropper -> filecropper
- haiku-apps/filwip -> filwip
- haiku-apps/finance -> finance
- haiku-apps/flyingtroll -> flyingtroll
- haiku-apps/foldershaper -> foldershaper
- haiku-apps/fontboy -> fontboy
- haiku-apps/fortuna -> fortuna
- haiku-apps/friss -> friss
- haiku-apps/ftppositive -> ftppositive
- haiku-apps/functionplotter -> functionplotter
- haiku-apps/genesis_commander -> genesis_commander
- haiku-apps/globe -> globe
- haiku-apps/goingdown -> goingdown
- haiku-apps/haikuwebsearch -> haikuwebsearch
- haiku-apps/hdialog -> hdialog
- haiku-apps/jammin -> jammin
- haiku-apps/joystickutilizer -> joystickutilizer
- haiku-apps/keycursor -> keycursor
- haiku-apps/keymapswitcher -> keymapswitcher
- haiku-apps/lingua -> lingua
- haiku-apps/lockworkstation -> lockworkstation
- haiku-apps/melt -> melt
- haiku-apps/memochip -> memochip
- haiku-apps/microbe -> microbe
- haiku-apps/midikeyboard -> midikeyboard
- haiku-apps/minimizeall -> minimizeall
- haiku-apps/moe -> moe
- haiku-apps/mrpeeps -> mrpeeps
- haiku-apps/nanodot -> nanodot
- haiku-apps/netpulse -> netpulse
- haiku-apps/nightandday -> nightandday
- haiku-apps/niue -> niue
- haiku-apps/openoriginpackage -> openoriginpackage
- haiku-apps/organizer -> organizer
- haiku-apps/pecorename -> pecorename
- haiku-apps/peek -> peek
- haiku-apps/phantomlimb -> phantomlimb
- haiku-apps/ponpokodiff -> ponpokodiff
- haiku-apps/ppviewer -> ppviewer
- haiku-apps/q -> q
- haiku-apps/qscope -> qscope
- haiku-apps/querywatcher -> querywatcher
- haiku-apps/quicklaunch -> quicklaunch
- haiku-apps/randomizer -> randomizer
- haiku-apps/rawaes -> rawaes
- haiku-apps/remember -> remember
- haiku-apps/remotecontrol -> remotecontrol
- haiku-apps/rename -> rename
- haiku-apps/resourceedit -> resourceedit
- haiku-apps/resourcer -> resourcer
- haiku-apps/romannumbers -> romannumbers
- haiku-apps/runprogram -> runprogram
- haiku-apps/samedi -> samedi
- haiku-apps/serviceswatcher -> serviceswatcher
- haiku-apps/shredder -> shredder
- haiku-apps/sidplayer -> sidplayer
- haiku-apps/simplebackup -> simplebackup
- haiku-apps/slayer -> slayer
- haiku-apps/snapshot -> snapshot
- haiku-apps/stylededitplus -> stylededitplus
- haiku-apps/superprefs -> superprefs
- haiku-apps/systeminfo -> systeminfo
- haiku-apps/takenotes -> takenotes
- haiku-apps/taresizer -> taresizer
- haiku-apps/taskmanager -> taskmanager
- haiku-apps/thememanager -> thememanager
- haiku-apps/timebomb -> timebomb
- haiku-apps/timecop -> timecop
- haiku-apps/timetracker -> timetracker
- haiku-apps/tipster -> tipster
- haiku-apps/tolmach -> tolmach
- haiku-apps/toner -> toner
- haiku-apps/trackrunner -> trackrunner
- haiku-apps/transplus -> transplus
- haiku-apps/trax -> trax
- haiku-apps/virtualbelive -> virtualbelive
- haiku-apps/vision -> vision
- haiku-apps/vncviewer -> vncviewer
- haiku-apps/vwget -> vwget
- haiku-apps/wakeup -> wakeup
- haiku-apps/weather -> weather
- haiku-apps/webwatch -> webwatch
- haiku-apps/whereismymouse -> whereismymouse
- haiku-apps/wonderbrush -> wonderbrush
- haiku-apps/wordclock -> wordclock
- haiku-apps/workspacenumber -> workspacenumber
- haiku-apps/zookeeper -> zookeeper
- haiku-games/2pow -> 2pow
- haiku-games/bebattle -> bebattle
- haiku-games/becheckers -> becheckers
- haiku-games/bemines -> bemines
- haiku-games/benettris -> benettris
- haiku-games/bespider -> bespider
- haiku-games/bevexed -> bevexed
- haiku-games/bong -> bong
- haiku-games/connect4 -> connect4
- haiku-games/gloom3d -> gloom3d
- haiku-games/hexvexed -> hexvexed
- haiku-games/lightsoff -> lightsoff
- haiku-games/matching-columns -> matching-columns
- haiku-games/minesweeper -> minesweeper
- haiku-games/peggy -> peggy
- haiku-games/superfreecell -> superfreecell
- haiku-misc/hakidecors -> hakidecors
- haiku-misc/iff_catalog -> iff_catalog
- haiku-misc/imagetoicon -> imagetoicon
- haiku-misc/replicat -> replicat
- haiku-misc/screenkeyboard -> screenkeyboard
- haiku-misc/unicode_input_method -> unicode_input_method
- haiku-misc/universalscroller -> universalscroller
- haiku-misc/vcardpeople -> vcardpeople
- media-sound/amc -> amc
- media-sound/auralillusion -> auralillusion
- sci-physics/2dphysicsdemo -> 2dphysicsdemo

## Unfinished Kanso porting work

Twelve ports outside the store had a real Kanso patch from 2026-12-10 or 11. The owner decided on 2026-12-25:

- Kept in `Unfinished/`: freerdp, mpv, qemu.
- Deleted: instead, iup, milkytracker, mplayer, opendune, rdesktop, unreal_speccy_portable, vlc, waveedit. Their patches stay in the archived Kanso-Ports repository.

## Deleted: recipe folders

`haiku-games/2048` was deleted too: that game is `kanso2048` in Kanso OS. So were the HaikuPorts lane lists, `PORTS_LANES.md` and `ports-lanes.tsv`.

Reason for every line unless noted: HaikuPorts recipe; not in the store, not in the base image, not in an R4 lane, and no living app builds from it.

- app-accessibility/speech_tools
- app-admin/chipass
- app-admin/keepassxc
- app-backup/luckybackup
- app-benchmarks/ltp
- app-crypt/argon2
- app-crypt/libb2
- app-crypt/libmd
- app-crypt/mhash
- app-crypt/qca
- app-dicts/aspell_be
- app-dicts/aspell_bg
- app-dicts/aspell_ca
- app-dicts/aspell_cs
- app-dicts/aspell_de
- app-dicts/aspell_en
- app-dicts/aspell_eo
- app-dicts/aspell_es
- app-dicts/aspell_fi
- app-dicts/aspell_fr
- app-dicts/aspell_hr
- app-dicts/aspell_hu
- app-dicts/aspell_it
- app-dicts/aspell_lt
- app-dicts/aspell_nl
- app-dicts/aspell_pl
- app-dicts/aspell_pt_br
- app-dicts/aspell_pt_pt
- app-dicts/aspell_ro
- app-dicts/aspell_ru
- app-dicts/aspell_sk
- app-dicts/aspell_sl
- app-dicts/aspell_sr
- app-dicts/aspell_sv
- app-dicts/aspell_uk
- app-dicts/myspell
- app-dicts/myspell_kv
- app-dicts/myspell_udm
- app-editors/cudatext
- app-editors/emacs
- app-editors/featherpad
- app-editors/focuswriter
- app-editors/jdtextedit
- app-editors/kile
- app-editors/lite-xl
- app-editors/notepadqq
- app-editors/vim
- app-editors/wordtsar
- app-editors/xemacs
- app-emulation/81_libretro
- app-emulation/aqemu
- app-emulation/aranym
- app-emulation/atari800_libretro
- app-emulation/bk_libretro
- app-emulation/bluemsx_libretro
- app-emulation/boxedwine
- app-emulation/cap32_libretro
- app-emulation/comcom64
- app-emulation/fdpp
- app-emulation/fmsx_libretro
- app-emulation/fuse
- app-emulation/fuse_libretro
- app-emulation/hatari_libretro
- app-emulation/libdsk
- app-emulation/libspectrum
- app-emulation/libvirt_glib
- app-emulation/nekop2_libretro
- app-emulation/nesalizer
- app-emulation/oricutron
- app-emulation/pcem
- app-emulation/previous
- app-emulation/puae_libretro
- app-emulation/spice
- app-emulation/spice-protocol
- app-emulation/x16-emulator
- app-emulation/zesarux
- app-forensics/pe_bear
- app-forensics/snowman
- app-i18n/aquaskk
- app-i18n/becjk
- app-i18n/canna
- app-i18n/enca
- app-i18n/koreanim
- app-i18n/libchewing
- app-i18n/libguess
- app-i18n/mozc
- app-i18n/tagainijisho
- app-i18n/uchardet
- app-i18n/unicode-character-database
- app-i18n/unicode-cldr
- app-misc/abstrakt
- app-misc/far
- app-misc/googlemaps_mini
- app-misc/jdreplace
- app-misc/jigit
- app-misc/kapow
- app-misc/novprog
- app-misc/qmodmaster
- app-office/calligra
- app-office/calligraplan
- app-office/fcrm
- app-office/heimer
- app-office/kexi
- app-office/lyx
- app-office/scribus
- app-office/texmacs
- app-office/texmaker
- app-office/texstudio
- app-office/tuxcards
- app-office/whid
- app-pda/libimobiledevice_glue
- app-pda/libplist
- app-text/al-anvar
- app-text/aobook
- app-text/ayat_recit_ghamadi
- app-text/ayat_tafasir_data
- app-text/ayat_tarajem_data
- app-text/booksorg
- app-text/coolreader3
- app-text/cutemarked
- app-text/djvu
- app-text/docbook_xml_dtd
- app-text/docbook_xsl_stylesheets
- app-text/elforkane
- app-text/fbreader
- app-text/glogg
- app-text/goldendict
- app-text/hippo
- app-text/iso-codes
- app-text/kbbi-qt
- app-text/kchmviewer
- app-text/libepubgen
- app-text/libexttextcat
- app-text/liblangtag
- app-text/libodfgen
- app-text/libspectre
- app-text/mtafsir
- app-text/mupdf
- app-text/notes
- app-text/poppler
- app-text/poppler_data
- app-text/qpdfview
- app-text/sigil
- app-text/tesseract_data
- app-text/wv
- app-text/xpdf
- app-text/zeal
- app-vim/youcompleteme
- dev-build/netsurf_buildsystem
- dev-cpp/coeurl
- dev-cpp/crcpp
- dev-cpp/gulrak-filesystem
- dev-db/lmdbxx
- dev-debug/gef
- dev-dotnet/pnetlib (no recipe file)
- dev-embedded/avr_libc
- dev-games/box2d
- dev-games/flatzebra
- dev-games/godot
- dev-games/guichan (no recipe file)
- dev-games/irrlicht
- dev-games/libggz
- dev-games/mathfu
- dev-games/mygui
- dev-games/ode
- dev-games/recastnavigation
- dev-games/simgear
- dev-games/t4k_common
- dev-games/trenchbroom
- dev-haskell/cabal
- dev-haskell/transformers
- dev-java/gnu_classpath
- dev-java/rxtx
- dev-lang/64tass
- dev-lang/acme
- dev-lang/algol68g
- dev-lang/bacon
- dev-lang/brexx
- dev-lang/camlp5
- dev-lang/clips
- dev-lang/cppfront
- dev-lang/dmd
- dev-lang/duktape
- dev-lang/elixir
- dev-lang/erlang
- dev-lang/fasm
- dev-lang/fennel
- dev-lang/fpc
- dev-lang/fpc_source
- dev-lang/gambas (no recipe file)
- dev-lang/ghc
- dev-lang/gnucobol
- dev-lang/golang
- dev-lang/hugs98
- dev-lang/janet
- dev-lang/julia
- dev-lang/lua
- dev-lang/luajit
- dev-lang/mono (no recipe file)
- dev-lang/mujs
- dev-lang/naken_asm
- dev-lang/nasm
- dev-lang/nasm-segelf
- dev-lang/nhc98
- dev-lang/nim
- dev-lang/ocaml
- dev-lang/odin
- dev-lang/opensmalltalk_vm
- dev-lang/orc
- dev-lang/perl
- dev-lang/php
- dev-lang/python
- dev-lang/qbe
- dev-lang/quickjs-ng
- dev-lang/r
- dev-lang/retro
- dev-lang/ruby
- dev-lang/rust
- dev-lang/spidermonkey
- dev-lang/squirrel
- dev-lang/swi_prolog
- dev-lang/swift_lang
- dev-lang/swig
- dev-lang/tcc
- dev-lang/tcl
- dev-lang/tiny
- dev-lang/tk
- dev-lang/vala
- dev-lang/vasm
- dev-lang/vlink
- dev-lang/w2c2
- dev-lang/xamos
- dev-lang/yab
- dev-lang/yasm
- dev-libs/bcunit
- dev-libs/blake3
- dev-libs/editline
- dev-libs/epoll_shim
- dev-libs/faiss
- dev-libs/irrxml
- dev-libs/kirigami-app-components
- dev-libs/kweathercore
- dev-libs/libbase58
- dev-libs/libcroco
- dev-libs/libcss
- dev-libs/libdsm
- dev-libs/libgrapheme
- dev-libs/libmirage
- dev-libs/libnslog
- dev-libs/libnsutils
- dev-libs/liboil
- dev-libs/libparserutils
- dev-libs/libslz
- dev-libs/libsmb2
- dev-libs/libtermkey
- dev-libs/libvterm
- dev-libs/libwapcaplet
- dev-libs/libxo
- dev-libs/lsp-framework
- dev-libs/md4qt
- dev-libs/ministream
- dev-libs/mtxclient
- dev-libs/nfd
- dev-libs/nsgenbind
- dev-libs/objfw
- dev-libs/qxlsx
- dev-libs/smooth
- dev-libs/tvision
- dev-libs/udis86
- dev-libs/vc
- dev-lua/lpeg
- dev-lua/luacheck
- dev-lua/luafilesystem
- dev-lua/luarocks
- dev-lua/lutok
- dev-lua/luv
- dev-lua/tolua
- dev-lua/toluapp
- dev-perl/algorithm_diff
- dev-perl/alien_build
- dev-perl/alien_build_plugin_download_gitlab
- dev-perl/alien_libxml2
- dev-perl/alien_sdl
- dev-perl/archive_extract
- dev-perl/archive_zip
- dev-perl/autovivification
- dev-perl/b_cow
- dev-perl/b_hooks_endofscope
- dev-perl/business_isbn
- dev-perl/business_isbn_data
- dev-perl/business_ismn
- dev-perl/business_issn
- dev-perl/capture_tiny
- dev-perl/cgi
- dev-perl/class_accessor
- dev-perl/class_data_inheritable
- dev-perl/class_inspector
- dev-perl/class_singleton
- dev-perl/class_tiny
- dev-perl/class_xsaccessor
- dev-perl/clone
- dev-perl/clone_pp
- dev-perl/compress_bzip2
- dev-perl/config_autoconf
- dev-perl/cpan_meta_check
- dev-perl/data_compare
- dev-perl/data_dump
- dev-perl/data_uniqid
- dev-perl/datetime
- dev-perl/datetime_calendar_julian
- dev-perl/datetime_format_builder
- dev-perl/datetime_format_strptime
- dev-perl/datetime_locale
- dev-perl/datetime_timezone
- dev-perl/devel_stacktrace
- dev-perl/dist_checkconflicts
- dev-perl/encode_locale
- dev-perl/eval_closure
- dev-perl/exception_class
- dev-perl/exporter_tiny
- dev-perl/extutils_config
- dev-perl/extutils_helpers
- dev-perl/extutils_installpaths
- dev-perl/extutils_libbuilder
- dev-perl/ffi_checklib
- dev-perl/file_chdir
- dev-perl/file_copy_recursive
- dev-perl/file_find_rule
- dev-perl/file_listing
- dev-perl/file_next
- dev-perl/file_sharedir
- dev-perl/file_sharedir_install
- dev-perl/file_slurp
- dev-perl/file_slurper
- dev-perl/file_which
- dev-perl/html_parser
- dev-perl/html_tagset
- dev-perl/http_cookiejar
- dev-perl/http_cookies
- dev-perl/http_daemon
- dev-perl/http_date
- dev-perl/http_message
- dev-perl/http_negotiate
- dev-perl/io_html
- dev-perl/io_socket_ssl
- dev-perl/io_string
- dev-perl/ipc_run3
- dev-perl/ipc_system_simple
- dev-perl/libwww_perl
- dev-perl/lingua_translit
- dev-perl/list_allutils
- dev-perl/list_moreutils
- dev-perl/list_moreutils_xs
- dev-perl/list_someutils
- dev-perl/list_someutils_xs
- dev-perl/list_utilsby
- dev-perl/locale_maketext_lexicon
- dev-perl/log_log4perl
- dev-perl/lwp_mediatypes
- dev-perl/lwp_protocol_https
- dev-perl/mime_base32
- dev-perl/mime_charset
- dev-perl/module_build
- dev-perl/module_build_tiny
- dev-perl/module_implementation
- dev-perl/module_pluggable
- dev-perl/module_runtime
- dev-perl/module_scandeps
- dev-perl/mro_compat
- dev-perl/namespace_autoclean
- dev-perl/namespace_clean
- dev-perl/net_http
- dev-perl/net_ssleay
- dev-perl/number_compare
- dev-perl/package_stash
- dev-perl/package_stash_xs
- dev-perl/params_validate
- dev-perl/params_validationcompiler
- dev-perl/parse-yapp
- dev-perl/parse_recdescent
- dev-perl/path_tiny
- dev-perl/pathtools
- dev-perl/perlio_utf8_strict
- dev-perl/ref_util
- dev-perl/ref_util_xs
- dev-perl/regexp_common
- dev-perl/role_tiny
- dev-perl/scope_guard
- dev-perl/sdl_perl
- dev-perl/sort_key
- dev-perl/specio
- dev-perl/sub_exporter_progressive
- dev-perl/sub_quote
- dev-perl/sub_uplevel
- dev-perl/termreadkey
- dev-perl/test2_plugin_nowarnings
- dev-perl/test_deep
- dev-perl/test_differences
- dev-perl/test_exception
- dev-perl/test_fatal
- dev-perl/test_file
- dev-perl/test_file_sharedir
- dev-perl/test_leaktrace
- dev-perl/test_most
- dev-perl/test_needs
- dev-perl/test_requires
- dev-perl/test_requiresinternet
- dev-perl/test_warn
- dev-perl/test_warnings
- dev-perl/test_without_module
- dev-perl/text_bibtex
- dev-perl/text_csv
- dev-perl/text_csv_xs
- dev-perl/text_diff
- dev-perl/text_glob
- dev-perl/text_patch
- dev-perl/text_roman
- dev-perl/tie_cycle
- dev-perl/tie_simple
- dev-perl/timedate
- dev-perl/try_tiny
- dev-perl/unicode_linebreak
- dev-perl/unicode_utf8
- dev-perl/uri
- dev-perl/variable_magic
- dev-perl/www_robotrules
- dev-perl/xml_libxml
- dev-perl/xml_libxml_simple
- dev-perl/xml_libxslt
- dev-perl/xml_namespacesupport
- dev-perl/xml_parser
- dev-perl/xml_sax
- dev-perl/xml_sax_base
- dev-perl/xml_writer
- dev-perl/xstring
- dev-perl/yaml_pp
- dev-python/aiodns
- dev-python/aiohttp
- dev-python/aiosignal
- dev-python/alabaster
- dev-python/alembic
- dev-python/apsw
- dev-python/asn1crypto
- dev-python/astroid
- dev-python/asttokens
- dev-python/async-timeout
- dev-python/attrs
- dev-python/babel
- dev-python/beautifulsoup4
- dev-python/beniget
- dev-python/bottle
- dev-python/build
- dev-python/certifi
- dev-python/cffi
- dev-python/chardet
- dev-python/charset-normalizer
- dev-python/click
- dev-python/contourpy
- dev-python/cppy
- dev-python/cryptography
- dev-python/cson
- dev-python/css-parser
- dev-python/cssselect
- dev-python/cycler
- dev-python/cython
- dev-python/decorator
- dev-python/discid
- dev-python/dnspython
- dev-python/docutils
- dev-python/editorconfig-core-py
- dev-python/exceptiongroup
- dev-python/executing
- dev-python/expandvars
- dev-python/feedparser
- dev-python/flit-core
- dev-python/fonttools
- dev-python/frozendict
- dev-python/frozenlist
- dev-python/future
- dev-python/gast
- dev-python/gitdb
- dev-python/gitpython
- dev-python/haiku-pyapi
- dev-python/html2text
- dev-python/html5-parser
- dev-python/html5lib
- dev-python/httplib2
- dev-python/icecream
- dev-python/idna
- dev-python/ifaddr
- dev-python/imagesize
- dev-python/importlib_metadata
- dev-python/iniconfig
- dev-python/installer
- dev-python/jdtranslationhelper
- dev-python/jinja2
- dev-python/kiwisolver
- dev-python/lazy-object-proxy
- dev-python/lxml
- dev-python/mako
- dev-python/markdown
- dev-python/markups
- dev-python/markupsafe
- dev-python/matplotlib
- dev-python/mechanize
- dev-python/meson-python
- dev-python/mozfile
- dev-python/msgpack
- dev-python/multidict
- dev-python/mutagen
- dev-python/nose
- dev-python/numpy
- dev-python/packaging
- dev-python/pandas
- dev-python/parameterized
- dev-python/pbr
- dev-python/pillow
- dev-python/pkgconfig
- dev-python/pluggy
- dev-python/ply
- dev-python/prompt_toolkit
- dev-python/psutil
- dev-python/puremagic
- dev-python/pyasn1
- dev-python/pyasn1-modules
- dev-python/pybind11
- dev-python/pycairo
- dev-python/pycares
- dev-python/pycparser
- dev-python/pycryptodome
- dev-python/pyenchant
- dev-python/pygame
- dev-python/pygit2
- dev-python/pygments
- dev-python/pygobject
- dev-python/pyjwt
- dev-python/pymupdf
- dev-python/pyparsing
- dev-python/pypdf
- dev-python/pyproject-metadata
- dev-python/pyproject_hooks
- dev-python/pyqt
- dev-python/pyqt5_sip
- dev-python/pyqt6_sip
- dev-python/pyqt_builder
- dev-python/pyqtwebengine
- dev-python/pyserial
- dev-python/pyside6
- dev-python/pytest
- dev-python/pytest_mock
- dev-python/python-dateutil
- dev-python/python-ly
- dev-python/python-markdown-math
- dev-python/python-poppler-qt5
- dev-python/pythonzeroconf
- dev-python/pythran
- dev-python/pyxml (no recipe file)
- dev-python/pyyaml
- dev-python/pyzmq
- dev-python/qpageview
- dev-python/qrcode
- dev-python/regex
- dev-python/reportlab
- dev-python/requests
- dev-python/requests-futures
- dev-python/rst2pdf
- dev-python/scipy
- dev-python/semantic-version
- dev-python/setuptools
- dev-python/setuptools_rust
- dev-python/setuptools_scm
- dev-python/sgmllib3k
- dev-python/sip
- dev-python/six
- dev-python/slixmpp
- dev-python/smartypants
- dev-python/smmap
- dev-python/snowballstemmer
- dev-python/soupsieve
- dev-python/speg
- dev-python/sphinx
- dev-python/sphinxcontrib-applehelp
- dev-python/sphinxcontrib-devhelp
- dev-python/sphinxcontrib-htmlhelp
- dev-python/sphinxcontrib-jquery
- dev-python/sphinxcontrib-jsmath
- dev-python/sphinxcontrib-qthelp
- dev-python/sphinxcontrib-serializinghtml
- dev-python/sqlalchemy
- dev-python/tinycss2
- dev-python/tomli
- dev-python/tomlkit
- dev-python/typing-extensions
- dev-python/typogrify
- dev-python/unrardll
- dev-python/urllib3
- dev-python/urwid
- dev-python/vcs-versioning
- dev-python/voluptuous
- dev-python/waitress
- dev-python/watchdog
- dev-python/wcwidth
- dev-python/webencodings
- dev-python/wheel
- dev-python/wrapt
- dev-python/yarl
- dev-python/yt-dlp-ejs
- dev-python/zipp
- dev-qt/ads
- dev-qt/libqt5pas
- dev-qt/libqt6pas
- dev-qt/monkeystudio
- dev-qt/qcoro
- dev-qt/qhttpengine
- dev-qt/qmdnsengine
- dev-qt/qml-box2d
- dev-qt/qsystray
- dev-qt/qt5
- dev-qt/qt5_script
- dev-qt/qt6-3d
- dev-qt/qt6-5compat
- dev-qt/qt6-base
- dev-qt/qt6-charts
- dev-qt/qt6-connectivity
- dev-qt/qt6-datavis3d
- dev-qt/qt6-declarative
- dev-qt/qt6-doc
- dev-qt/qt6-examples
- dev-qt/qt6-graphs
- dev-qt/qt6-imageformats
- dev-qt/qt6-jdenticon
- dev-qt/qt6-languageserver
- dev-qt/qt6-location
- dev-qt/qt6-lottie
- dev-qt/qt6-multimedia
- dev-qt/qt6-networkauth
- dev-qt/qt6-positioning
- dev-qt/qt6-qtmqtt
- dev-qt/qt6-quick3d
- dev-qt/qt6-quick3dphysics
- dev-qt/qt6-quicktimeline
- dev-qt/qt6-scxml
- dev-qt/qt6-sensors
- dev-qt/qt6-serialport
- dev-qt/qt6-shadertools
- dev-qt/qt6-speech
- dev-qt/qt6-svg
- dev-qt/qt6-tools
- dev-qt/qt6-translations
- dev-qt/qt6-webchannel
- dev-qt/qt6-websockets
- dev-qt/qt6-webview
- dev-qt/qt_creator
- dev-qt/qtdropbox
- dev-qt/qthaikuplugins
- dev-qt/qtpbfimageplugin
- dev-qt/qtquickcontrols2
- dev-qt/qtstyleplugins
- dev-qt/qtwebengine
- dev-qt/qtwebkit
- dev-qt/todolistmanager
- dev-qt/wxqt
- dev-rust/corrosion
- dev-scheme/bytestructures
- dev-scheme/guile
- dev-scheme/guile_gnutls
- dev-util/cmocka
- dev-util/codeblocks
- dev-util/cutter
- dev-util/dialog
- dev-util/dj64
- dev-util/geany
- dev-util/geany-plugins
- dev-util/gertty
- dev-util/kdevelop_php
- dev-util/kdevelop_python
- dev-util/lsp_dragonscript
- dev-util/mdds
- dev-util/opencl_headers
- dev-util/plog
- dev-util/posixtestsuite
- dev-util/r2dec_js
- dev-util/redasm
- dev-util/robin-map
- dev-util/seer
- dev-util/sourcetrail
- dev-util/spirv-headers
- dev-util/vulkan-headers
- dev-vcs/fuel
- dev-vcs/git_cola
- dev-vcs/git_flow
- dev-vcs/gitqlient
- dev-vcs/guitar
- dev-vcs/libfossil
- dev-vcs/qgit
- games-action/aaaa
- games-action/another_world
- games-action/armagetronad
- games-action/betterspades
- games-action/btanks
- games-action/bugdom
- games-action/classicube
- games-action/cro_mag_rally
- games-action/dave_gnukem
- games-action/ddnet
- games-action/deathchase3d
- games-action/endless_sky
- games-action/extreme_tuxracer
- games-action/flashback
- games-action/gltron
- games-action/heart_of_darkness
- games-action/luanti
- games-action/lugaru
- games-action/maelstrom
- games-action/mightymike
- games-action/nanosaur
- games-action/omnispeak_keen4
- games-action/openclonk
- games-action/openjazz
- games-action/ottomatic
- games-action/postal
- games-action/powermanga
- games-action/sdl_bomber
- games-action/supermariowar
- games-action/supertuxkart
- games-action/teeworlds
- games-action/terrarium
- games-action/tuxracer
- games-action/tuxracer_data
- games-action/xash3d
- games-arcade/airstrike
- games-arcade/alex4
- games-arcade/alienblaster
- games-arcade/antigravitaattori
- games-arcade/aquaria
- games-arcade/astromenace
- games-arcade/asylum
- games-arcade/blobbyvolley2
- games-arcade/bumprace
- games-arcade/burgerspace
- games-arcade/caveexpress
- games-arcade/cavepacker
- games-arcade/ccatch
- games-arcade/ccleste
- games-arcade/cdogs_sdl
- games-arcade/circuslinux
- games-arcade/digger
- games-arcade/edgar
- games-arcade/f1spirit
- games-arcade/freegish
- games-arcade/frogatto
- games-arcade/frozen_bubble
- games-arcade/giddy3
- games-arcade/gish
- games-arcade/goonies
- games-arcade/hikounomizu
- games-arcade/kobodeluxe
- games-arcade/kraptor
- games-arcade/lbreakout2_levels
- games-arcade/lbreakout2_themes
- games-arcade/lbreakouthd
- games-arcade/li_ri
- games-arcade/mog
- games-arcade/moleinvasion
- games-arcade/moleinvasion_music
- games-arcade/mrboom_libretro
- games-arcade/nxengine
- games-arcade/open-supaplex
- games-arcade/openclaw
- games-arcade/openmortal
- games-arcade/opensyobonaction
- games-arcade/opentyrian
- games-arcade/opentyrian_data
- games-arcade/penguin_command
- games-arcade/puckman
- games-arcade/roadfighter
- games-arcade/rocksndiamonds
- games-arcade/sdl-sopwith
- games-arcade/sdlinvaders
- games-arcade/sdlpop
- games-arcade/sdlscavenger
- games-arcade/slimevolley
- games-arcade/srb2
- games-arcade/srb2_data
- games-arcade/starfighter
- games-arcade/super_transball
- games-arcade/supertux
- games-arcade/tecnoballz
- games-arcade/tuxpuck
- games-arcade/vangers
- games-arcade/vvvvvv
- games-arcade/vvvvvv_data
- games-arcade/xrick
- games-arcade/xrick_libretro
- games-board/54321
- games-board/chessx
- games-board/connectagram
- games-board/dreamchess
- games-board/gaiachess
- games-board/gambit
- games-board/peg-e
- games-board/qsolocards
- games-board/simsu
- games-board/solitaire-mahjong
- games-emulation/blastem_libretro
- games-emulation/bsnes_libretro
- games-emulation/desmume_libretro
- games-emulation/dolphin_emu
- games-emulation/dosbox
- games-emulation/dosbox-x
- games-emulation/dosbox_libretro
- games-emulation/dosbox_pure_libretro
- games-emulation/es-de
- games-emulation/fbneo
- games-emulation/fbneo_libretro
- games-emulation/fceumm_libretro
- games-emulation/fceux
- games-emulation/flycast_libretro
- games-emulation/freeintv_libretro
- games-emulation/gambatte_libretro
- games-emulation/gearboy_libretro
- games-emulation/gearcoleco_libretro
- games-emulation/gearsystem_libretro
- games-emulation/genesis_plus_gx_libretro
- games-emulation/genesis_plus_gx_wide_libretro
- games-emulation/geolith_libretro
- games-emulation/glukalka
- games-emulation/gpsp_libretro
- games-emulation/gw_libretro
- games-emulation/handy_libretro
- games-emulation/mame2003_plus_libretro
- games-emulation/mednafen_gba_libretro
- games-emulation/mednafen_lynx_libretro
- games-emulation/mednafen_ngp_libretro
- games-emulation/mednafen_pce_fast_libretro
- games-emulation/mednafen_pce_libretro
- games-emulation/mednafen_pcfx_libretro
- games-emulation/mednafen_psx_hw_libretro
- games-emulation/mednafen_psx_libretro
- games-emulation/mednafen_saturn_libretro
- games-emulation/mednafen_supergrafx_libretro
- games-emulation/mednafen_vb_libretro
- games-emulation/mednafen_wswan_libretro
- games-emulation/melonds
- games-emulation/melonds_libretro
- games-emulation/mesen_libretro
- games-emulation/meteor_libretro
- games-emulation/mgba_libretro
- games-emulation/mupen64plus
- games-emulation/mupen64plus_next_libretro
- games-emulation/neocd_libretro
- games-emulation/nestopia_libretro
- games-emulation/o2em_libretro
- games-emulation/opera_libretro
- games-emulation/parallel_n64_libretro
- games-emulation/pcsx_rearmed_libretro
- games-emulation/picodrive_libretro
- games-emulation/pin8
- games-emulation/pokemini_libretro
- games-emulation/ppsspp
- games-emulation/retroarch
- games-emulation/retroarch_assets
- games-emulation/sameboy_libretro
- games-emulation/snes9x_libretro
- games-emulation/stella2014_libretro
- games-emulation/stella_libretro
- games-emulation/vba_next_libretro
- games-emulation/vecx_libretro
- games-emulation/vice_libretro
- games-emulation/virtualjaguar_libretro
- games-emulation/yabause_libretro
- games-emulation/z26
- games-engines/3dengine_libretro
- games-engines/cannonball_libretro
- games-engines/dragengine
- games-engines/easyrpg_libretro
- games-engines/eepp
- games-engines/klystron
- games-engines/openlara_libretro
- games-engines/openmw
- games-engines/reminiscence_libretro
- games-engines/scummvm
- games-engines/scummvm_libretro
- games-engines/solarus
- games-fps/assaultcube
- games-fps/chexquest
- games-fps/chexquest3
- games-fps/cube2tesseract
- games-fps/dhewm3
- games-fps/doom_shareware
- games-fps/freedoom
- games-fps/gzdoom
- games-fps/hacx
- games-fps/lab3d
- games-fps/openarena
- games-fps/openarena_data
- games-fps/openjk_academy
- games-fps/openjk_outcast
- games-fps/quake3
- games-fps/quakespasm
- games-fps/sauerbraten
- games-fps/serious_sam
- games-fps/surrealengine
- games-fps/tyrquake_libretro
- games-fps/uhexen2
- games-fps/uzdoom
- games-fps/yamagi-quake2
- games-kids/abe
- games-kids/dragonmemory
- games-kids/gcompris
- games-kids/tuxtype
- games-misc/aceofwands
- games-misc/craft_libretro
- games-mud/mudlet
- games-puzzle/2048_libretro
- games-puzzle/abrick
- games-puzzle/amoebax
- games-puzzle/blobwars
- games-puzzle/blockout2
- games-puzzle/color-lines
- games-puzzle/colorcode
- games-puzzle/cutemaze
- games-puzzle/dynamate
- games-puzzle/fish-fillets
- games-puzzle/flobopuyo
- games-puzzle/freegemas
- games-puzzle/gemdropx
- games-puzzle/gemz
- games-puzzle/gnurobbo
- games-puzzle/gottet
- games-puzzle/hex_a_hop
- games-puzzle/hexalate
- games-puzzle/icebreaker
- games-puzzle/jezziku
- games-puzzle/kaiten-patissier
- games-puzzle/laserkombat
- games-puzzle/lmarbles
- games-puzzle/ltris
- games-puzzle/mirrormagic
- games-puzzle/monsterz
- games-puzzle/neverball
- games-puzzle/numptyphysics
- games-puzzle/pathological
- games-puzzle/pingus
- games-puzzle/pipepanic
- games-puzzle/rezerwar
- games-puzzle/sdllopan
- games-puzzle/tanglet
- games-puzzle/tbe
- games-puzzle/tetzle
- games-puzzle/tworld
- games-roguelike/crawl
- games-roguelike/sais
- games-roguelike/scourge
- games-roguelike/scourge_data
- games-rpg/arx_libertatis
- games-rpg/catchchallenger
- games-rpg/dead_ascend
- games-rpg/devilutionx
- games-rpg/devilutionx_extras
- games-rpg/diablo_shareware
- games-rpg/eternal_lands
- games-rpg/fheroes2
- games-rpg/flare
- games-rpg/flare_mod_nonamemod
- games-rpg/flare_mod_polymorphable
- games-rpg/freedroidrpg
- games-rpg/manaplus
- games-simulation/flightgear
- games-simulation/freerct
- games-simulation/lincity_ng
- games-simulation/opencity
- games-simulation/openttd
- games-simulation/openttd_gfx
- games-simulation/openttd_msx
- games-simulation/openttd_sfx
- games-simulation/raceintospace
- games-simulation/simutrans
- games-simulation/simutrans_pak128
- games-simulation/simutrans_pak64
- games-simulation/singularity
- games-simulation/thepowdertoy
- games-sports/ballsmacker
- games-sports/billardgl
- games-sports/dustrac
- games-sports/foobillardplus
- games-sports/speed-dreams
- games-sports/xmoto
- games-strategy/0ad
- games-strategy/0ad_data
- games-strategy/1oom
- games-strategy/7kaa
- games-strategy/7kaa-music
- games-strategy/boswars
- games-strategy/colobot
- games-strategy/colobot_data
- games-strategy/crimson
- games-strategy/eggchess
- games-strategy/freeciv
- games-strategy/globulation2
- games-strategy/homeworld_sdl
- games-strategy/julius
- games-strategy/openxcom
- games-strategy/s25rttr
- games-strategy/uqm
- games-strategy/warmux
- games-strategy/widelands
- gnome-base/dconf-editor
- gnome-base/gsettings-desktop-schemas
- gnome-extra/libgsf
- gnome-extra/yelp-xsl
- gui-libs/kddockwidgets
- haiku-apps/3dmov
- haiku-apps/aalibtranslator
- haiku-apps/album
- haiku-apps/aplayer
- haiku-apps/archiver
- haiku-apps/armyknife
- haiku-apps/artpaint
- haiku-apps/beaccessible
- haiku-apps/beacon
- haiku-apps/beam
- haiku-apps/becasso
- haiku-apps/beezer
- haiku-apps/beget
- haiku-apps/behappy
- haiku-apps/beindexed
- haiku-apps/bemobile
- haiku-apps/beohms
- haiku-apps/bepdf
- haiku-apps/bephotomagic
- haiku-apps/bepodder
- haiku-apps/bescreencapture
- haiku-apps/beton
- haiku-apps/bghostview
- haiku-apps/bgswitch
- haiku-apps/blogpositive
- haiku-apps/burnitnow
- haiku-apps/calendar
- haiku-apps/capitalbe
- haiku-apps/caya
- haiku-apps/chat_o_matic
- haiku-apps/cherry_blossom
- haiku-apps/clipdinger
- haiku-apps/clockwerk
- haiku-apps/cmake_haiku
- haiku-apps/converttolf
- haiku-apps/djvutranslator
- haiku-apps/djvuviewer
- haiku-apps/doctranslator
- haiku-apps/documentviewer
- haiku-apps/drumcircle
- haiku-apps/einsteinium
- haiku-apps/exrtranslator
- haiku-apps/fairtrade
- haiku-apps/fakbetur
- haiku-apps/feedgator
- haiku-apps/ffmpeggui
- haiku-apps/filer
- haiku-apps/genio
- haiku-apps/haikuplot
- haiku-apps/haikuporter
- haiku-apps/haikutodo
- haiku-apps/haikutwitter
- haiku-apps/haikuutils
- haiku-apps/haipo
- haiku-apps/haiqr
- haiku-apps/hare
- haiku-apps/havoc
- haiku-apps/heictranslator
- haiku-apps/heidi
- haiku-apps/helios
- haiku-apps/hyperstudio
- haiku-apps/ideam
- haiku-apps/internalmidi
- haiku-apps/jxl_translator
- haiku-apps/koder
- haiku-apps/kottan
- haiku-apps/kovel
- haiku-apps/launchpad
- haiku-apps/lava
- haiku-apps/maps
- haiku-apps/masterpiece
- haiku-apps/medo
- haiku-apps/mev
- haiku-apps/midisynth
- haiku-apps/mkdepend
- haiku-apps/nanosvgtranslator
- haiku-apps/networker
- haiku-apps/optipngtranslator
- haiku-apps/paladin
- haiku-apps/pdftranslator
- haiku-apps/pe
- haiku-apps/pecobeat
- haiku-apps/photograbber
- haiku-apps/pogger
- haiku-apps/ponyexpress
- haiku-apps/projectconceptor
- haiku-apps/puremail
- haiku-apps/purewriter
- haiku-apps/qoitranslator
- haiku-apps/recibe
- haiku-apps/renga
- haiku-apps/rez
- haiku-apps/sanity
- haiku-apps/sawteeth
- haiku-apps/scriptureguide
- haiku-apps/seeker
- haiku-apps/sequitur
- haiku-apps/shanty
- haiku-apps/simplyvorbis
- haiku-apps/stlover
- haiku-apps/streamradio
- haiku-apps/sum_it
- haiku-apps/svgear
- haiku-apps/symetrie
- haiku-apps/tesseracttranslator
- haiku-apps/textworker
- haiku-apps/torrentor
- haiku-apps/trackergrep
- haiku-apps/trackgit
- haiku-apps/ubertuber
- haiku-apps/ultradv
- haiku-apps/uploadit
- haiku-apps/urftranslator
- haiku-apps/usbdeskbar
- haiku-apps/vncserver
- haiku-apps/waveview
- haiku-apps/whisper
- haiku-apps/windowtailor
- haiku-apps/xmlbmessage
- haiku-apps/xpmtranslator
- haiku-apps/xrs
- haiku-apps/yab_buildfactory
- haiku-apps/yab_ide
- haiku-apps/yab_localizer
- haiku-data/be_book
- haiku-data/ca_root_certificates
- haiku-data/ca_root_certificates_java
- haiku-data/generaluser_gs
- haiku-data/haiku_userguide
- haiku-data/haiku_welcome
- haiku-data/sounds_community
- haiku-data/themes
- haiku-data/timgmsoundfont
- haiku-data/wallpaper_community
- haiku-data/wallpaper_unsplash
- haiku-data/yab_documentation
- haiku-games/besol
- haiku-games/criticalmass
- haiku-games/guitarmaster
- haiku-games/nogravity
- haiku-games/puri
- haiku-games/w6
- haiku-libs/ale
- haiku-libs/haikuwebkit
- haiku-libs/interface_elements
- haiku-libs/libavlduptree
- haiku-libs/libburndevice
- haiku-libs/libimagemanip
- haiku-libs/libmdi
- haiku-libs/libprefs
- haiku-libs/libsanta
- haiku-libs/libwalter
- haiku-libs/media_helpers
- haiku-libs/sagebrush
- haiku-libs/sockhop
- haiku-misc/barrier_haiku
- haiku-misc/cloud_init
- haiku-misc/flatstyle
- haiku-misc/gadgeteer
- haiku-misc/haiku-on
- haiku-misc/iff_ilbm_translator
- haiku-misc/quicktour
- haiku-misc/ssh_askpass
- haiku-misc/synergy_haiku
- haiku-misc/yoshi
- kde-apps/akonadi
- kde-apps/akonadi-calendar
- kde-apps/akonadi-contacts
- kde-apps/akonadi-mime
- kde-apps/akonadi-notes
- kde-apps/akonadi-search
- kde-apps/akregator
- kde-apps/analitza
- kde-apps/arianna
- kde-apps/ark
- kde-apps/baloo-widgets
- kde-apps/blinken
- kde-apps/bomber
- kde-apps/bovo
- kde-apps/calendarsupport
- kde-apps/cantor
- kde-apps/dolphin
- kde-apps/dolphin-plugins
- kde-apps/eventviews
- kde-apps/ffmpegthumbs
- kde-apps/filelight
- kde-apps/granatier
- kde-apps/grantleetheme
- kde-apps/itinerary
- kde-apps/kaccounts_integration
- kde-apps/kaccounts_providers
- kde-apps/kalm
- kde-apps/kalzium
- kde-apps/kanagram
- kde-apps/kapman
- kde-apps/kapptemplate
- kde-apps/katomic
- kde-apps/kbackup
- kde-apps/kbibtex
- kde-apps/kblackbox
- kde-apps/kblocks
- kde-apps/kbounce
- kde-apps/kbreakout
- kde-apps/kbruch
- kde-apps/kcachegrind
- kde-apps/kcalc
- kde-apps/kcalutils
- kde-apps/kcharselect
- kde-apps/kde-dev-utils
- kde-apps/kde-qdoc-common
- kde-apps/kdebugsettings
- kde-apps/kdeedu-data
- kde-apps/kdegraphics-mobipocket
- kde-apps/kdegraphics-thumbnailers
- kde-apps/kdenlive
- kde-apps/kdesdk-thumbnailers
- kde-apps/kdialog
- kde-apps/kdiamond
- kde-apps/kdominate
- kde-apps/kfourinline
- kde-apps/kgeography
- kde-apps/kget
- kde-apps/kgoldrunner
- kde-apps/khangman
- kde-apps/khealthcertificate
- kde-apps/kidentitymanagement
- kde-apps/kig
- kde-apps/kigo
- kde-apps/kimap
- kde-apps/kio-extras
- kde-apps/kirigami-gallery
- kde-apps/kiriki
- kde-apps/kiten
- kde-apps/kitinerary
- kde-apps/kjumpingcube
- kde-apps/kldap
- kde-apps/klettres
- kde-apps/klickety
- kde-apps/klines
- kde-apps/kmahjongg
- kde-apps/kmailtransport
- kde-apps/kmbox
- kde-apps/kmime
- kde-apps/kmines
- kde-apps/kmplot
- kde-apps/knavalbattle
- kde-apps/knetwalk
- kde-apps/knights
- kde-apps/kolf
- kde-apps/kollision
- kde-apps/kommit
- kde-apps/komodo
- kde-apps/kompare
- kde-apps/kontactinterface
- kde-apps/kpimtextedit
- kde-apps/kpkpass
- kde-apps/kqtquickcharts
- kde-apps/krdc
- kde-apps/kreversi
- kde-apps/kruler
- kde-apps/kshisen
- kde-apps/ksirk
- kde-apps/ksmtp
- kde-apps/ksnakeduel
- kde-apps/ksquares
- kde-apps/ksudoku
- kde-apps/ksystemlog
- kde-apps/ktnef
- kde-apps/ktouch
- kde-apps/ktrip
- kde-apps/ktuberling
- kde-apps/kubrick
- kde-apps/libgravatar
- kde-apps/libkcddb
- kde-apps/libkdcraw
- kde-apps/libkdegames
- kde-apps/libkdepim
- kde-apps/libkeduvocdocument
- kde-apps/libkexiv2
- kde-apps/libkgapi
- kde-apps/libkleo
- kde-apps/libkmahjongg
- kde-apps/libkomparediff2
- kde-apps/libksane
- kde-apps/libksieve
- kde-apps/lokalize
- kde-apps/lskat
- kde-apps/marknote
- kde-apps/massif-visualizer
- kde-apps/messagelib
- kde-apps/minuet
- kde-apps/okteta
- kde-apps/okular
- kde-apps/optiimage
- kde-apps/palapeli
- kde-apps/picmi
- kde-apps/pimcommon
- kde-apps/rocs
- kde-apps/skrooge
- kde-apps/step
- kde-apps/svgpart
- kde-apps/tellico
- kde-apps/umbrello
- kde-base/gwenview
- kde-base/kate
- kde-base/kolourpaint
- kde-base/kstars
- kde-base/kwave
- kde-base/kwrite
- kde-base/marble
- kde-frameworks/attica
- kde-frameworks/baloo
- kde-frameworks/bluez-qt
- kde-frameworks/breeze-icons
- kde-frameworks/extra-cmake-modules
- kde-frameworks/frameworkintegration
- kde-frameworks/kactivities
- kde-frameworks/kactivities-stats
- kde-frameworks/kapidox
- kde-frameworks/karchive
- kde-frameworks/kauth
- kde-frameworks/kbookmarks
- kde-frameworks/kcalendarcore
- kde-frameworks/kcmutils
- kde-frameworks/kcodecs
- kde-frameworks/kcolorscheme
- kde-frameworks/kcompletion
- kde-frameworks/kconfig
- kde-frameworks/kconfigwidgets
- kde-frameworks/kcontacts
- kde-frameworks/kcoreaddons
- kde-frameworks/kcrash
- kde-frameworks/kdav
- kde-frameworks/kdbusaddons
- kde-frameworks/kdeclarative
- kde-frameworks/kded
- kde-frameworks/kdelibs4support
- kde-frameworks/kdesignerplugin
- kde-frameworks/kdesu
- kde-frameworks/kdewebkit
- kde-frameworks/kdnssd
- kde-frameworks/kdoctools
- kde-frameworks/kemoticons
- kde-frameworks/kfilemetadata
- kde-frameworks/kglobalaccel
- kde-frameworks/kguiaddons
- kde-frameworks/kholidays
- kde-frameworks/khtml
- kde-frameworks/ki18n
- kde-frameworks/kiconthemes
- kde-frameworks/kidletime
- kde-frameworks/kimageformats
- kde-frameworks/kinit
- kde-frameworks/kio
- kde-frameworks/kirigami
- kde-frameworks/kitemmodels
- kde-frameworks/kitemviews
- kde-frameworks/kjobwidgets
- kde-frameworks/kjs
- kde-frameworks/kmime
- kde-frameworks/knewstuff
- kde-frameworks/knotifications
- kde-frameworks/knotifyconfig
- kde-frameworks/kpackage
- kde-frameworks/kparts
- kde-frameworks/kpeople
- kde-frameworks/kplotting
- kde-frameworks/kpty
- kde-frameworks/kquickcharts
- kde-frameworks/kross
- kde-frameworks/krunner
- kde-frameworks/kservice
- kde-frameworks/kstatusnotifieritem
- kde-frameworks/ksvg
- kde-frameworks/ksyntax_highlighting
- kde-frameworks/ktexteditor
- kde-frameworks/ktexttemplate
- kde-frameworks/ktextwidgets
- kde-frameworks/kunitconversion
- kde-frameworks/kuserfeedback
- kde-frameworks/kwallet
- kde-frameworks/kwidgetsaddons
- kde-frameworks/kwindowsystem
- kde-frameworks/kxmlgui
- kde-frameworks/plasma
- kde-frameworks/prison
- kde-frameworks/purpose
- kde-frameworks/qqc2-desktop-style
- kde-frameworks/solid
- kde-frameworks/sonnet
- kde-frameworks/syndication
- kde-frameworks/threadweaver
- kde-misc/kdiff3
- kde-misc/kio-gdrive
- kde-misc/krusader
- kde-misc/markdownpart
- kde-plasma/breeze
- kde-plasma/breeze-gtk
- kde-plasma/kde-cli-tools
- kde-plasma/kdecoration
- kde-plasma/plasma-activities
- kde-plasma/plasma-activities-stats
- kde-plasma/qqc2-breeze-style
- lxde-base/lxqt-menu-data
- mail-client/mailnews
- mail-client/scooby
- mail-client/trojita
- media-fonts/ahem
- media-fonts/anonymous_pro
- media-fonts/arabeyes_fonts
- media-fonts/b612
- media-fonts/caladea
- media-fonts/caligula
- media-fonts/cantarell
- media-fonts/cardo
- media-fonts/carlito
- media-fonts/cascadia_code
- media-fonts/clear_sans
- media-fonts/comic_neue
- media-fonts/courier_prime
- media-fonts/croscorefonts
- media-fonts/dejavu
- media-fonts/dotsies
- media-fonts/droid
- media-fonts/essays-1743
- media-fonts/fantasque_sans
- media-fonts/farsi_fonts
- media-fonts/fira_fonts
- media-fonts/firacode
- media-fonts/fontawesome
- media-fonts/fontutil
- media-fonts/gofont
- media-fonts/hack
- media-fonts/humor_sans
- media-fonts/ibm_plex
- media-fonts/inconsolata
- media-fonts/intel_one_mono
- media-fonts/inter
- media-fonts/jetbrains_mono
- media-fonts/jetbrains_mono_nerd
- media-fonts/kacst_fonts
- media-fonts/lateef_font
- media-fonts/lato_fonts
- media-fonts/liberation_fonts
- media-fonts/libertine
- media-fonts/lohit
- media-fonts/monoid
- media-fonts/mplus
- media-fonts/msttcorefonts
- media-fonts/nafees_nastaleeq
- media-fonts/nafees_riqa
- media-fonts/nanumfont
- media-fonts/noto
- media-fonts/noto_emoji
- media-fonts/noto_emoji_color
- media-fonts/noto_sans_cjk
- media-fonts/noto_serif_cjk
- media-fonts/ocr
- media-fonts/open_sans
- media-fonts/opendyslexic
- media-fonts/overpass
- media-fonts/paratype
- media-fonts/proggy_fonts
- media-fonts/recursive
- media-fonts/roboto
- media-fonts/scheherazade_font
- media-fonts/source_pro
- media-fonts/symbola
- media-fonts/terminus_ttf
- media-fonts/tex_gyre
- media-fonts/ubuntu_font_family
- media-fonts/ukijorgfonts
- media-fonts/unifont
- media-fonts/urw_base35_fonts
- media-fonts/vl_gothic
- media-fonts/vollkorn
- media-fonts/wqy_microhei
- media-fonts/wqy_zenhei
- media-fonts/x_series_fonts
- media-gfx/azpainter
- media-gfx/blender
- media-gfx/digikam
- media-gfx/drawpile
- media-gfx/exiv2
- media-gfx/flameshot
- media-gfx/fotowall
- media-gfx/glaxnimate
- media-gfx/gmic
- media-gfx/graphite2
- media-gfx/imagemagick
- media-gfx/imageplay
- media-gfx/kgraphviewer
- media-gfx/krita
- media-gfx/kseexpr
- media-gfx/kumoworks
- media-gfx/leocad
- media-gfx/libimagequant
- media-gfx/librecad
- media-gfx/luminance_hdr
- media-gfx/mypaint_brushes
- media-gfx/nifskope
- media-gfx/nomacs
- media-gfx/opencsg
- media-gfx/openscad
- media-gfx/openvdb
- media-gfx/pencil2d
- media-gfx/photivo
- media-gfx/phototonic
- media-gfx/potrace
- media-gfx/qcad
- media-gfx/qrencode
- media-gfx/qview
- media-gfx/scantailor-advanced
- media-gfx/superslicer
- media-gfx/tuxpaint
- media-gfx/tuxpaint-stamps
- media-gfx/valentina
- media-gfx/wings
- media-gfx/yacreader
- media-libs/agar
- media-libs/alembic
- media-libs/almp3
- media-libs/alogg (no recipe file)
- media-libs/avisynthplus
- media-libs/boca
- media-libs/esdl
- media-libs/fblend
- media-libs/flif
- media-libs/glpng
- media-libs/glycin
- media-libs/gosu
- media-libs/gst_thumbnailers
- media-libs/guilib
- media-libs/im
- media-libs/libbpg
- media-libs/libfpx
- media-libs/libfresample
- media-libs/libmetalink
- media-libs/libmkv
- media-libs/libnsbmp
- media-libs/libnsgif
- media-libs/libsdl3
- media-libs/libtimidity
- media-libs/libtxc_dxtn
- media-libs/libxcm
- media-libs/loadpng
- media-libs/mpvqt
- media-libs/opentimelineio
- media-libs/osl
- media-libs/partio
- media-libs/pdflib
- media-libs/ptex
- media-libs/raylib
- media-libs/rnnoise
- media-libs/roaraudio
- media-libs/schroedinger
- media-libs/sdl2_pango
- media-libs/sdl2_sound
- media-libs/sdl3_image
- media-libs/sdl3_ttf
- media-libs/sdl_rtf
- media-libs/sge
- media-libs/smjpeg
- media-libs/smpeg2
- media-libs/tg_owt
- media-libs/waave
- media-libs/zmusic
- media-plugins/clapper-enhancers
- media-plugins/mda_vst
- media-plugins/qmmp-plugin-pack
- media-sound/audacious
- media-sound/cantata
- media-sound/cantus
- media-sound/clementine
- media-sound/flacon
- media-sound/fluidlite
- media-sound/fluidsynth
- media-sound/freac
- media-sound/frescobaldi
- media-sound/furnace
- media-sound/gme_libretro
- media-sound/hivelytracker
- media-sound/hydrogen
- media-sound/kasts
- media-sound/lame
- media-sound/libadlmidi
- media-sound/lmms
- media-sound/mixxx
- media-sound/musescore
- media-sound/naspro
- media-sound/ocp
- media-sound/picard
- media-sound/protrekkr
- media-sound/qmmp
- media-sound/quimup
- media-sound/skympc
- media-sound/spotify_qt
- media-sound/strawberry
- media-sound/timidity-freepats
- media-sound/twolame
- media-sound/wavpack
- media-sound/zxtune
- media-video/avidemux
- media-video/cctv_viewer
- media-video/cine_encoder
- media-video/ffmpeg
- media-video/gnash
- media-video/mjpegtools
- media-video/mkvtoolnix
- media-video/openshot
- media-video/qmplay2
- media-video/qwinff
- media-video/rtmpdump
- media-video/smplayer
- media-video/smtube
- media-video/subtitlecomposer
- media-video/vcdimager
- meta-ports/meta_portsfile
- net-dns/c_ares
- net-fs/libnfs
- net-im/kotatogram-desktop
- net-im/neochat
- net-im/nheko
- net-im/psi_plus
- net-im/purple_discord
- net-im/purple_matrix
- net-im/qtox
- net-im/quaternion
- net-im/tokodon
- net-im/vacuum
- net-im/whatsie
- net-irc/konversation
- net-irc/quassel
- net-libs/cpr
- net-libs/fzssh
- net-libs/hubbub
- net-libs/ixwebsocket
- net-libs/kdsoap-ws-discovery-client
- net-libs/libasr
- net-libs/libblkmaker
- net-libs/libdatachannel
- net-libs/libdom
- net-libs/libnspsl
- net-libs/lit
- net-libs/luvi
- net-libs/luvit
- net-libs/tdlib
- net-misc/berdp
- net-misc/drawterm
- net-misc/dukto
- net-misc/gsasl
- net-misc/lagrange
- net-misc/yodownet
- net-misc/ytdl-gui
- net-nds/openldap
- net-news/alligator
- net-news/quiterss
- net-news/rssguard
- net-p2p/eiskaltdcpp
- net-p2p/ktorrent
- net-p2p/qbittorrent
- net-p2p/retroshare
- net-p2p/transmission
- net-voip/mumble
- net-voip/yate
- net-wireless/nitroshare
- net-www/gnash (no recipe file)
- sci-astronomy/celestia
- sci-astronomy/stellarium
- sci-astronomy/wcslib
- sci-biology/edfbrowser
- sci-calculators/speedcrunch
- sci-chemistry/maeparser
- sci-chemistry/openbabel
- sci-electronics/fireminipro
- sci-electronics/fritzing
- sci-electronics/ktechlab
- sci-electronics/ldmicroqt
- sci-electronics/liblxi
- sci-electronics/librepcb
- sci-electronics/minipro-gui
- sci-electronics/openboardview
- sci-electronics/pulseview
- sci-electronics/qelectrotech
- sci-electronics/savvycan
- sci-electronics/simulide
- sci-geosciences/gpxlab
- sci-geosciences/gpxsee
- sci-geosciences/librttopo
- sci-geosciences/qgis
- sci-libs/blaze
- sci-libs/cblas_reference
- sci-libs/lis
- sci-libs/openlibm
- sci-libs/primegen
- sci-libs/vmaf
- sci-mathematics/clipper2
- sci-mathematics/dsfmt
- sci-mathematics/manifold
- sci-mathematics/rkward
- sci-physics/bullet
- sci-visualization/gri
- sci-visualization/labplot
- sys-apps/dtc
- sys-apps/hwdata
- sys-apps/man-pages-posix
- sys-apps/qdirstat
- sys-apps/ultracopier
- sys-auth/libfprint
- sys-auth/openpam
- sys-block/sg3_utils
- sys-boot/edk2
- sys-boot/gnu-efi
- sys-boot/limine
- sys-boot/u-boot
- sys-devel/arm_none_eabi_binutils
- sys-devel/arm_none_eabi_gcc
- sys-devel/arm_none_eabi_gcc_nolibc
- sys-devel/autoconf_archive
- sys-devel/avr_binutils
- sys-devel/avr_gcc
- sys-devel/bc
- sys-devel/bin86
- sys-devel/binutils
- sys-devel/bison
- sys-devel/distcc
- sys-devel/flex
- sys-devel/fpcupdeluxe
- sys-devel/gcc
- sys-devel/gettext
- sys-devel/haiku-format
- sys-devel/ham
- sys-devel/jam
- sys-devel/jamfile_engine
- sys-devel/lemon
- sys-devel/libuuid
- sys-devel/llvm
- sys-devel/m4
- sys-devel/m68k_elf_binutils
- sys-devel/m68k_elf_gcc
- sys-devel/make
- sys-devel/mips64_elf_binutils
- sys-devel/mold
- sys-devel/openwatcom
- sys-devel/patch
- sys-devel/smallerc
- sys-devel/ucpp
- sys-fs/android_file_transfer
- sys-fs/fuse-exfat
- sys-fs/fuse-nfs
- sys-fs/fusesmb_haiku
- sys-fs/gphotofs
- sys-fs/ssh-fuse
- sys-libs/arm_none_eabi_newlib
- sys-libs/libdxfrw
- sys-libs/minizip-ng
- sys-libs/tinygl
- www-client/bezilla
- www-client/dooble
- www-client/falkon
- www-client/firefox
- www-client/floorp
- www-client/kristall
- www-client/ladybird
- www-client/librewolf
- www-client/netsurf
- www-client/otter-browser
- www-client/qutebrowser
- www-client/tor-browser
- www-client/waterfox
- www-client/weboob (no recipe file)
- www-misc/httraqt
- www-servers/robinhood
- x11-base/xorg-proto
- x11-doc/xorg_sgml_doctools
- x11-libs/cd
- x11-libs/lexilla
- x11-libs/scintilla
- x11-libs/xpm-pixbuf
- x11-misc/pcmanfm-qt
- x11-misc/synergy
- x11-misc/util_macros
- x11-misc/xaos
- x11-proto/xcb_proto
- x11-themes/adwaita-icon-theme
- x11-themes/adwaita-icon-theme-legacy
- x11-themes/haiku-svg-icon-theme

## Dropped on 2026-12-25

No solid use for the average person, or a fuller app already does it. The sources stay in the git history.

- Productivity-Office/eventual
- Desktop-Input/deskbareyes
- Desktop-Input/whereismymouse
- Desktop-Input/workspacenumber
- Development-Engineering/debugmonitor
- Files-Backup/ppviewer
- Files-Backup/querywatcher
- Internet-Networking/netpulse
- Internet-Networking/webwatch
- Productivity-Office/bsap
- Productivity-Office/remember

Second round, the same day:

- Files-Backup/befar
- Files-Backup/bafx
- Files-Backup/pecorename
- Graphics-Design/butterfly
- Productivity-Office/organizer
- Productivity-Office/takenotes
- System-Utilities/slayer
- Desktop-Input/8dock
- Development-Engineering/resourceedit
- Development-Engineering/microbe
- Development-Engineering/brie
- Development-Engineering/catkeyseditor
- Development-Engineering/flyingtroll
- Graphics-Design/filecropper
- Graphics-Design/taresizer
- Files-Backup/foldershaper
- Productivity-Office/binaryclock
- Productivity-Office/timebomb
- Productivity-Office/wakeup
- Productivity-Office/timecop
- System-Utilities/commandtimer
- Games/fortuna
- Multimedia-Audio/toner
- Multimedia-Audio/phantomlimb
- Multimedia-Audio/amc
- Multimedia-Audio/virtualbelive
- Internet-Networking/alivejournal

## Needs repair: not packaged

These work through a Tracker or input-server add-on. A package cannot carry an add-on yet, so the app would install and do nothing. `NO_PACKAGE` in their `CMakeLists.txt` keeps them out of the store; remove it when add-ons can be packaged.

- Desktop-Input/bamkeys
- Desktop-Input/keycursor
- Desktop-Input/universalscroller
- Desktop-Input/joystickutilizer
- System-Utilities/taskmanager
- Files-Backup/aesaddon
- Files-Backup/copynametoclipboard
- Files-Backup/openoriginpackage
- Graphics-Design/imagetoicon
- Files-Backup/snapshot
