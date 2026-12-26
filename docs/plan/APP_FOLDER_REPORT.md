# App folder report

Written by `python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py --all --report`. Do not edit it.

186 folders: 1 pass, 185 fail. 1488 findings are ours and 1541 are in code from another project.

Upstream means the file came from that project. It may have been changed here since. Upstream findings still count.

## Findings by rule

| Rule | Name | Ours | Upstream |
|---:|---|---:|---:|
| 1 | README complete | 136 | 0 |
| 2 | honest status | 166 | 0 |
| 3 | licence | 44 | 0 |
| 4 | one build entry point | 16 | 0 |
| 5 | recipe complete | 10 | 0 |
| 6 | patches explained | 42 | 0 |
| 7 | store category | 9 | 0 |
| 8 | dependencies listed | 19 | 0 |
| 9 | machine paths | 81 | 1 |
| 10 | SDK compiler only | 6 | 0 |
| 11 | nothing built or large in git | 8 | 0 |
| 12 | no secrets | 0 | 0 |
| 13 | stub markers | 232 | 1128 |
| 14 | do-nothing functions | 7 | 49 |
| 15 | dead controls | 5 | 81 |
| 16 | switched-off features | 451 | 273 |
| 17 | one platform path | 76 | 9 |
| 18 | test record | 180 | 0 |

## Folders

| Folder | Result | Ours | Upstream |
|---|---|---:|---:|
| Command-Line-Tools/7zip | FAIL | 2 | 0 |
| Command-Line-Tools/btop | FAIL | 4 | 0 |
| Command-Line-Tools/fd | FAIL | 2 | 0 |
| Command-Line-Tools/fzf | FAIL | 2 | 0 |
| Command-Line-Tools/mtr | FAIL | 2 | 0 |
| Command-Line-Tools/ncdu | FAIL | 2 | 0 |
| Desktop-Input/8dock | FAIL | 2 | 1 |
| Desktop-Input/bamkeys | FAIL | 2 | 0 |
| Desktop-Input/deskbareyes | FAIL | 2 | 0 |
| Desktop-Input/dockbert | FAIL | 2 | 12 |
| Desktop-Input/joystickutilizer | FAIL | 2 | 0 |
| Desktop-Input/keycursor | FAIL | 2 | 0 |
| Desktop-Input/keymapswitcher | FAIL | 4 | 7 |
| Desktop-Input/moe | FAIL | 14 | 0 |
| Desktop-Input/nightandday | FAIL | 2 | 0 |
| Desktop-Input/quicklaunch | FAIL | 2 | 0 |
| Desktop-Input/replicat | FAIL | 4 | 4 |
| Desktop-Input/screenkeyboard | FAIL | 6 | 0 |
| Desktop-Input/thememanager | FAIL | 2 | 48 |
| Desktop-Input/unicode_input_method | FAIL | 5 | 0 |
| Desktop-Input/universalscroller | FAIL | 2 | 0 |
| Desktop-Input/whereismymouse | FAIL | 2 | 0 |
| Desktop-Input/workspacenumber | FAIL | 2 | 0 |
| Development-Engineering/2dphysicsdemo | FAIL | 4 | 0 |
| Development-Engineering/app2png | FAIL | 2 | 0 |
| Development-Engineering/bebuilder | FAIL | 2 | 14 |
| Development-Engineering/brie | FAIL | 2 | 8 |
| Development-Engineering/catkeyseditor | FAIL | 2 | 0 |
| Development-Engineering/debugmonitor | FAIL | 1 | 0 |
| Development-Engineering/flyingtroll | FAIL | 2 | 0 |
| Development-Engineering/freecad | FAIL | 165 | 0 |
| Development-Engineering/hdialog | FAIL | 1 | 1 |
| Development-Engineering/jammin | FAIL | 2 | 63 |
| Development-Engineering/kanso-sdk | FAIL | 64 | 0 |
| Development-Engineering/microbe | FAIL | 3 | 4 |
| Development-Engineering/niue | FAIL | 2 | 9 |
| Development-Engineering/ponpokodiff | FAIL | 2 | 1 |
| Development-Engineering/resourceedit | FAIL | 2 | 30 |
| Development-Engineering/resourcer | FAIL | 5 | 23 |
| Development-Engineering/wine | FAIL | 78 | 0 |
| Development-Engineering/zookeeper | FAIL | 2 | 0 |
| Files-Backup/aesaddon | FAIL | 3 | 0 |
| Files-Backup/attrify | FAIL | 2 | 0 |
| Files-Backup/backup | FAIL | 2 | 0 |
| Files-Backup/bafx | FAIL | 2 | 0 |
| Files-Backup/batchrename | FAIL | 2 | 4 |
| Files-Backup/befar | FAIL | 2 | 8 |
| Files-Backup/copynametoclipboard | FAIL | 2 | 0 |
| Files-Backup/filwip | FAIL | 2 | 4 |
| Files-Backup/foldershaper | FAIL | 2 | 0 |
| Files-Backup/genesis_commander | FAIL | 2 | 8 |
| Files-Backup/openoriginpackage | FAIL | 2 | 0 |
| Files-Backup/pecorename | FAIL | 2 | 3 |
| Files-Backup/ppviewer | FAIL | 2 | 0 |
| Files-Backup/querywatcher | FAIL | 2 | 0 |
| Files-Backup/rawaes | FAIL | 1 | 0 |
| Files-Backup/rename | FAIL | 2 | 0 |
| Files-Backup/shredder | FAIL | 2 | 0 |
| Files-Backup/simplebackup | FAIL | 2 | 2 |
| Files-Backup/snapshot | FAIL | 2 | 1 |
| Files-Backup/trackrunner | FAIL | 3 | 13 |
| Files-Backup/trax | FAIL | 3 | 10 |
| Games/2pow | FAIL | 2 | 0 |
| Games/babybe | FAIL | 2 | 0 |
| Games/bebattle | FAIL | 1 | 0 |
| Games/becheckers | FAIL | 3 | 0 |
| Games/bemines | FAIL | 2 | 0 |
| Games/benettris | FAIL | 2 | 10 |
| Games/bespider | FAIL | 2 | 0 |
| Games/bevexed | FAIL | 3 | 0 |
| Games/bong | FAIL | 2 | 1 |
| Games/bshisen | FAIL | 2 | 16 |
| Games/bsnow | FAIL | 2 | 2 |
| Games/connect4 | FAIL | 2 | 0 |
| Games/conway | FAIL | 2 | 0 |
| Games/fortuna | FAIL | 2 | 0 |
| Games/gloom3d | FAIL | 2 | 0 |
| Games/hexvexed | FAIL | 2 | 0 |
| Games/lightsoff | FAIL | 2 | 1 |
| Games/matching-columns | FAIL | 2 | 0 |
| Games/minesweeper | FAIL | 2 | 0 |
| Games/peggy | FAIL | 2 | 0 |
| Games/scoundrel | FAIL | 2 | 0 |
| Games/superfreecell | FAIL | 2 | 0 |
| Graphics-Design/animator | FAIL | 5 | 0 |
| Graphics-Design/butterfly | FAIL | 2 | 1 |
| Graphics-Design/colors | FAIL | 2 | 1 |
| Graphics-Design/filecropper | FAIL | 2 | 0 |
| Graphics-Design/fontboy | FAIL | 2 | 3 |
| Graphics-Design/imagetoicon | FAIL | 2 | 0 |
| Graphics-Design/peek | FAIL | 2 | 0 |
| Graphics-Design/taresizer | FAIL | 2 | 1 |
| Graphics-Design/wonderbrush | FAIL | 134 | 0 |
| Internet-Networking/alivejournal | FAIL | 2 | 5 |
| Internet-Networking/bdirectconnect | FAIL | 2 | 22 |
| Internet-Networking/beshare | FAIL | 81 | 0 |
| Internet-Networking/chromium | FAIL | 34 | 0 |
| Internet-Networking/emailviews | FAIL | 27 | 0 |
| Internet-Networking/friss | FAIL | 2 | 27 |
| Internet-Networking/ftppositive | FAIL | 2 | 0 |
| Internet-Networking/goingdown | FAIL | 2 | 0 |
| Internet-Networking/haikuwebsearch | FAIL | 2 | 0 |
| Internet-Networking/iceweasel | FAIL | 14 | 0 |
| Internet-Networking/lanterna | FAIL | 18 | 0 |
| Internet-Networking/localsend | FAIL | 14 | 0 |
| Internet-Networking/mailhound | FAIL | 21 | 0 |
| Internet-Networking/netpulse | FAIL | 2 | 0 |
| Internet-Networking/rdepartures | FAIL | 17 | 0 |
| Internet-Networking/sotoportego | FAIL | 26 | 0 |
| Internet-Networking/telegram-desktop | FAIL | 65 | 0 |
| Internet-Networking/vision | FAIL | 2 | 34 |
| Internet-Networking/vncviewer | FAIL | 2 | 39 |
| Internet-Networking/vwget | FAIL | 2 | 0 |
| Internet-Networking/weather | FAIL | 2 | 0 |
| Internet-Networking/webwatch | FAIL | 2 | 0 |
| Multimedia-Audio/amc | FAIL | 2 | 0 |
| Multimedia-Audio/ardour | FAIL | 17 | 0 |
| Multimedia-Audio/auralillusion | FAIL | 2 | 3 |
| Multimedia-Audio/cdplayer | FAIL | 3 | 4 |
| Multimedia-Audio/drumku | FAIL | 9 | 0 |
| Multimedia-Audio/kasen | FAIL | 20 | 0 |
| Multimedia-Audio/mediaplayer | FAIL | 12 | 0 |
| Multimedia-Audio/mediawerks | FAIL | 120 | 873 |
| Multimedia-Audio/melt | FAIL | 2 | 0 |
| Multimedia-Audio/midikeyboard | FAIL | 2 | 0 |
| Multimedia-Audio/namku | FAIL | 3 | 0 |
| Multimedia-Audio/namp | FAIL | 8 | 0 |
| Multimedia-Audio/nanodot | FAIL | 4 | 3 |
| Multimedia-Audio/phantomlimb | FAIL | 2 | 0 |
| Multimedia-Audio/rktuner | FAIL | 2 | 0 |
| Multimedia-Audio/samedi | FAIL | 2 | 0 |
| Multimedia-Audio/sidplayer | FAIL | 3 | 11 |
| Multimedia-Audio/teslaviewer | FAIL | 10 | 0 |
| Multimedia-Audio/toner | FAIL | 2 | 0 |
| Multimedia-Audio/virtualbelive | FAIL | 2 | 28 |
| Productivity-Office/a_book | FAIL | 2 | 1 |
| Productivity-Office/assistant | FAIL | 29 | 0 |
| Productivity-Office/assistant-workspace | FAIL | 19 | 0 |
| Productivity-Office/atomo123 | FAIL | 33 | 0 |
| Productivity-Office/bdhcalc | FAIL | 2 | 1 |
| Productivity-Office/betex | FAIL | 3 | 32 |
| Productivity-Office/binaryclock | FAIL | 2 | 0 |
| Productivity-Office/bsap | FAIL | 3 | 6 |
| Productivity-Office/coveredcalc | FAIL | 4 | 20 |
| Productivity-Office/deeperpeople | FAIL | 2 | 2 |
| Productivity-Office/desknotes | FAIL | 2 | 0 |
| Productivity-Office/eventual | FAIL | 2 | 14 |
| Productivity-Office/finance | FAIL | 2 | 1 |
| Productivity-Office/functionplotter | FAIL | 2 | 0 |
| Productivity-Office/kmymoney | FAIL | 11 | 8 |
| Productivity-Office/libreoffice | FAIL | 50 | 0 |
| Productivity-Office/memochip | FAIL | 5 | 0 |
| Productivity-Office/mrpeeps | FAIL | 2 | 18 |
| Productivity-Office/organizer | FAIL | 2 | 7 |
| Productivity-Office/remember | FAIL | 2 | 0 |
| Productivity-Office/romannumbers | FAIL | 2 | 0 |
| Productivity-Office/stylededitplus | FAIL | 2 | 32 |
| Productivity-Office/takenotes | FAIL | 2 | 3 |
| Productivity-Office/timebomb | FAIL | 2 | 0 |
| Productivity-Office/timecop | FAIL | 2 | 1 |
| Productivity-Office/timetracker | FAIL | 2 | 0 |
| Productivity-Office/tolmach | FAIL | 2 | 2 |
| Productivity-Office/wakeup | FAIL | 2 | 0 |
| Productivity-Office/wordclock | FAIL | 2 | 1 |
| System-Libraries/audio-plugins | FAIL | 4 | 0 |
| System-Libraries/media | FAIL | 2 | 0 |
| System-Libraries/qt | FAIL | 7 | 3 |
| System-Libraries/system | FAIL | 2 | 0 |
| System-Libraries/text | FAIL | 2 | 0 |
| System-Libraries/x11 | FAIL | 9 | 0 |
| System-Utilities/beostilink | FAIL | 2 | 0 |
| System-Utilities/commandtimer | FAIL | 2 | 0 |
| System-Utilities/randomizer | FAIL | 2 | 4 |
| System-Utilities/runprogram | FAIL | 2 | 0 |
| System-Utilities/serviceswatcher | FAIL | 2 | 2 |
| System-Utilities/slayer | FAIL | 2 | 2 |
| System-Utilities/superprefs | FAIL | 2 | 0 |
| System-Utilities/systeminfo | FAIL | 2 | 0 |
| System-Utilities/taskmanager | FAIL | 2 | 8 |
| System-Utilities/tipster | FAIL | 2 | 0 |
| Unfinished/freerdp | FAIL | 9 | 0 |
| Unfinished/hakidecors | FAIL | 2 | 8 |
| Unfinished/iff_catalog | FAIL | 0 | 2 |
| Unfinished/mpv | FAIL | 3 | 0 |
| Unfinished/qemu | FAIL | 9 | 0 |
| Unfinished/transplus | PASS | 0 | 0 |

## Where they are

### Command-Line-Tools/7zip

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Command-Line-Tools/btop

- 2 honest status: `README.md` line 8
- 6 patches explained: `gcc12.patch` line 1, 1
- 18 test record: `docs/test-record.txt` line 1

### Command-Line-Tools/fd

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Command-Line-Tools/fzf

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Command-Line-Tools/mtr

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Command-Line-Tools/ncdu

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/8dock

- 2 honest status: `README.md` line 8
- 13 stub markers: `HandleView.cpp` line 25 (upstream: 8dock)
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/bamkeys

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/deskbareyes

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/dockbert

- 2 honest status: `README.md` line 8
- 13 stub markers: `InnerPanelIcons.cpp` line 1259 (upstream: dockbert)
- 13 stub markers: `PanelWindowView.cpp` line 243, 650 (upstream: dockbert)
- 13 stub markers: `TabListView.cpp` line 100, 131 (upstream: dockbert)
- 13 stub markers: `Utilities.h` line 482 (upstream: dockbert)
- 14 do-nothing functions: `Bubble.h` line 43 (upstream: dockbert)
- 14 do-nothing functions: `Utilities.h` line 534, 535, 536 (upstream: dockbert)
- 16 switched-off features: `InnerPanel.cpp` line 1325 (upstream: dockbert)
- 16 switched-off features: `InnerPanel.h` line 284 (upstream: dockbert)
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/joystickutilizer

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/keycursor

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/keymapswitcher

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 13 stub markers: `Settings.cpp` line 6 (upstream: keymapswitcher)
- 13 stub markers: `SwitchFilter.cpp` line 342 (upstream: keymapswitcher)
- 16 switched-off features: `DeskView.cpp` line 36 (upstream: keymapswitcher)
- 16 switched-off features: `Settings.cpp` line 16 (upstream: keymapswitcher)
- 16 switched-off features: `SettingsWindow.cpp` line 40 (upstream: keymapswitcher)
- 16 switched-off features: `SwitchFilter.cpp` line 75, 159 (upstream: keymapswitcher)
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/moe

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 16 switched-off features: `source/MoeAppUtils.cpp` line 216
- 17 one platform path: `source/MoeActiveWindowWatcher.cpp` line 267
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/nightandday

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/quicklaunch

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/replicat

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 16 switched-off features: `VuKitten.cpp` line 68, 135, 275, 551 (upstream: replicat)
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/screenkeyboard

- 1 README complete: `README.md` line 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1, 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/thememanager

- 2 honest status: `README.md` line 8
- 13 stub markers: `src/BeThemeImporter.cpp` line 55 (upstream: thememanager)
- 13 stub markers: `src/MSThemeImporter.cpp` line 502, 541, 626, 628, 674 (upstream: thememanager)
- 13 stub markers: `src/ThemeInterfaceView.cpp` line 263, 264, 267, 269 (upstream: thememanager)
- 13 stub markers: `src/ThemeManager.cpp` line 67, 71, 657, 815, 1022, 1044, 1299, 1447, 1480, 1504 (upstream: thememanager)
- 13 stub markers: `src/Utils.cpp` line 302 (upstream: thememanager)
- 13 stub markers: `src/addons/BackgroundsAddon.cpp` line 256 (upstream: thememanager)
- 13 stub markers: `src/addons/BeOSWindowDecorAddon.cpp` line 276 (upstream: thememanager)
- 13 stub markers: `src/addons/HaikuUISettingsAddon.cpp` line 58, 190, 291, 385 (upstream: thememanager)
- 13 stub markers: `src/addons/HaikuWindowDecorAddon.cpp` line 48 (upstream: thememanager)
- 13 stub markers: `src/addons/PeAddon.cpp` line 256 (upstream: thememanager)
- 13 stub markers: `src/addons/SoundsAddon.cpp` line 228 (upstream: thememanager)
- 13 stub markers: `src/addons/TerminalAddon.cpp` line 158, 159, 162, 299, 561 (upstream: thememanager)
- 13 stub markers: `src/addons/WinampSkinAddon.cpp` line 177 (upstream: thememanager)
- 16 switched-off features: `src/MSThemeImporter.cpp` line 233 (upstream: thememanager)
- 16 switched-off features: `src/ThemeInterfaceView.cpp` line 358 (upstream: thememanager)
- 16 switched-off features: `src/ViewItem.cpp` line 40 (upstream: thememanager)
- 16 switched-off features: `src/addons/HaikuWindowDecorAddon.cpp` line 49, 222, 269 (upstream: thememanager)
- 17 one platform path: `src/ScreenshotView.cpp` line 49 (upstream: thememanager)
- 17 one platform path: `src/ThemeManager.cpp` line 478 (upstream: thememanager)
- 17 one platform path: `src/addons/DeskbarAddon.cpp` line 16 (upstream: thememanager)
- 17 one platform path: `src/addons/TerminalAddon.cpp` line 284, 664, 701 (upstream: thememanager)
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/unicode_input_method

- 1 README complete: `README.md` line 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/universalscroller

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/whereismymouse

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Desktop-Input/workspacenumber

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/2dphysicsdemo

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/app2png

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/bebuilder

- 2 honest status: `README.md` line 8
- 13 stub markers: `V0.5.2BeBuilder/CodeGenerator/ProjectCodeGenerator.cpp` line 125, 280 (upstream: bebuilder)
- 14 do-nothing functions: `V0.5.2BeBuilder/CodeLine.cpp` line 128 (upstream: bebuilder)
- 15 dead controls: `V0.5.2BeBuilder/BuilderMenu.cpp` line 16, 17, 18, 19, 23, 24, 26, 27, 36, 37, 64 (upstream: bebuilder)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/brie

- 2 honest status: `README.md` line 8
- 15 dead controls: `FileWindow.cpp` line 172, 173, 174, 181 (upstream: brie)
- 15 dead controls: `HelpTipWindow.cpp` line 133 (upstream: brie)
- 15 dead controls: `NewProjectWindow.cpp` line 120, 123, 126 (upstream: brie)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/catkeyseditor

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/debugmonitor

- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/flyingtroll

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/freecad

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 7 store category: `.` line 1
- 16 switched-off features: `scripts/build-deps.sh` line 105, 106, 107, 108, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 183, 183, 187, 187, 190, 195, 196, 197, 198, 199, 200, 202, 203, 204, 205, 248
- 16 switched-off features: `scripts/build-pyside.sh` line 32, 41
- 16 switched-off features: `scripts/configure-freecad.sh` line 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 72, 73, 74
- 16 switched-off features: `scripts/enable-modules.sh` line 114, 145, 146, 147, 148, 149, 150, 152, 153, 156, 157, 234, 237, 239, 240, 250, 250, 295, 296, 297, 298, 299, 300, 301, 397, 399, 401, 402, 403, 404, 405, 406, 407, 409, 410, 411, 412, 413, 414, 416, 417, 418, 419
- 16 switched-off features: `scripts/rebuild-freecad-gcc13.sh` line 91, 91, 98, 98, 101, 104, 139, 140, 141, 143, 144, 146, 147, 148, 149, 170, 171, 172, 173, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 250, 251, 252
- 16 switched-off features: `scripts/rest-deps.sh` line 106, 136, 137, 138, 140, 141, 143, 144, 145, 146
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/hdialog

- 13 stub markers: `HDialog.cpp` line 176 (upstream: hdialog)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/jammin

- 2 honest status: `README.md` line 8
- 13 stub markers: `CompilerSettingsView.cpp` line 42, 47 (upstream: jammin)
- 13 stub markers: `GeneralSettingsView.cpp` line 28, 56 (upstream: jammin)
- 13 stub markers: `IncludeSettingsView.cpp` line 27, 36, 65, 144, 156, 168, 274, 298 (upstream: jammin)
- 13 stub markers: `JamFile.cpp` line 96, 178 (upstream: jammin)
- 13 stub markers: `JamMinApp.cpp` line 28, 104 (upstream: jammin)
- 13 stub markers: `JamMinWindow.cpp` line 28, 80, 138, 340, 468, 530, 555, 561, 622, 677, 697, 722, 832, 841, 845, 909, 941, 967, 968 (upstream: jammin)
- 13 stub markers: `LinkerSettingsView.cpp` line 39, 59, 120, 131, 178 (upstream: jammin)
- 13 stub markers: `ProjFileItem.h` line 72, 77 (upstream: jammin)
- 13 stub markers: `TargetConfig.cpp` line 78, 118, 126, 619, 658, 680, 696, 734, 752, 788, 794, 894 (upstream: jammin)
- 13 stub markers: `TargetSettingsWin.cpp` line 52, 57, 108, 229, 275, 290, 300 (upstream: jammin)
- 13 stub markers: `TargetSettingsWin.h` line 61 (upstream: jammin)
- 15 dead controls: `JMOpenFilePanel.cpp` line 52 (upstream: jammin)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/kanso-sdk

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1, 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `buildroot/package/kanso-flex/0001-build-AC_USE_SYSTEM_EXTENSIONS-in-configure.ac.patch` line 1
- 6 patches explained: `buildroot/package/kanso-flex/0002-build-make-it-possible-to-disable-the-build-of-the-f.patch` line 1
- 6 patches explained: `buildroot/package/kanso-flex/0003-build-make-it-possible-to-disable-the-build-of-the-d.patch` line 1
- 7 store category: `.` line 1
- 9 machine paths: `pc-gcc13/build-kanso-gcc13.sh` line 4, 5
- 10 SDK compiler only: `pc-gcc13/build-kanso-gcc13.sh` line 2
- 16 switched-off features: `buildroot/package/kanso-clang/kanso-clang.mk` line 39, 40, 41, 42, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57
- 16 switched-off features: `buildroot/package/kanso-flex/kanso-flex.mk` line 4, 19
- 16 switched-off features: `buildroot/package/kanso-gcc/kanso-gcc.mk` line 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49
- 16 switched-off features: `buildroot/package/kanso-rust/kanso-rust.mk` line 30
- 16 switched-off features: `pc-gcc13/build-kanso-gcc13.sh` line 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/microbe

- 2 honest status: `README.md` line 8
- 6 patches explained: `patches/microbe-20130728.patch` line 1
- 13 stub markers: `MainView.cpp` line 26 (upstream: microbe)
- 13 stub markers: `MainWindow.cpp` line 81 (upstream: microbe)
- 13 stub markers: `TextRange.cpp` line 37 (upstream: microbe)
- 14 do-nothing functions: `MainView.cpp` line 57 (upstream: microbe)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/niue

- 2 honest status: `README.md` line 8
- 13 stub markers: `Hash.h` line 37, 41 (upstream: niue)
- 13 stub markers: `NiueWindow.cpp` line 1785 (upstream: niue)
- 13 stub markers: `makefilewindow.cpp` line 280 (upstream: niue)
- 13 stub markers: `snippetmenu.cpp` line 73, 74 (upstream: niue)
- 15 dead controls: `gqueryview.cpp` line 13, 14, 15 (upstream: niue)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/ponpokodiff

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `Exception.h` line 31 (upstream: ponpokodiff)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/resourceedit

- 2 honest status: `README.md` line 8
- 13 stub markers: `Constants.h` line 47 (upstream: resourceedit)
- 13 stub markers: `DefaultTypes.cpp` line 45 (upstream: resourceedit)
- 13 stub markers: `EditWindow.cpp` line 47, 160 (upstream: resourceedit)
- 13 stub markers: `GenericSettingsView.cpp` line 32, 51, 59 (upstream: resourceedit)
- 13 stub markers: `GenericSettingsView.h` line 32 (upstream: resourceedit)
- 13 stub markers: `MainWindow.cpp` line 367, 386, 391, 396, 620, 691, 886, 888, 1117 (upstream: resourceedit)
- 13 stub markers: `NormalEdit.h` line 14 (upstream: resourceedit)
- 13 stub markers: `ResourceListView.cpp` line 48 (upstream: resourceedit)
- 13 stub markers: `ResourceRow.cpp` line 101 (upstream: resourceedit)
- 13 stub markers: `SettingsFile.cpp` line 37, 52 (upstream: resourceedit)
- 13 stub markers: `SettingsFile.h` line 18 (upstream: resourceedit)
- 13 stub markers: `SettingsWindow.cpp` line 36, 48, 112, 119 (upstream: resourceedit)
- 13 stub markers: `SettingsWindow.h` line 40 (upstream: resourceedit)
- 14 do-nothing functions: `UndoContext.cpp` line 35 (upstream: resourceedit)
- 15 dead controls: `MainWindow.cpp` line 94 (upstream: resourceedit)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/resourcer

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 6 patches explained: `patches/resourcer-3.0.patchset` line 1
- 13 stub markers: `editors/MOOV/DrawingTidbits.cpp` line 55, 71 (upstream: resourcer)
- 13 stub markers: `editors/WIND/EditingControl.cpp` line 25, 82 (upstream: resourcer)
- 13 stub markers: `editors/WIND/Filters.cpp` line 89 (upstream: resourcer)
- 13 stub markers: `editors/WIND/controls/BControlEditor.cpp` line 61 (upstream: resourcer)
- 13 stub markers: `editors/WIND/controls/BSliderEditor.cpp` line 132 (upstream: resourcer)
- 13 stub markers: `editors/WIND/controls/BTextViewEditor.cpp` line 278 (upstream: resourcer)
- 13 stub markers: `editors/WIND/controls/BViewEditor.cpp` line 4, 5, 6, 7 (upstream: resourcer)
- 13 stub markers: `editors/WIND/controls/BViewEditor.h` line 47 (upstream: resourcer)
- 15 dead controls: `editors/WIND/EditingWindow.cpp` line 92 (upstream: resourcer)
- 15 dead controls: `editors/WIND/MenuEditor.cpp` line 137 (upstream: resourcer)
- 15 dead controls: `editors/WIND/WIND.cpp` line 191, 192 (upstream: resourcer)
- 16 switched-off features: `editors/WIND/DragOutlineListView.cpp` line 52 (upstream: resourcer)
- 16 switched-off features: `editors/WIND/WindowEditor.cpp` line 221, 275, 374, 428, 481 (upstream: resourcer)
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/wine

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `patches/wine-11.0.patchset` line 1
- 6 patches explained: `patches/wine-11.8-home.patchset` line 1
- 6 patches explained: `patches/wine-11.8.patchset` line 1
- 6 patches explained: `patches/wine-7.1.patchset` line 1
- 13 stub markers: `patches/wine-7.1.patchset` line 505, 1371, 1380, 1393, 1415, 1435, 1444, 1452, 1461, 1480, 1665, 1674, 1932, 2172, 2540, 2541, 3122, 3430, 3449, 3458, 3473, 3517, 3528, 3537, 3546, 3556, 3579, 3590, 3693, 3701, 3715, 3726, 3737, 3747, 3756, 3767, 3805, 3832, 3838, 4911, 4929
- 16 switched-off features: `patches/wine-11.0.patchset` line 90
- 16 switched-off features: `patches/wine-11.8.patchset` line 1191, 1436, 1670, 1807
- 16 switched-off features: `patches/wine-7.1.patchset` line 2939, 3203, 5488, 5563, 5818, 5887, 5916, 6120
- 16 switched-off features: `wine-11.0.recipe` line 83
- 16 switched-off features: `wine-11.8.recipe` line 104
- 17 one platform path: `patches/wine-11.8.patchset` line 1024, 1046, 1090, 1139, 1449, 1613, 1629, 1993, 2009
- 17 one platform path: `patches/wine-7.1.patchset` line 15, 49, 86, 238, 6043
- 18 test record: `docs/test-record.txt` line 1

### Development-Engineering/zookeeper

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/aesaddon

- 2 honest status: `README.md` line 8
- 5 recipe complete: `aesaddon-0.3.1.recipe` line 1
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/attrify

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/backup

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/bafx

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/batchrename

- 2 honest status: `README.md` line 8
- 13 stub markers: `PreviewItem.cpp` line 295 (upstream: batchrename)
- 13 stub markers: `PreviewList.cpp` line 114 (upstream: batchrename)
- 13 stub markers: `RenameWindow.cpp` line 505 (upstream: batchrename)
- 13 stub markers: `rename_actions/RegularExpressionRenameAction.cpp` line 40 (upstream: batchrename)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/befar

- 2 honest status: `README.md` line 8
- 13 stub markers: `ArcPanel/BF_GUI_ArcPanel.cpp` line 98, 141 (upstream: befar)
- 13 stub markers: `ArcPanel/TextFile.cpp` line 79, 85 (upstream: befar)
- 13 stub markers: `BazaLib/BL_File.cpp` line 138, 144 (upstream: befar)
- 13 stub markers: `FilesPanel/BF_GUI_FilesPanel.cpp` line 386 (upstream: befar)
- 14 do-nothing functions: `BF_GUI_DlgViews.h` line 24 (upstream: befar)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/copynametoclipboard

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/filwip

- 2 honest status: `README.md` line 8
- 13 stub markers: `ElementListView.cpp` line 175 (upstream: filwip)
- 13 stub markers: `MainWindow.h` line 113 (upstream: filwip)
- 13 stub markers: `PluginParser.cpp` line 31 (upstream: filwip)
- 13 stub markers: `Preferences.cpp` line 252 (upstream: filwip)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/foldershaper

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/genesis_commander

- 2 honest status: `README.md` line 8
- 13 stub markers: `GenesisCopyWindow.cpp` line 791 (upstream: genesis_commander)
- 13 stub markers: `GenesisCustomListItem.h` line 57 (upstream: genesis_commander)
- 13 stub markers: `GenesisPanelView.cpp` line 1166, 1535 (upstream: genesis_commander)
- 13 stub markers: `GenesisViewWindow.cpp` line 77 (upstream: genesis_commander)
- 13 stub markers: `Settings.cpp` line 449 (upstream: genesis_commander)
- 15 dead controls: `GenesisPanelView.cpp` line 123 (upstream: genesis_commander)
- 15 dead controls: `GenesisWindow.cpp` line 58 (upstream: genesis_commander)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/openoriginpackage

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/pecorename

- 2 honest status: `README.md` line 8
- 13 stub markers: `MainView.cpp` line 144 (upstream: pecorename)
- 13 stub markers: `PecoApp.cpp` line 414 (upstream: pecorename)
- 13 stub markers: `Renamer_SearchReplace.cpp` line 36 (upstream: pecorename)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/ppviewer

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/querywatcher

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/rawaes

- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/rename

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/shredder

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/simplebackup

- 2 honest status: `README.md` line 8
- 15 dead controls: `SBSettings.cpp` line 176, 186 (upstream: simplebackup)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/snapshot

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `Snapshot.cpp` line 175 (upstream: snapshot)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/trackrunner

- 2 honest status: `README.md` line 8
- 5 recipe complete: `trackrunner-0.3.recipe` line 19
- 13 stub markers: `CommandSelectWindow.cpp` line 176, 182, 207, 223, 231 (upstream: trackrunner)
- 13 stub markers: `CommandsWindow.cpp` line 177 (upstream: trackrunner)
- 13 stub markers: `RunnerAddOn.cpp` line 83, 290 (upstream: trackrunner)
- 13 stub markers: `RunnerApp.cpp` line 82 (upstream: trackrunner)
- 13 stub markers: `tracker/Utilities.h` line 440 (upstream: trackrunner)
- 14 do-nothing functions: `tracker/Utilities.h` line 496, 497, 498 (upstream: trackrunner)
- 18 test record: `docs/test-record.txt` line 1

### Files-Backup/trax

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 13 stub markers: `FRegex/source/dfa.c` line 1691 (upstream: trax)
- 13 stub markers: `FRegex/source/dfa.h` line 20 (upstream: trax)
- 16 switched-off features: `FRegex/source/obstack.c` line 345 (upstream: trax)
- 16 switched-off features: `FindLib/findlib/express.c` line 210, 490, 1043 (upstream: trax)
- 16 switched-off features: `FindLib/findutils/fstype.c` line 152 (upstream: trax)
- 17 one platform path: `FindLib/findlib/config.h` line 72 (upstream: trax)
- 17 one platform path: `FindLib/findutils/listfile.c` line 162, 186 (upstream: trax)
- 18 test record: `docs/test-record.txt` line 1

### Games/2pow

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/babybe

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/bebattle

- 18 test record: `docs/test-record.txt` line 1

### Games/becheckers

- 2 honest status: `README.md` line 8
- 5 recipe complete: `becheckers-1.0.1.recipe` line 16
- 18 test record: `docs/test-record.txt` line 1

### Games/bemines

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/benettris

- 2 honest status: `README.md` line 8
- 13 stub markers: `Application/BeTrisApp.cpp` line 2520 (upstream: benettris)
- 13 stub markers: `FieldClasses/BeTrisFieldView.cpp` line 1803 (upstream: benettris)
- 13 stub markers: `Network/BeTrisNetwork.cpp` line 191, 402 (upstream: benettris)
- 13 stub markers: `Views/BeTrisNetworkView.cpp` line 606 (upstream: benettris)
- 15 dead controls: `Views/BeTrisNetworkView.cpp` line 143, 144 (upstream: benettris)
- 15 dead controls: `Views/BeTrisPartyLineView.cpp` line 63, 65 (upstream: benettris)
- 15 dead controls: `Views/BeTrisSettingView.cpp` line 154 (upstream: benettris)
- 18 test record: `docs/test-record.txt` line 1

### Games/bespider

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/bevexed

- 2 honest status: `README.md` line 8
- 5 recipe complete: `bevexed-20141224.recipe` line 20
- 18 test record: `docs/test-record.txt` line 1

### Games/bong

- 2 honest status: `README.md` line 8
- 16 switched-off features: `bong.cpp` line 35 (upstream: bong)
- 18 test record: `docs/test-record.txt` line 1

### Games/bshisen

- 2 honest status: `README.md` line 8
- 15 dead controls: `GameWindow.cpp` line 255 (upstream: bshisen)
- 16 switched-off features: `BitmapControl.cpp` line 43 (upstream: bshisen)
- 16 switched-off features: `GameWindow.cpp` line 372, 583, 944, 993, 1153, 1448 (upstream: bshisen)
- 16 switched-off features: `Hall.cpp` line 358 (upstream: bshisen)
- 16 switched-off features: `Prefs.cpp` line 677 (upstream: bshisen)
- 16 switched-off features: `Shisen.cpp` line 115 (upstream: bshisen)
- 16 switched-off features: `Tiles.cpp` line 26, 65 (upstream: bshisen)
- 16 switched-off features: `array2d.h` line 49 (upstream: bshisen)
- 16 switched-off features: `board.cpp` line 70, 314 (upstream: bshisen)
- 18 test record: `docs/test-record.txt` line 1

### Games/bsnow

- 2 honest status: `README.md` line 8
- 16 switched-off features: `SnowView.cpp` line 467, 607 (upstream: bsnow)
- 18 test record: `docs/test-record.txt` line 1

### Games/connect4

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/conway

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/fortuna

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/gloom3d

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/hexvexed

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/lightsoff

- 2 honest status: `README.md` line 8
- 16 switched-off features: `Grid.cpp` line 39 (upstream: lightsoff)
- 18 test record: `docs/test-record.txt` line 1

### Games/matching-columns

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/minesweeper

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/peggy

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/scoundrel

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Games/superfreecell

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/animator

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 6 patches explained: `patches/animator-1.0.patchset` line 1
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/butterfly

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `PrefWindow.cpp` line 256 (upstream: butterfly)
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/colors

- 2 honest status: `README.md` line 8
- 13 stub markers: `OutOfGamutSelector.cpp` line 102 (upstream: colors)
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/filecropper

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/fontboy

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `src/Prefs.cpp` line 60 (upstream: fontboy)
- 15 dead controls: `src/ListWindow.cpp` line 21, 23 (upstream: fontboy)
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/imagetoicon

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/peek

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/taresizer

- 2 honest status: `README.md` line 8
- 13 stub markers: `OptionWindow.cpp` line 465 (upstream: taresizer)
- 18 test record: `docs/test-record.txt` line 1

### Graphics-Design/wonderbrush

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 6 patches explained: `patches/wonderbrush-2.1.2.patchset` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 11 nothing built or large in git: `WonderBrush/package/cover/png/cover_de.psd` line 1
- 11 nothing built or large in git: `build/` line 1
- 13 stub markers: `WonderBrush/src/CanvasView.cpp` line 1229
- 13 stub markers: `WonderBrush/src/CanvasView.h` line 158
- 13 stub markers: `WonderBrush/src/MainWindow.cpp` line 215, 1888, 4422
- 13 stub markers: `WonderBrush/src/canvas/LayerBase.cpp` line 92, 109, 126
- 13 stub markers: `WonderBrush/src/canvas_view_states/ShapeState.cpp` line 742, 2076
- 13 stub markers: `WonderBrush/src/canvas_view_states/SimpleSelectState.cpp` line 773, 781, 784
- 13 stub markers: `WonderBrush/src/canvas_view_states/TransformState.cpp` line 148, 417, 601, 606
- 13 stub markers: `WonderBrush/src/gui/CanvasTabView.cpp` line 139
- 13 stub markers: `WonderBrush/src/gui/panels/ExportPanel.cpp` line 180, 201
- 13 stub markers: `WonderBrush/src/gui/panels/about/EdgesFilter.cpp` line 46
- 13 stub markers: `WonderBrush/src/gui/panels/about/IFS.cpp` line 126
- 13 stub markers: `WonderBrush/src/gui/panels/brush_panel/BrushListView.cpp` line 267
- 13 stub markers: `WonderBrush/src/history/canvas_actions/CropAction.cpp` line 83
- 13 stub markers: `WonderBrush/src/history/canvas_actions/ResizeAction.cpp` line 82
- 13 stub markers: `WonderBrush/src/history/canvas_actions/RotateAction.cpp` line 79
- 13 stub markers: `WonderBrush/src/import_export/AIExporter.cpp` line 260, 733
- 13 stub markers: `WonderBrush/src/import_export/SVGExporter.cpp` line 649
- 13 stub markers: `WonderBrush/src/import_export/load.cpp` line 152
- 13 stub markers: `WonderBrush/src/import_export/svg/SVGGradients.cpp` line 160
- 13 stub markers: `WonderBrush/src/import_export/svg/SVGParser.cpp` line 214
- 13 stub markers: `WonderBrush/src/language/LanguageManager.cpp` line 68
- 13 stub markers: `WonderBrush/src/support/ImageProcessingLibrary.cpp` line 211, 342
- 13 stub markers: `WonderBrush/src/support/bitmap_support.cpp` line 746, 1308
- 13 stub markers: `WonderBrush/src/support/support.cpp` line 345
- 13 stub markers: `WonderBrush/src/tools/CloneStroke.cpp` line 106
- 13 stub markers: `WonderBrush/src/tools/Stroke.cpp` line 534, 602
- 13 stub markers: `WonderBrush/src/tools/Stroke.h` line 95
- 13 stub markers: `WonderBrush/src/tools/auto_shape/history/AutoShapeColorAction.h` line 8
- 13 stub markers: `WonderBrush/src/tools/brush/Brush.cpp` line 94
- 13 stub markers: `WonderBrush/src/tools/brush/Brush_experimental.cpp` line 131
- 13 stub markers: `WonderBrush/src/tools/filters/CImg.h` line 21101
- 13 stub markers: `WonderBrush/src/tools/filters/Contrast.cpp` line 159
- 13 stub markers: `WonderBrush/src/tools/filters/Halftone.cpp` line 127
- 13 stub markers: `WonderBrush/src/tools/filters/MotionBlur.cpp` line 133
- 13 stub markers: `WonderBrush/src/tools/filters/Warpsharp.cpp` line 138, 261
- 13 stub markers: `WonderBrush/src/tools/font/FTTextRenderer.cpp` line 497
- 13 stub markers: `WonderBrush/src/tools/font/FontManager.cpp` line 342, 364
- 13 stub markers: `WonderBrush/src/tools/font/TextRenderer.h` line 90
- 13 stub markers: `WonderBrush/src/tools/shape/PathManipulator.cpp` line 657, 661, 1076, 1132, 1145, 1160, 1183, 1198, 1215, 1265
- 13 stub markers: `WonderBrush/src/tools/transform/DragStates.cpp` line 20, 531, 590, 811
- 13 stub markers: `common/src/gui/BetterMScrollView.cpp` line 31
- 13 stub markers: `common/src/gui/BetterMSplitter.cpp` line 279
- 13 stub markers: `common/src/gui/IconButton.cpp` line 456
- 13 stub markers: `common/src/gui/IconButton.h` line 12
- 13 stub markers: `common/src/gui/LabelViewBox.cpp` line 110
- 13 stub markers: `common/src/gui/Separator.h` line 4
- 13 stub markers: `common/src/gui/columntreeview/ColumnTreeItem.h` line 57
- 13 stub markers: `common/src/gui/columntreeview/ColumnTreeView.cpp` line 158, 556, 586, 904
- 13 stub markers: `common/src/gui/columntreeview/ColumnTreeView.h` line 78, 92, 95
- 13 stub markers: `common/src/gui/columntreeview/DefaultColumnTreeItemHandle.cpp` line 12, 74
- 13 stub markers: `common/src/gui/columntreeview/DefaultColumnTreeModel.cpp` line 253, 272, 304, 323, 486
- 13 stub markers: `common/src/gui/popup_control/PopupSlider.h` line 74
- 13 stub markers: `common/src/gui/popup_control/SliderView.cpp` line 280
- 13 stub markers: `libwarpsharp/src/complex.h` line 84, 87, 88
- 14 do-nothing functions: `WonderBrush/src/gui/listviews/CanvasListView.cpp` line 148
- 14 do-nothing functions: `WonderBrush/src/history/Action.cpp` line 36, 43
- 14 do-nothing functions: `third_party/agg/include/agg_conv_adaptor_vcgen.h` line 26
- 16 switched-off features: `WonderBrush/src/minilzo/minilzo.c` line 160, 307, 503, 537, 579, 609, 891, 904, 921, 1073, 1142, 1175, 1648, 1666, 1703, 1720, 1721, 1876
- 16 switched-off features: `WonderBrush/src/tools/mask_renderer/alpha_mask_u8.h` line 49
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/alivejournal

- 2 honest status: `README.md` line 8
- 13 stub markers: `src/LJApplication/LJApplication.cpp` line 977 (upstream: alivejournal)
- 15 dead controls: `src/LJApplication/LJAccount/LJViewFriendsOf/LJViewFriendsOf.cpp` line 34 (upstream: alivejournal)
- 15 dead controls: `src/LJApplication/LJEventEditor/LJEventEditor.cpp` line 40 (upstream: alivejournal)
- 15 dead controls: `src/LJApplication/LJSettings/LJSettingsViewNetwork/LJSettingsViewNetwork.cpp` line 32 (upstream: alivejournal)
- 16 switched-off features: `src/ResponseBlockManager/ResponseBlockManager.cpp` line 68 (upstream: alivejournal)
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/bdirectconnect

- 2 honest status: `README.md` line 8
- 13 stub markers: `DCConnection.cpp` line 345, 349, 353 (upstream: bdirectconnect)
- 13 stub markers: `DCConnection.h` line 177 (upstream: bdirectconnect)
- 13 stub markers: `DCView.cpp` line 142, 145, 160, 177, 188, 191, 194 (upstream: bdirectconnect)
- 14 do-nothing functions: `DCClientConnection.cpp` line 118 (upstream: bdirectconnect)
- 14 do-nothing functions: `DCHuffman.cpp` line 57 (upstream: bdirectconnect)
- 15 dead controls: `DCConnection.cpp` line 243, 263, 287 (upstream: bdirectconnect)
- 15 dead controls: `DCSearchView.cpp` line 43 (upstream: bdirectconnect)
- 15 dead controls: `DCSearchWindow.cpp` line 75 (upstream: bdirectconnect)
- 16 switched-off features: `DCClientConnection.cpp` line 39 (upstream: bdirectconnect)
- 16 switched-off features: `DCHuffman.cpp` line 141 (upstream: bdirectconnect)
- 16 switched-off features: `DCSearchView.cpp` line 12 (upstream: bdirectconnect)
- 16 switched-off features: `DCSearchWindow.cpp` line 64 (upstream: bdirectconnect)
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/beshare

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 13 stub markers: `PrivateChatWindow.cpp` line 130
- 13 stub markers: `ShareWindow.cpp` line 1415, 1464, 3576, 4879
- 13 stub markers: `muscle/dataio/DataIO.h` line 121, 122
- 13 stub markers: `muscle/message/Message.cpp` line 948
- 13 stub markers: `muscle/reflector/StorageReflectConstants.h` line 33
- 13 stub markers: `muscle/reflector/StorageReflectSession.cpp` line 477
- 13 stub markers: `muscle/syslog/SysLog.cpp` line 1050, 1067, 1116
- 13 stub markers: `muscle/system/MessageTransceiverThread.h` line 659, 660, 661, 662, 663
- 13 stub markers: `muscle/system/Mutex.h` line 42
- 13 stub markers: `muscle/system/SystemInfo.h` line 43
- 13 stub markers: `muscle/system/Thread.h` line 35, 348, 349
- 13 stub markers: `muscle/system/ThreadLocalStorage.h` line 20
- 13 stub markers: `muscle/util/CountedObject.h` line 44
- 13 stub markers: `muscle/util/Directory.h` line 92
- 13 stub markers: `muscle/util/NetworkUtilityFunctions.cpp` line 886, 1252
- 13 stub markers: `muscle/util/NetworkUtilityFunctions.h` line 600, 927, 941
- 13 stub markers: `muscle/util/RefCount.h` line 16, 17
- 13 stub markers: `muscle/util/Socket.h` line 59
- 13 stub markers: `muscle/util/StringTokenizer.h` line 113, 114
- 13 stub markers: `santa/CLVColumn.h` line 104
- 13 stub markers: `santa/CLVListItem.h` line 44
- 13 stub markers: `santa/ColumnListView.h` line 72
- 14 do-nothing functions: `muscle/dataio/DataIO.h` line 148
- 17 one platform path: `muscle/support/MuscleSupport.h` line 93, 176, 257
- 17 one platform path: `muscle/system/AtomicCounter.h` line 9, 81, 122, 177
- 17 one platform path: `muscle/system/Mutex.h` line 27, 135, 179, 223
- 17 one platform path: `muscle/system/SetupSystem.cpp` line 29, 765, 775
- 17 one platform path: `muscle/system/SetupSystem.h` line 248, 290
- 17 one platform path: `muscle/system/Thread.cpp` line 83, 260, 346, 363
- 17 one platform path: `muscle/system/Thread.h` line 15, 421
- 17 one platform path: `muscle/util/DebugTimer.h` line 10
- 17 one platform path: `muscle/util/NetworkUtilityFunctions.cpp` line 9
- 17 one platform path: `muscle/util/NetworkUtilityFunctions.h` line 1064
- 17 one platform path: `muscle/util/TimeUtilityFunctions.h` line 197, 233
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/chromium

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1, 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `kanso-chrome.patch` line 1
- 7 store category: `.` line 1
- 9 machine paths: `run-build.sh` line 4, 5, 6, 12, 13, 15, 16
- 9 machine paths: `run-fetch.sh` line 4, 5, 6, 11, 18, 20, 21, 22, 24, 27, 28
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/emailviews

- 1 README complete: `README.md` line 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 13 stub markers: `reader/AddressTextControl.cpp` line 337, 403, 577, 925
- 13 stub markers: `reader/AutoCompleterDefaultImpl.cpp` line 460
- 13 stub markers: `reader/Content.cpp` line 840, 2575
- 13 stub markers: `reader/EmailReaderWindow.cpp` line 1060, 1099, 1126, 2371, 2959
- 13 stub markers: `reader/Header.cpp` line 155
- 13 stub markers: `reader/People.cpp` line 210, 217
- 13 stub markers: `reader/QueryList.cpp` line 151, 202
- 13 stub markers: `reader/Signature.cpp` line 118, 134
- 14 do-nothing functions: `reader/EmailReaderWindow.cpp` line 753
- 15 dead controls: `reader/Content.cpp` line 851, 857
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/friss

- 2 honest status: `README.md` line 8
- 13 stub markers: `fr_app.cpp` line 83, 165, 178 (upstream: friss)
- 13 stub markers: `fr_fstringitem.cpp` line 117 (upstream: friss)
- 13 stub markers: `fr_ftextview.cpp` line 163, 169, 175, 178, 202, 213, 224, 275 (upstream: friss)
- 13 stub markers: `fr_pref.cpp` line 442 (upstream: friss)
- 13 stub markers: `fr_view.cpp` line 497, 666, 1130 (upstream: friss)
- 13 stub markers: `fr_view.h` line 52 (upstream: friss)
- 13 stub markers: `parse_atom.cpp` line 140 (upstream: friss)
- 13 stub markers: `parse_ics.cpp` line 85 (upstream: friss)
- 13 stub markers: `parse_rss.cpp` line 101 (upstream: friss)
- 13 stub markers: `xmlnode.cpp` line 238, 254, 1048 (upstream: friss)
- 16 switched-off features: `fr_app.cpp` line 179 (upstream: friss)
- 16 switched-off features: `parse_atom.cpp` line 9, 52 (upstream: friss)
- 16 switched-off features: `parse_rss.cpp` line 5 (upstream: friss)
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/ftppositive

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/goingdown

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/haikuwebsearch

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/iceweasel

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `patches/iceweasel_launcher-153.5.1.patchset` line 1
- 6 patches explained: `patches/iceweasel_launcher-161.0.patchset` line 1
- 7 store category: `.` line 1
- 11 nothing built or large in git: `additional-files/branding.zip` line 1
- 13 stub markers: `patches/iceweasel-161.0.patchset` line 6159
- 13 stub markers: `patches/iceweasel_esr-153.5.1.patchset` line 5873
- 17 one platform path: `patches/iceweasel-161.0.patchset` line 1194, 3541
- 17 one platform path: `patches/iceweasel_esr-153.5.1.patchset` line 1254, 3578
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/lanterna

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 10, 11, 11, 12, 14, 15
- 2 honest status: `README.md` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 17 one platform path: `src/net/ArpCache.cpp` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/localsend

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 5 recipe complete: `localsend-1.1.2.recipe` line 13
- 5 recipe complete: `localsend-1.2.0.recipe` line 16
- 8 dependencies listed: `CMakeLists.txt` line 1
- 16 switched-off features: `third_party/libqrencode/qrencode.c` line 796
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/mailhound

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `build.sh` line 1
- 6 patches explained: `icedove/patches/icedove_launcher-160.0.patchset` line 1
- 6 patches explained: `patches/0001-haiku-widget.patch` line 1
- 6 patches explained: `patches/0002-linux-toolkit.patch` line 1
- 6 patches explained: `patches/0003-haiku-exthandler.patch` line 1
- 6 patches explained: `patches/0004-cubeb-kanso.patch` line 1
- 6 patches explained: `patches/dropped/haiku-posix-workarounds.patch` line 1
- 6 patches explained: `patches/needs-api/not-the-ui-shim.patch` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 11 nothing built or large in git: `icedove/additional-files/branding.zip` line 1
- 13 stub markers: `icedove/patches/icedove-160.0.patchset` line 6415
- 13 stub markers: `patches/dropped/haiku-posix-workarounds.patch` line 3844
- 14 do-nothing functions: `patches/0002-linux-toolkit.patch` line 54
- 16 switched-off features: `build.sh` line 87
- 17 one platform path: `icedove/patches/icedove-160.0.patchset` line 1733, 4077
- 17 one platform path: `patches/dropped/haiku-posix-workarounds.patch` line 956, 1546
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/netpulse

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/rdepartures

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1, 3
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 7 store category: `.` line 1
- 9 machine paths: `tools/cross-build.sh` line 31, 72
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/sotoportego

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 17, 18, 18, 19, 19, 20
- 2 honest status: `README.md` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 9 machine paths: `scripts/make-hpkg.sh` line 58
- 13 stub markers: `src/backend/WireGuardBackend.cpp` line 327, 369, 405, 444
- 13 stub markers: `src/backend/WireGuardBackend.h` line 66
- 13 stub markers: `src/backend/tailscale/TSMagicDns.h` line 21
- 13 stub markers: `src/backend/tailscale/TailscaleBackend.h` line 34
- 13 stub markers: `src/common/WireGuardRoutes.h` line 28
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/telegram-desktop

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `patches/telegram_desktop-6.1.3.patchset` line 1
- 6 patches explained: `patches/telegram_desktop-7.1.3.patchset` line 1
- 8 dependencies listed: `kanso/pack-kpac.sh` line 63
- 10 SDK compiler only: `scripts/build.sh` line 586, 587
- 13 stub markers: `patches/telegram_desktop-6.1.3.patchset` line 219
- 13 stub markers: `patches/telegram_desktop-7.1.3.patchset` line 219
- 16 switched-off features: `scripts/build-eudev.sh` line 53
- 16 switched-off features: `scripts/build.sh` line 107, 108, 109, 217, 217, 217, 217, 249, 250, 251, 252, 284, 285, 285, 286, 287, 287, 287, 287, 288, 288, 288, 288, 288, 289, 289, 351, 352, 353, 354, 356, 380, 382, 383, 384, 385, 402, 403, 418, 559, 573
- 16 switched-off features: `telegram_desktop-6.1.3.recipe` line 179, 181, 194
- 16 switched-off features: `telegram_desktop-7.1.3.recipe` line 187, 189, 196, 203
- 17 one platform path: `patches/telegram_desktop-7.1.3.patchset` line 1261, 1276, 1323, 1502, 1627
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/vision

- 2 honest status: `README.md` line 8
- 13 stub markers: `ChannelAgent.cpp` line 1190 (upstream: vision)
- 13 stub markers: `ClientAgent.cpp` line 395 (upstream: vision)
- 13 stub markers: `ClientAgentInputFilter.cpp` line 314 (upstream: vision)
- 13 stub markers: `ClientWindow.cpp` line 381 (upstream: vision)
- 13 stub markers: `MessageAgent.cpp` line 417, 631 (upstream: vision)
- 13 stub markers: `NamesView.cpp` line 374 (upstream: vision)
- 13 stub markers: `NetworkPrefsView.cpp` line 366 (upstream: vision)
- 13 stub markers: `ParseCmd.cpp` line 944 (upstream: vision)
- 13 stub markers: `PrefColor.cpp` line 23 (upstream: vision)
- 13 stub markers: `PrefLog.cpp` line 80 (upstream: vision)
- 13 stub markers: `RunView.cpp` line 173 (upstream: vision)
- 13 stub markers: `ServerAgent.cpp` line 225, 739, 1134, 1478, 1525, 1567 (upstream: vision)
- 13 stub markers: `Vision.cpp` line 414, 971, 1692 (upstream: vision)
- 13 stub markers: `VisionBase.h` line 37 (upstream: vision)
- 13 stub markers: `WindowList.cpp` line 287, 853 (upstream: vision)
- 15 dead controls: `PrefAliases.cpp` line 94 (upstream: vision)
- 15 dead controls: `ServerEntryWindow.cpp` line 113 (upstream: vision)
- 16 switched-off features: `ChannelAgent.cpp` line 430 (upstream: vision)
- 16 switched-off features: `ParseENums.cpp` line 368, 374, 379 (upstream: vision)
- 16 switched-off features: `ServerAgent.cpp` line 1602 (upstream: vision)
- 16 switched-off features: `Vision.cpp` line 222, 840 (upstream: vision)
- 16 switched-off features: `WindowList.cpp` line 291 (upstream: vision)
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/vncviewer

- 2 honest status: `README.md` line 8
- 13 stub markers: `App.cpp` line 123 (upstream: vncviewer)
- 13 stub markers: `App.h` line 76, 103 (upstream: vncviewer)
- 13 stub markers: `Connection.cpp` line 301, 809 (upstream: vncviewer)
- 13 stub markers: `Connection.h` line 73, 103 (upstream: vncviewer)
- 13 stub markers: `WndConnection.cpp` line 155, 169, 204, 220, 224, 251, 252, 278, 395, 498, 501, 528, 1193, 1348 (upstream: vncviewer)
- 13 stub markers: `WndLogin.cpp` line 35 (upstream: vncviewer)
- 13 stub markers: `rfbproto.h` line 461 (upstream: vncviewer)
- 16 switched-off features: `Connection.cpp` line 502, 533 (upstream: vncviewer)
- 16 switched-off features: `PassControl.cpp` line 65 (upstream: vncviewer)
- 16 switched-off features: `Socket.cpp` line 237, 322 (upstream: vncviewer)
- 16 switched-off features: `VNCOptions.cpp` line 318, 371, 469, 587, 599 (upstream: vncviewer)
- 16 switched-off features: `VNCOptions.h` line 91 (upstream: vncviewer)
- 16 switched-off features: `WndConnection.cpp` line 1165 (upstream: vncviewer)
- 16 switched-off features: `WndConnection.h` line 328 (upstream: vncviewer)
- 16 switched-off features: `WndLogin.cpp` line 67, 314, 321 (upstream: vncviewer)
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/vwget

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/weather

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Internet-Networking/webwatch

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/amc

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/ardour

- 1 README complete: `README.md` line 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 7 store category: `.` line 1
- 8 dependencies listed: `pack-kpac.sh` line 144
- 9 machine paths: `pack-kpac.sh` line 13, 14, 15, 16, 18, 54
- 11 nothing built or large in git: `ardour-9.11.0-src.tar.gz` line 1, 1
- 11 nothing built or large in git: `ardour-9.11.0-x86_64.kpac` line 1, 1
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/auralillusion

- 2 honest status: `README.md` line 8
- 13 stub markers: `ALLFX.cpp` line 583, 584 (upstream: auralillusion)
- 13 stub markers: `SAMPLEWindow.cpp` line 246 (upstream: auralillusion)
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/cdplayer

- 2 honest status: `README.md` line 8
- 5 recipe complete: `cdplayer-1.0.recipe` line 23
- 13 stub markers: `CDDBSupport.cpp` line 207, 1083, 1097 (upstream: cdplayer)
- 13 stub markers: `TrackMenu.cpp` line 98 (upstream: cdplayer)
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/drumku

- 6 patches explained: `patches/no-hosting-examples.patch` line 1
- 10 SDK compiler only: `pack-kpac.sh` line 67, 80
- 16 switched-off features: `host/CMakeLists.txt` line 34, 35, 36, 37, 38
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/kasen

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 3 licence: `.` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 13 stub markers: `src/engine/message.h` line 9
- 13 stub markers: `src/host/pluginhost.cpp` line 1055
- 13 stub markers: `src/host/pluginhost.h` line 27
- 13 stub markers: `src/host/pluginhost_vst2.cpp` line 15, 302
- 15 dead controls: `src/ui/MainWindow.cpp` line 1182, 1183
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/mediaplayer

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 7 store category: `.` line 1
- 8 dependencies listed: `cinema/pack-kpac.sh` line 47
- 9 machine paths: `cinema/pack-kpac.sh` line 14, 15, 16, 17, 19
- 9 machine paths: `cinema/packaging/build-hpkg.sh` line 13
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/mediawerks

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 6 patches explained: `engine-build/pc-gcc12/ardour-9.11.0-pc-edits.patch` line 1, 1
- 9 machine paths: `engine-build/pc-gcc12/build-deps.sh` line 3, 6, 18, 19
- 9 machine paths: `engine-build/pc-gcc12/install-x11-shim.sh` line 7, 11, 12, 13
- 9 machine paths: `engine/libs/ardour/run-profiling.sh` line 13 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/AAFCore.c` line 293, 609, 880, 1459, 1943, 1954, 2126 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/AAFIParser.c` line 415, 724, 767, 840, 856, 881, 1037, 1367, 1846, 2476, 2592, 2641, 2674, 2686, 3061 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/AAFIface.c` line 375, 386 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/LibCFB.c` line 179, 1136 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/ProTools.c` line 125 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/URIParser.c` line 284 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/aaf/AAFClass.h` line 60 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/aaf/AAFCore.h` line 70, 129, 415, 416 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/aaf/AAFIface.h` line 407, 564, 648, 649, 740 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/aaf/AAFTypes.h` line 137, 501, 619, 657, 664, 678 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/aaf/aaf/LibCFB.h` line 224, 232, 381, 466 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/audio_unit.h` line 187 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/bundle.h` line 144 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/minimp3.h` line 185 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/port_engine.h` line 500 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/rc_configuration.h` line 97 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/route.h` line 123 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/rt_midibuffer.h` line 104 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/session.h` line 437, 1002, 1506 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/stripable.h` line 70 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/surround_return.h` line 110 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/track.h` line 209 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/triggerbox.h` line 475, 476, 704 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/unknown_processor.h` line 29 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ardour/value_as_string.h` line 85 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audio_buffer.cc` line 55 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audio_port.cc` line 106 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audio_track.cc` line 81, 383, 422, 448 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audio_unit.cc` line 922, 1289, 1365, 1469, 1513, 1603, 1734, 1892, 2178, 2576 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audioengine.cc` line 170, 343 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audiofile_tagger.cc` line 161 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audiofilesource.cc` line 75 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audioregion.cc` line 98, 1731, 2102, 2537, 2820 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/audiosource.cc` line 289, 1211 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/auditioner.cc` line 422, 513 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/automatable.cc` line 150 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/automation_control.cc` line 349, 362 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/automation_watch.cc` line 206 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/auv2_scan.cc` line 303, 424, 521 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/broadcast_info.cc` line 110 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/buffer_set.cc` line 102, 349, 416 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/butler.cc` line 136, 435 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/caimportable.cc` line 142 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/chan_count.cc` line 33 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/circular_buffer.cc` line 79 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/coreaudiosource.cc` line 374 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/delivery.cc` line 230, 345 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/disk_reader.cc` line 1064 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/disk_writer.cc` line 537, 538, 568, 662, 834, 1272, 1375 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/export_filename.cc` line 364 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/export_graph_builder.cc` line 795, 1015 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/export_handler.cc` line 295, 448, 482, 545, 650 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/export_profile_manager.cc` line 621 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ffmpegfileimportable.cc` line 87, 239 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/graphnode.cc` line 83 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/import.cc` line 815, 1013, 1043 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/import_pt.cc` line 128 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/internal_return.cc` line 76 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/internal_send.cc` line 234 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/io.cc` line 894, 904, 934, 981, 1059 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/io_plug.cc` line 522 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ladspa_plugin.cc` line 732, 801 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/location.cc` line 160, 1944 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ltc_file_reader.cc` line 124 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ltc_slave.cc` line 42, 105, 552, 688 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/lua_api.cc` line 1422, 1429 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/luabindings.cc` line 507, 528, 663, 821, 850, 1190, 1232, 1242, 1278, 1593, 2190, 2480, 2481, 3575, 3745 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/luaproc.cc` line 222, 652, 858, 1204, 1423 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/lv2_plugin.cc` line 1613, 1629, 1722, 1804, 2200, 2450, 2456, 2547, 2736, 2740, 2876, 2965, 3180, 3257, 3553, 3578, 3883, 3900 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/lxvst_plugin.cc` line 116, 156 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/mac_vst_plugin.cc` line 121, 161 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/mac_vst_support.cc` line 254 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_buffer.cc` line 43, 136 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_clock_slave.cc` line 265 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_model.cc` line 1694 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_patch_manager.cc` line 221 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_port.cc` line 396, 494 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_region.cc` line 415, 533 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_ring_buffer.cc` line 191 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_source.cc` line 337, 470, 590, 598 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_state_tracker.cc` line 422 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_stretch.cc` line 106 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/midi_track.cc` line 84, 85, 88, 630, 960 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/mtc_slave.cc` line 463 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/panner_shell.cc` line 146, 369 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/parameter_descriptor.cc` line 544 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/playlist.cc` line 593, 845, 2166, 2325, 3538, 3542, 3552 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/plugin.cc` line 97, 119, 194, 372, 566, 619 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/plugin_insert.cc` line 609, 685, 860, 893, 895, 1059, 1204, 1311, 1317, 1352, 1401, 1724, 1735, 1885, 2048, 2110, 2329, 2413, 2838, 3151, 3246, 3247, 3290 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/plugin_manager.cc` line 1707, 2126, 2500, 2608, 3234 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/port.cc` line 200 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/port_engine_shared.cc` line 44, 49, 101, 134, 149 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/port_manager.cc` line 1291, 1442, 1523 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/region.cc` line 736, 853, 880, 1630 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/region_factory.cc` line 189 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/region_fx_plugin.cc` line 747, 756, 1386 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/route.cc` line 498, 512, 1115, 1503, 1540, 2037, 2342, 2440, 2918, 3139, 3945, 4022, 4453, 4725, 4783, 4850, 5221, 5707, 5726, 6184, 6429, 6690 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/route_group.cc` line 739 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/rt_midibuffer.cc` line 206, 208 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/segment_descriptor.cc` line 57, 67, 77, 87 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session.cc` line 661, 998, 1349, 1646, 2419, 2437, 2846, 2981, 3085, 4053, 4425, 4432, 4760, 5456, 6027, 6389, 6645, 6695, 6719, 6824, 6841, 7411, 7706, 7946 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_command.cc` line 66 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_directory.cc` line 111 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_export.cc` line 282 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_ltc.cc` line 191 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_midi.cc` line 531, 802 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_process.cc` line 843, 1180 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_state.cc` line 349, 1198, 1461, 1631, 2665, 2797, 4354, 4674, 5165, 5775 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_time.cc` line 242, 282 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/session_transport.cc` line 207, 385, 574, 931, 1385, 1643 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/simple_export.cc` line 224 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/slavable_automation_control.cc` line 315 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/smf_source.cc` line 240, 326, 640, 764 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/sndfileimportable.cc` line 39, 145 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/sndfilesource.cc` line 834 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/solo_isolate_control.cc` line 134 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/source.cc` line 398, 409 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/source_factory.cc` line 361, 388, 489 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/step_sequencer.cc` line 824 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/surround_return.cc` line 454 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/test/audio_region_read_test.cc` line 70 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/test/dsp_load_calculator_test.cc` line 95 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/test/midi_clock_test.cc` line 35 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/ticker.cc` line 103 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/track.cc` line 836, 1131, 1210, 1278, 1325 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/transport_master.cc` line 180, 198, 370 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/triggerbox.cc` line 355, 673, 916, 1099, 1555, 1570, 1722, 1740, 2766, 2800, 2956, 3001, 3009, 3016, 3024, 3173, 3865, 4424, 4747, 5119, 5239 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/unknown_processor.cc` line 132, 153 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/uri_map.cc` line 68 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/utils.cc` line 889 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/vca.cc` line 189 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/vst3_host.cc` line 765, 766, 768, 769, 771, 772 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/vst3_plugin.cc` line 151, 453, 779, 1013, 1039, 1334, 1747, 1750, 1824, 1834, 1929, 2630, 2928, 3139, 3140, 3142, 3143, 3145, 3146, 3148, 3149, 3151, 3152, 3381 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/vst3_scan.cc` line 244 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/vst_plugin.cc` line 194, 323, 414, 745, 753 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/windows_vst_plugin.cc` line 116 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardour/worker.cc` line 180 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ardouralsautil/devicelist.cc` line 149 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/audiographer/general/silence_trimmer.h` line 160 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/audiographer/types.h` line 10 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/src/general/analyser.cc` line 250 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/src/general/demo_noise.cc` line 93 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/src/general/sr_converter.cc` line 112 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/audiographer/tests/general/chunker_test.cc` line 11 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/alsa/alsa_audiobackend.cc` line 819, 823, 995, 1105, 1520, 1982, 2060, 2177 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/alsa/alsa_midi.cc` line 126 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/alsa/alsa_rawmidi.cc` line 329 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/alsa/alsa_slave.cc` line 198, 326, 365, 394, 426, 503 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coreaudio_backend.cc` line 232, 304, 533, 541, 710, 1011, 1034 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coreaudio_backend.h` line 204 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coreaudio_pcmio.cc` line 767 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coreaudio_pcmio.h` line 219 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coreaudio_pcmio_aggregate.cc` line 353 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/coreaudio/coremidi_io.cc` line 339 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/dummy/dummy_audiobackend.cc` line 395, 493, 1343, 1742 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/jack/jack_audiobackend.cc` line 1192 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/jack/jack_utils.cc` line 534, 708 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/portaudio/portaudio_backend.cc` line 264, 294, 1001, 1721 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/portaudio/portaudio_io.cc` line 121, 893 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/portaudio/winmmemidi_output_device.cc` line 232 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/backends/pulseaudio/pulseaudio_backend.cc` line 178, 188, 195, 232 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ctrl-interface/control_protocol/basic_ui.cc` line 349 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ctrl-interface/control_protocol/control_protocol.cc` line 141 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ctrl-interface/midi_surface/midi_surface.cc` line 300 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/ControlList.cc` line 108, 131, 339, 1364, 1430, 1471, 1638, 2105 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/Event.cc` line 48, 158 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/SMF.cc` line 265, 533 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/Sequence.cc` line 58, 969, 1085, 1131, 1147, 1446 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/evoral/ControlList.h` line 308, 316 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/evoral/SMF.h` line 78 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/libsmf/smf.c` line 423, 495, 637 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/libsmf/smf_load.c` line 74, 180, 800 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/libsmf/smf_save.c` line 82 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/libsmf/smf_tempo.c` line 174 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/test/CurveTest.cc` line 129 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/evoral/test/SMFTest.cc` line 117 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_chorus.c` line 42 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_defsfont.c` line 1949 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_event.c` line 174 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_iir_filter.c` line 78, 379 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_midi.c` line 363 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_rvoice.c` line 124 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_rvoice_mixer.c` line 677 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_sfont.c` line 778 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_synth.c` line 995, 1826, 3779 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_sys.c` line 516 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fluidsynth/src/fluid_voice.c` line 826, 840, 2020 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fst/vst2-scanner.cc` line 146 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fst/vst3-scanner.cc` line 130 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/fst/vstwin.c` line 534 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/hidapi/linux/hid.c` line 866 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/hidapi/mac/hid.c` line 925 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/hidapi/windows/hid.c` line 916, 931 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/libltc/timecode.c` line 396 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/lua/LuaBridge/detail/Namespace.h` line 1445 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/lua/lua-5.3.5/loadlib.c` line 7 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/lua/lua-5.3.5/lstrlib.c` line 882 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/channel.cc` line 74, 257 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/midi++/port.h` line 84 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/midi++/types.h` line 34 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/midnam_patch.cc` line 99 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/mmc.cc` line 438, 491, 552 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/parser.cc` line 767 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/midi++2/test/MidnamTest.cpp` line 25 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/panners/1in2out/panner_1in2out.cc` line 193, 201, 231, 243, 251, 311, 322 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/panners/2in2out/panner_2in2out.cc` line 320, 328, 358, 370, 378, 456, 467 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/panners/stereobalance/panner_balance.cc` line 200, 255 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/panners/vbap/vbap.cc` line 364 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/base_ui.cc` line 80 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/cartesian.cc` line 52 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/convert.cc` line 53 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/mountpoint.cc` line 118 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/msvc/getopt_long.c` line 115, 132, 223, 224, 225, 307, 336, 483, 518 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/msvc/mountpoint.cc` line 21 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/pbd/abstract_ui.inc.cc` line 140, 408 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/pbd/playback_buffer.h` line 103 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/pbd/rcu.h` line 204, 222, 324 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/pbd/sequence_property.h` line 121 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/stateful_diff_command.cc` line 106 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/system_exec.cc` line 479, 482, 647, 822 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/pbd/transmitter.cc` line 74, 87 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/plugins/a-comp.lv2/a-comp.c` line 603 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/plugins/a-delay.lv2/a-delay.c` line 406, 420 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/plugins/a-exp.lv2/a-exp.c` line 613 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/plugins/a-fluidsynth.lv2/a-fluidsynth.cc` line 589, 1062 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/plugins/a-vapor.lv2/a-vapor.c` line 199 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/ptformat/ptformat.cc` line 49, 1240 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/qm-dsp/dsp/tonal/ChangeDetectionFunction.cpp` line 108 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/qm-dsp/maths/pca/pca.c` line 257 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/tempo.cc` line 909, 1062, 2021, 2395, 2685, 3912, 3923 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/temporal/beats.h` line 56 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/temporal/tempo.h` line 263, 387, 1230 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/temporal/timeline.h` line 208 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/test/RangeTest.cc` line 69, 72, 73, 76, 228, 234, 240, 246, 247, 254, 256, 260 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/temporal/timeline.cc` line 247 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/vfork/exec_wrapper.c` line 79 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/vst3/pluginterfaces/vst/ivstinterappaudio.h` line 127, 129, 131, 133 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/vst3/pluginterfaces/vst/ivstnoteexpression.h` line 47, 48 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/libs/zita-convolver/zita-convolver/zita-convolver.h` line 163 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/luasession/luasession.cc` line 119, 126, 241 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/session_utils/common.cc` line 135 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/session_utils/export.cc` line 192 (upstream: Ardour-9.11.0)
- 13 stub markers: `engine/tools/sanity_check/systemtest.cpp` line 18, 260 (upstream: Ardour-9.11.0)
- 13 stub markers: `x11_host.c` line 2, 342, 352
- 14 do-nothing functions: `engine/libs/ardour/ardour/coreaudiosource.h` line 55 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/export_formats.h` line 48 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/ffmpegfilesource.h` line 52 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/mp3filesource.h` line 50 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/plugin.h` line 203 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/region.h` line 468 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/route.h` line 603 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/silentfilesource.h` line 61 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/ardour/srcfilesource.h` line 54 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/export_handler.cc` line 959 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/session_state.cc` line 5811 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/ardour/step_sequencer.cc` line 698 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/fluidsynth/src/fluid_sys.c` line 1112 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/temporal/test/BBTTest.cc` line 119 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/temporal/test/TempoMapCutBufferTest.cc` line 50 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/temporal/test/TempoMapTest.cc` line 75 (upstream: Ardour-9.11.0)
- 14 do-nothing functions: `engine/libs/temporal/test/TimelineTest.cc` line 62 (upstream: Ardour-9.11.0)
- 16 switched-off features: `Makefile` line 52
- 16 switched-off features: `engine-build/build-deps.sh` line 106, 110, 135, 135, 135, 135, 136, 137, 137, 138, 138, 139, 139, 140, 141, 142, 156, 156, 156, 169, 169, 170, 170, 171, 171, 171, 171, 171, 172, 172, 172, 172, 173, 173, 173, 174, 174, 175, 175, 175, 175, 177, 177
- 16 switched-off features: `engine-build/pc-gcc12/build-deps.sh` line 296, 297, 300, 303, 304, 305, 306, 307, 309, 313, 314, 315, 316, 319, 320, 321, 323, 324, 327, 328, 329, 336, 353, 361, 362, 365, 366, 369, 370, 371, 372, 373, 374, 375, 376, 379, 380, 381, 382, 383, 386, 387, 387, 388, 388, 399, 400, 401, 546, 547, 548, 549, 550
- 16 switched-off features: `engine/libs/ardour/ardour/io_vector.h` line 31 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/audio_unit.cc` line 1359 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/audioengine.cc` line 506 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/audiosource.cc` line 396 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/auditioner.cc` line 513 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/automation_control.cc` line 223 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/automation_list.cc` line 54 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/auv2_scan.cc` line 191 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/disk_reader.cc` line 1344, 1399, 1633 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/disk_writer.cc` line 288, 402 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/export_filename.cc` line 272 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/graphnode.cc` line 83 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/instrument_info.cc` line 232 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/io.cc` line 1262 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/io_plug.cc` line 618 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/ladspa_plugin.cc` line 325 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/ltc_file_reader.cc` line 124 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/ltc_slave.cc` line 298, 316 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/lua_api.cc` line 635, 1422 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/luabindings.cc` line 816, 1179, 1595, 1943, 2452 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/luaproc.cc` line 179 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/lv2_plugin.cc` line 666, 1742, 4057 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/mac_vst_support.cc` line 254 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/midi_region.cc` line 268, 333 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/midi_state_tracker.cc` line 60 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/monitor_return.cc` line 33 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/panner_manager.cc` line 207 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/playlist.cc` line 861, 3611 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/plugin_manager.cc` line 284 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/port_engine_shared.cc` line 82 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/rc_configuration.cc` line 81 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/region_fx_plugin.cc` line 1245 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/route.cc` line 601, 848, 4931, 6184 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/rt_midibuffer.cc` line 435 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session.cc` line 1818, 2419 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_configuration.cc` line 60 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_ltc.cc` line 660 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_midi.cc` line 226 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_state.cc` line 2470, 2742, 4896, 4902 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_transport.cc` line 2115 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/session_vst.cc` line 155 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/smf_source.cc` line 500, 876 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/sndfilesource.cc` line 270 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/source_factory.cc` line 434 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/test/combine_regions_test.cc` line 116, 222 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/test/dsp_load_calculator_test.cc` line 89, 121 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/test/playlist_read_test.cc` line 99, 109 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/unknown_processor.cc` line 133 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/utils.cc` line 910 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/vst2_scan.cc` line 227 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/vst3_host.cc` line 564, 600, 612, 619 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/vst3_plugin.cc` line 779, 1460, 1676, 1748, 1978, 2167, 2185, 2217, 2806 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardour/vst3_scan.cc` line 93 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ardouralsautil/devicelist.cc` line 109 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/audiographer/src/general/analyser.cc` line 57, 199 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/alsa/alsa_audiobackend.cc` line 1960 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/alsa/alsa_rawmidi.cc` line 75, 195, 300, 367 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/alsa/alsa_slave.cc` line 226, 284 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/coreaudio/coreaudio_backend.cc` line 1764 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/coreaudio/coreaudio_pcmio.cc` line 417, 987, 1074 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/coreaudio/coremidi_io.cc` line 302, 414 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/coreaudio/coremidi_io.h` line 42 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/dummy/dummy_audiobackend.cc` line 792 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/portaudio/portaudio_backend.cc` line 622 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/portaudio/winmmemidi_io.h` line 41 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/backends/pulseaudio/pulseaudio_backend.cc` line 232 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ctrl-interface/control_protocol/basic_ui.cc` line 327, 973 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ctrl-interface/control_protocol/control_protocol.cc` line 147 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/evoral/evoral/Sequence.h` line 149 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/evoral/libsmf/smf.c` line 869, 907, 949, 967, 998 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/evoral/test/CurveTest.cc` line 130 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_chorus.c` line 943, 1019 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_hash.c` line 994, 1061 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_midi.c` line 75, 1412 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_rvoice.c` line 137, 285 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_settings.c` line 330 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_synth.c` line 4801 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluid_voice.c` line 945, 969, 1952 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fluidsynth/src/fluidsynth_priv.h` line 281 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/fst/vstwin.c` line 545 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/libltc/encoder.c` line 35 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/lua/LuaBridge/detail/CFunctions.h` line 1241, 1331 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/lua/LuaBridge/detail/Namespace.h` line 134, 427, 709, 893, 955, 1187, 1670, 1840, 1980 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/midi++2/mmc.cc` line 281, 311 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/midi++2/parser.cc` line 423 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/midi++2/port.cc` line 153 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/panners/1in2out/panner_1in2out.cc` line 103, 280 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/panners/2in2out/panner_2in2out.cc` line 186, 414 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/panners/vbap/vbap_speakers.cc` line 105, 466, 518 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/convert.cc` line 238 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/file_archive.cc` line 435 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/pbd/control_math.h` line 92 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/pbd/rcu.h` line 222 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/pbd/ringbuffer.h` line 37 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/pbd/stack_allocator.h` line 27, 44 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/reallocpool.cc` line 166 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/system_exec.cc` line 542, 547 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/pbd/timer.cc` line 76 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/plugins/a-vapor.lv2/a-vapor.c` line 98 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/ptformat/ptformat.cc` line 44 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/temporal/tempo.cc` line 88, 4924, 5234, 5256, 5348 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/temporal/temporal/timeline.h` line 208, 467 (upstream: Ardour-9.11.0)
- 16 switched-off features: `engine/libs/temporal/test/TempoMapCutBufferTest.cc` line 38, 73, 84 (upstream: Ardour-9.11.0)
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/melt

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/midikeyboard

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/namku

- 7 store category: `.` line 1
- 16 switched-off features: `host/CMakeLists.txt` line 19
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/namp

- 6 patches explained: `patches/haiku-plugview.patch` line 1
- 16 switched-off features: `host/CMakeLists.txt` line 39, 40, 41, 42, 43, 44
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/nanodot

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 16 switched-off features: `TempoView.cpp` line 47, 96, 104 (upstream: nanodot)
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/phantomlimb

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/rktuner

- 10 SDK compiler only: `pack-kpac.sh` line 56
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/samedi

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/sidplayer

- 2 honest status: `README.md` line 8
- 6 patches explained: `patches/sidplayer-4.4.patchset` line 1
- 13 stub markers: `src/soundplay_includes/pluginproto.h` line 64, 65, 105, 115, 116, 167, 176, 258, 259 (upstream: sidplayer)
- 16 switched-off features: `src/sid.cpp` line 1036, 1240 (upstream: sidplayer)
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/teslaviewer

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/toner

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Multimedia-Audio/virtualbelive

- 2 honest status: `README.md` line 8
- 13 stub markers: `sources/interface/DrawingTidbits.cpp` line 55, 71 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/BWThresholdFilter.cpp` line 551 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/BlurFilter.cpp` line 555 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/ColorFilter.cpp` line 554 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/ContrastBrightnessFilter.cpp` line 555 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/DiffDetectionFilter.cpp` line 556 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/EmbossFilter.cpp` line 557 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/FrameBinOpFilter.cpp` line 557 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/GrayFilter.cpp` line 551 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/HVMirroringFilter.cpp` line 553 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/InvertFilter.cpp` line 551 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/LevelsFilter.cpp` line 559 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MixFilter.cpp` line 557 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MotionBWThresholdFilter.cpp` line 552 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MotionBlurFilter.cpp` line 551 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MotionMaskFilter.cpp` line 554 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MotionRGBThresholdFilter.cpp` line 554 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/MozaicFilter.cpp` line 550 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/OffsetFilter.cpp` line 552 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/RGBIntensityFilter.cpp` line 565 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/RGBThresholdFilter.cpp` line 552 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/SolarizeFilter.cpp` line 552 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/StepMotionBlurFilter.cpp` line 554 (upstream: virtualbelive)
- 13 stub markers: `sources/nodes/TrameFilter.cpp` line 554 (upstream: virtualbelive)
- 15 dead controls: `sources/interface/MenuWindow.cpp` line 56, 58, 60 (upstream: virtualbelive)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/a_book

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `MainWindow.cpp` line 511 (upstream: a_book)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/assistant

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 1, 1
- 2 honest status: `README.md` line 1
- 8 dependencies listed: `CMakeLists.txt` line 1
- 9 machine paths: `desk/build.sh` line 9, 14, 73, 111, 130, 139, 144, 150, 156, 162, 169, 179, 222, 227
- 9 machine paths: `desk/setup.sh` line 261, 269
- 9 machine paths: `desk/verify.sh` line 87
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/assistant-workspace

- 2 honest status: `README.md` line 8
- 9 machine paths: `agent/build.sh` line 9, 12, 67, 75, 94, 103, 108, 114, 120, 126, 132, 139, 149, 177, 182
- 9 machine paths: `agent/setup.sh` line 261, 269
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/atomo123

- 1 README complete: `README.md` line 1, 1, 1, 1, 1, 1, 1, 12
- 2 honest status: `README.md` line 12
- 8 dependencies listed: `CMakeLists.txt` line 1
- 9 machine paths: `ui/Makefile` line 1788, 1791, 1809, 1813
- 13 stub markers: `engine/src/Stubs/EngineViewStub.h` line 4, 11, 17
- 13 stub markers: `engine/src/Stubs/ProgressStub.h` line 4, 10
- 13 stub markers: `ui/src/MainWindow.cpp` line 4755
- 15 dead controls: `ui/tests/test_toolbar_view.cpp` line 58
- 16 switched-off features: `engine/src/FileSys/FileFormat.h` line 58
- 17 one platform path: `engine/src/FileSys/Text2Cells.cpp` line 122, 159, 272, 329, 402
- 17 one platform path: `engine/src/Formula/Formula.refs.cpp` line 124
- 17 one platform path: `engine/src/Formula/lexer.cpp` line 910, 919
- 17 one platform path: `engine/src/Functions/Functions.spreadsheet.cpp` line 1722
- 17 one platform path: `engine/src/Functions/Functions.text.cpp` line 46
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/bdhcalc

- 2 honest status: `README.md` line 8
- 15 dead controls: `bdh_view.cpp` line 190 (upstream: bdhcalc)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/betex

- 2 honest status: `README.md` line 8
- 6 patches explained: `patches/betex-20220223.patchset` line 1
- 13 stub markers: `Src/Headers/GradientView.h` line 21 (upstream: betex)
- 13 stub markers: `Src/Source/BeTeX.cpp` line 106 (upstream: betex)
- 13 stub markers: `Src/Source/ButtonDecorator.cpp` line 199, 206, 257, 272, 359, 398, 505, 520, 533, 806 (upstream: betex)
- 13 stub markers: `Src/Source/MainWindow.cpp` line 439, 1314, 2111, 2137, 2296 (upstream: betex)
- 13 stub markers: `Src/Source/PrefsWindow.cpp` line 425, 490, 491, 698, 709, 770 (upstream: betex)
- 13 stub markers: `Src/Source/ProjectItem.cpp` line 33, 34 (upstream: betex)
- 13 stub markers: `Src/Source/TexBar.cpp` line 213, 1685, 1834 (upstream: betex)
- 13 stub markers: `Src/Source/Toolbar.cpp` line 193, 405, 1789 (upstream: betex)
- 13 stub markers: `Src/Source/ToolbarButton.cpp` line 348 (upstream: betex)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/binaryclock

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/bsap

- 2 honest status: `README.md` line 8
- 6 patches explained: `patches/bsap-0.8.patchset` line 1
- 13 stub markers: `bydpmainwindow.cpp` line 4, 6, 376 (upstream: bsap)
- 13 stub markers: `engine_sap.cpp` line 149 (upstream: bsap)
- 13 stub markers: `engine_sq2.cpp` line 6 (upstream: bsap)
- 13 stub markers: `engine_ydp.cpp` line 98 (upstream: bsap)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/coveredcalc

- 2 honest status: `README.md` line 8
- 5 recipe complete: `coveredcalc-1.10.0.recipe` line 1, 1
- 13 stub markers: `Application/BeCoveredCalcApp.cpp` line 126 (upstream: coveredcalc)
- 13 stub markers: `Application/SettingValue.h` line 71 (upstream: coveredcalc)
- 13 stub markers: `Engine/CalcCore.cpp` line 710 (upstream: coveredcalc)
- 13 stub markers: `UI/BeSkinView.cpp` line 207 (upstream: coveredcalc)
- 13 stub markers: `UI/Dialog/KeymapSelectHelper.cpp` line 148, 327 (upstream: coveredcalc)
- 13 stub markers: `UI/Dialog/LangSelectHelper.cpp` line 149 (upstream: coveredcalc)
- 13 stub markers: `UI/UIComponent/BeColumnListViewAdapter.cpp` line 80, 90 (upstream: coveredcalc)
- 13 stub markers: `libexpatBe/expat.h` line 826, 827 (upstream: coveredcalc)
- 14 do-nothing functions: `Application/CoveredCalcAppBase.h` line 78 (upstream: coveredcalc)
- 14 do-nothing functions: `General/MemoryException.cpp` line 70 (upstream: coveredcalc)
- 15 dead controls: `UI/BeSkinView.cpp` line 752, 767 (upstream: coveredcalc)
- 16 switched-off features: `ColumnListViewBe/ColumnListView.cpp` line 3199, 3231 (upstream: coveredcalc)
- 16 switched-off features: `Engine/CalcCore.cpp` line 294 (upstream: coveredcalc)
- 16 switched-off features: `UI/DialogUtility/WinDialogControlCreator.h` line 58 (upstream: coveredcalc)
- 16 switched-off features: `XML/NanchatteDOM/NCDElementImpl.cpp` line 333 (upstream: coveredcalc)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/deeperpeople

- 2 honest status: `README.md` line 8
- 14 do-nothing functions: `PeoplePrefView.cpp` line 236 (upstream: deeperpeople)
- 15 dead controls: `PeopleWindow.cpp` line 84 (upstream: deeperpeople)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/desknotes

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/eventual

- 2 honest status: `README.md` line 8
- 13 stub markers: `PreferencesPreflet/CategoryPreferencesView.cpp` line 342, 356, 357, 358, 360, 369, 371, 428, 438, 440, 447, 454 (upstream: eventual)
- 14 do-nothing functions: `Libraries/Activity/SoundSetupView.h` line 83 (upstream: eventual)
- 15 dead controls: `EventEditor/EventEditorMainWindow.cpp` line 567 (upstream: eventual)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/finance

- 2 honest status: `README.md` line 8
- 15 dead controls: `MainWindow.cpp` line 58 (upstream: finance)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/functionplotter

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/kmymoney

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `patches/kmymoney-5.1.3.patchset` line 1
- 6 patches explained: `patches/kmymoney-5.2.2.patchset` line 1
- 8 dependencies listed: `kanso/pack-kpac.sh` line 106
- 13 stub markers: `patches/kmymoney-5.1.3.patchset` line 18
- 13 stub markers: `patches/kmymoney-5.2.2.patchset` line 18
- 14 do-nothing functions: `kanso/qt-k/include/alkimia/alkenvironment.h` line 7 (upstream: kmymoney)
- 14 do-nothing functions: `kanso/qt-k/include/kf6qt.h` line 514, 516, 1545, 1558, 1605, 1616, 1617 (upstream: kmymoney)
- 16 switched-off features: `kmymoney-5.2.2.recipe` line 169
- 16 switched-off features: `kmymoney_kf5-5.1.3.recipe` line 157
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/libreoffice

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `kanso/kanso-build.patch` line 1, 1
- 6 patches explained: `patches/libreoffice-24.8.7.2.patchset` line 1
- 6 patches explained: `patches/libreoffice-6.4.7.2.patchset` line 1
- 8 dependencies listed: `kanso/pack-kpac.sh` line 59
- 16 switched-off features: `libreoffice-24.8.7.2.recipe` line 317, 318, 319, 320, 321, 322
- 16 switched-off features: `libreoffice-6.4.7.2.recipe` line 302, 303, 304, 305, 306, 307, 308, 309
- 16 switched-off features: `scripts/build-deps.sh` line 71, 83, 83, 83, 115
- 16 switched-off features: `scripts/build-kanso.sh` line 56, 58, 59, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74
- 17 one platform path: `patches/libreoffice-24.8.7.2.patchset` line 173, 429, 466
- 17 one platform path: `patches/libreoffice-6.4.7.2.patchset` line 40, 99, 640
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/memochip

- 2 honest status: `README.md` line 8
- 3 licence: `.` line 1, 1
- 5 recipe complete: `memochip-1.3~git.recipe` line 15
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/mrpeeps

- 2 honest status: `README.md` line 8
- 13 stub markers: `src/BitmapView.cpp` line 15 (upstream: mrpeeps)
- 13 stub markers: `src/Formatting.cpp` line 352, 358, 370, 389, 486, 587 (upstream: mrpeeps)
- 13 stub markers: `src/PeepsWindow.cpp` line 932, 934, 1211 (upstream: mrpeeps)
- 15 dead controls: `src/DataView.cpp` line 673, 680 (upstream: mrpeeps)
- 15 dead controls: `src/PeopleList.cpp` line 763, 776, 789, 816, 829, 842 (upstream: mrpeeps)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/organizer

- 2 honest status: `README.md` line 8
- 15 dead controls: `App/editApointmentView.cpp` line 61, 74 (upstream: organizer)
- 15 dead controls: `App/editScriptView.cpp` line 65, 78 (upstream: organizer)
- 15 dead controls: `App/exportView.cpp` line 19, 21 (upstream: organizer)
- 16 switched-off features: `App/Secret/glView.cpp` line 382 (upstream: organizer)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/remember

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/romannumbers

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/stylededitplus

- 2 honest status: `README.md` line 8
- 13 stub markers: `textview/ParagraphLayout.cpp` line 38, 427, 447, 943 (upstream: stylededitplus)
- 13 stub markers: `textview/TextDocument.cpp` line 143, 203, 252, 506, 520, 530, 538 (upstream: stylededitplus)
- 13 stub markers: `textview/TextDocumentLayout.cpp` line 31 (upstream: stylededitplus)
- 13 stub markers: `textview/TextDocumentTest.cpp` line 238, 246 (upstream: stylededitplus)
- 13 stub markers: `textview/TextDocumentView.cpp` line 160, 218, 311, 320, 364, 435 (upstream: stylededitplus)
- 13 stub markers: `textview/TextEditor.cpp` line 163, 171, 224, 250 (upstream: stylededitplus)
- 13 stub markers: `ui/Panels/FontPanel/FontPanel.cpp` line 17 (upstream: stylededitplus)
- 13 stub markers: `ui/StyledEditView.cpp` line 154, 172 (upstream: stylededitplus)
- 13 stub markers: `ui/StyledEditWindow.cpp` line 437, 469 (upstream: stylededitplus)
- 14 do-nothing functions: `edits_generic/UndoableEdit.cpp` line 48 (upstream: stylededitplus)
- 15 dead controls: `ui/Panels/FontPanel/FontWindow.cpp` line 39, 40 (upstream: stylededitplus)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/takenotes

- 2 honest status: `README.md` line 8
- 13 stub markers: `source/AppHashTable.cpp` line 12 (upstream: takenotes)
- 13 stub markers: `source/NoteWindow.h` line 43 (upstream: takenotes)
- 15 dead controls: `source/SettingsWindow.cpp` line 146 (upstream: takenotes)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/timebomb

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/timecop

- 2 honest status: `README.md` line 8
- 15 dead controls: `menu.cpp` line 63 (upstream: timecop)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/timetracker

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/tolmach

- 2 honest status: `README.md` line 8
- 13 stub markers: `PGBHandler.cpp` line 882 (upstream: tolmach)
- 16 switched-off features: `TolmachApp.cpp` line 126 (upstream: tolmach)
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/wakeup

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Productivity-Office/wordclock

- 2 honest status: `README.md` line 8
- 13 stub markers: `ClockView.cpp` line 434 (upstream: wordclock)
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/audio-plugins

- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 7 store category: `.` line 1
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/media

- 3 licence: `.` line 1
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/qt

- 3 licence: `.` line 1
- 13 stub markers: `qt6/style/qhaikustyle.cpp` line 1048, 3325, 3620 (upstream: qt6-haikuplugins-1d255f2)
- 16 switched-off features: `qt6/build-qtbase.sh` line 47, 48, 51, 52, 53
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/system

- 3 licence: `.` line 1
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/text

- 3 licence: `.` line 1
- 18 test record: `docs/test-record.txt` line 1

### System-Libraries/x11

- 3 licence: `.` line 1
- 13 stub markers: `kanso_x11/src/HostDisplay.c` line 190
- 13 stub markers: `kanso_x11/src/Shim.cpp` line 34, 2260, 2556, 2631, 2645, 2700
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/beostilink

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/commandtimer

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/randomizer

- 2 honest status: `README.md` line 8
- 15 dead controls: `AppWindow.cpp` line 55, 59, 63, 67 (upstream: randomizer)
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/runprogram

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/serviceswatcher

- 2 honest status: `README.md` line 8
- 13 stub markers: `IconUtils.h` line 8 (upstream: serviceswatcher)
- 13 stub markers: `ServiceListItem.cpp` line 230 (upstream: serviceswatcher)
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/slayer

- 2 honest status: `README.md` line 8
- 13 stub markers: `Hashtable.h` line 99 (upstream: slayer)
- 13 stub markers: `ThreadItem.cpp` line 88 (upstream: slayer)
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/superprefs

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/systeminfo

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/taskmanager

- 2 honest status: `README.md` line 8
- 13 stub markers: `ColumnListView/CLVColumn.h` line 100 (upstream: taskmanager)
- 13 stub markers: `ColumnListView/CLVListItem.h` line 44 (upstream: taskmanager)
- 13 stub markers: `ColumnListView/ColumnListView.h` line 72 (upstream: taskmanager)
- 13 stub markers: `Detector.cpp` line 104 (upstream: taskmanager)
- 13 stub markers: `Effects/ADither.cpp` line 109 (upstream: taskmanager)
- 13 stub markers: `GraphView.cpp` line 1379 (upstream: taskmanager)
- 13 stub markers: `Process.cpp` line 337 (upstream: taskmanager)
- 16 switched-off features: `ColumnListView/Colors.h` line 8 (upstream: taskmanager)
- 18 test record: `docs/test-record.txt` line 1

### System-Utilities/tipster

- 2 honest status: `README.md` line 8
- 18 test record: `docs/test-record.txt` line 1

### Unfinished/freerdp

- 4 one build entry point: `.` line 1
- 16 switched-off features: `freerdp-2.11.7.recipe` line 78, 82, 83, 84, 86, 87, 88, 89

### Unfinished/hakidecors

- 3 licence: `.` line 1
- 6 patches explained: `patches/hakidecors-0.1~git.patchset` line 1
- 13 stub markers: `HakiAsciiDecorator.cpp` line 75 (upstream: hakidecors)
- 13 stub markers: `HakiCDEDecorator.cpp` line 75 (upstream: hakidecors)
- 13 stub markers: `HakiDecorator.cpp` line 75, 305 (upstream: hakidecors)
- 13 stub markers: `HakiDecorator2.cpp` line 75, 305 (upstream: hakidecors)
- 13 stub markers: `HakiWin16Decorator.cpp` line 75 (upstream: hakidecors)
- 13 stub markers: `HakiWinXDecor.cpp` line 76 (upstream: hakidecors)

### Unfinished/iff_catalog

- 13 stub markers: `AmigaCatalog.cpp` line 338 (upstream: iff_catalog)
- 14 do-nothing functions: `AmigaCatalog.cpp` line 248 (upstream: iff_catalog)

### Unfinished/mpv

- 4 one build entry point: `.` line 1
- 13 stub markers: `patches/mpv-0.41.0.patchset` line 643
- 17 one platform path: `patches/mpv-0.41.0.patchset` line 141

### Unfinished/qemu

- 3 licence: `.` line 1
- 4 one build entry point: `.` line 1
- 6 patches explained: `patches/qemu-8.2.2-build.patchset` line 1
- 6 patches explained: `patches/qemu-8.2.2-haiku.patchset` line 1
- 6 patches explained: `patches/qemu-8.2.2.patchset` line 1
- 16 switched-off features: `qemu-8.2.2.recipe` line 201
- 17 one platform path: `patches/qemu-8.2.2.patchset` line 15, 115, 123
