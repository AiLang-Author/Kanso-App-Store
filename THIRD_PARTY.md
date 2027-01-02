# Licenses in the Kanso App Store

Some recipes and patches here came from HaikuPorts
(https://github.com/haikuports/haikuports). The recipes, patches and tools
in this repository are MIT licensed (see LICENSE.md), copyright The
HaikuPorts Project and The Kanso OS Authors.

The software a recipe builds is not covered by LICENSE.md. Each port keeps
its upstream license. The recipe's `LICENSE` field names it, and a port's
`licenses/` directory holds any license text that is not a common one. A
package built from a recipe carries that license with it.

Kanso OS itself is MIT licensed:
https://github.com/AiLang-Author/Kanso-Operating-System

## Command-line tools

These ports are store packages of kind `cli`. The recipe `LICENSE` field
names the upstream license. A GPL or LGPL package ships its source tarball
beside the `.kpac`.

| Port | Version | License |
|---|---|---|
| btop | 1.4.8 | Apache v2 |
| fzf | 0.76.0 | MIT |
| fd | 10.5.2 | MIT and Apache v2 |
| ncdu | 1.22 | MIT. This is the C release. ncdu 2 is Zig, and this image has no Zig. |
| mtr | 0.97 | GNU GPL v2 |
| 7zip | 26.06 | GNU LGPL v2.1, plus the unRAR restriction. The text is in `Command-Line-Tools/7zip/licenses/`. Those RAR sources may not be used to re-create the RAR compressor. |

## Applications

These are store packages of kind `app`. A GPL package ships its source tarball beside the `.kpac`.

| Port | Version | License |
|---|---|---|
| ardour | 9.11.0 | GNU GPL v2. Upstream tarball `Ardour-9.11.0.tar.bz2`. The Kanso launcher and pack script are `Multimedia-Audio/ardour/`. The X11 shim is `System-Libraries/x11/kanso_x11`. |
| libreoffice | 24.8.7.2 | Mozilla Public License v2.0. Upstream tarball `libreoffice-24.8.7.2.tar.gz` from https://download.documentfoundation.org/libreoffice/src/24.8.7/. It is not stored in git because it is larger than GitHub's file limit. The Kanso edits are `Productivity-Office/libreoffice/kanso/kanso-build.patch`. The launcher and pack script are in that same directory. The older recipe in that folder is not the build that produced the store package. |
| telegram-desktop | 7.1.3 | GNU GPL v3. Upstream tarball `tdesktop-7.1.3-full.tar.gz` from https://github.com/telegramdesktop/tdesktop/releases/download/v7.1.3/. It is not stored in git because it is larger than GitHub's file limit. The launcher and pack script are `Internet-Networking/telegram-desktop/kanso/`. The older recipe in that folder is not the build that produced the store package. |
| kmymoney | 5.2.2 | GNU GPL v2 or later. Upstream tarball `kmymoney-5.2.2.tar.xz`, sha256 `40b6639e6a216100d20248ed74fa154202f9ccdfbc335227cedc1bef8ea5d377`. It is not stored in git. The Qt stand-in, launcher, pack script, and hole list are `Productivity-Office/kmymoney/kanso/`. The older recipe in that folder is not the build that produced the store package. Quality is unknown: see `HOLES.md`. |
| freecad | 1.1.4 | GNU LGPL v2.1 or later. Upstream commit `4fd3bf3`, not changed. All sources and their checksums are in `Development-Engineering/freecad/SOURCES`, all licence texts in `licenses/` there. The package also has OCCT 7.8.1 (LGPL v2.1 with exception), Coin 4.0.10 and pivy (BSD-3-Clause), PySide6 6.10.3 (LGPL v3), VTK 9.2.6 (BSD-3-Clause), HDF5 1.10.11 (BSD), MED 4.1.1 (LGPL v3 or later), Boost, Xerces-C (Apache-2.0), fmt, yaml-cpp, numpy, PyYAML, packaging, ply and defusedxml. |
| kanso-sdk | 2.0.3 | GCC 13.2 and binutils 2.40: GNU GPL v3 or later, GCC with the Runtime Library Exception. make, bison, m4, autoconf: GPL v3 or later. automake: GPL v2 or later. CMake: BSD-3-Clause. Ninja: Apache v2. flex: BSD. pkgconf: ISC. Perl: Artistic or GPL v1 or later. glibc headers: LGPL v2.1 or later. The texts are in `Development-Engineering/kanso-sdk/licenses/`, the sources are the upstream archives buildroot names. https://gcc.gnu.org |
| vs-code | 4.151.0.1 | MIT: VS Code (Microsoft) as code-server (Coder), and the Kanso SDK plugin. With Node 24.22.3 (MIT and others), ripgrep 14.1.1 (MIT or Unlicense) and the native modules named in `Development-Engineering/vs-code/SOURCES` (MIT, BSD-3-Clause). The texts are in `licenses/` there. https://github.com/coder/code-server |
| cinema (source only, no longer a store package) | 1.6.8 | MIT. Andrea Bernardi (atomozero). Source is `Multimedia-Audio/mediaplayer/cinema`. Its sources are to become part of MediaPlayer: see `INTEGRATION.md` there. https://github.com/atomozero/Cinema |
| lanterna | 1.0.0 | MIT. Andrea Bernardi (atomozero). Source is `Internet-Networking/lanterna`. https://github.com/atomozero/LANterna |
| localsend | 1.6.0 | MIT. Andrea Bernardi (atomozero). Vendors libqrencode 4.1.1 (GNU LGPL v2.1, Kentaro Fukuchi) in `third_party/libqrencode`. https://github.com/atomozero/LocalSend |
| teslaviewer | 1.1.1 | MIT. Andrea Bernardi (atomozero). Source is `Multimedia-Audio/teslaviewer`. https://github.com/atomozero/TeslaViewer |
| sotoportego | 0.3.0 | MIT. Andrea Bernardi (atomozero). Source is `Internet-Networking/sotoportego`. The store package is the window. The tunnel daemon is not in the package. https://github.com/atomozero/Sotoportego |
| atomo123 | 0.9.1 | User interface: MIT, Andrea Bernardi (atomozero), `ui/`. Spreadsheet engine in `engine/`: derived from Sum-It, Copyright 1996-2000 Hekkelman Programmatuur B.V., BSD 4-clause with the advertising clause. Binary and source notices must include: "This product includes software developed by Hekkelman Programmatuur B.V." The package carries that line in `usr/share/doc/atomo123/NOTICE`. Translators are not linked into this build. https://github.com/atomozero/Atomo123 |
| moe | 2.0.0 | GNU GPL v2. Original mascot by Okada Jun, 2001. AI fork by Andrea Bernardi (atomozero). Source is `Desktop-Input/moe`. This Kanso build is the window sitter. It does not call Claude. The Haiku HTTP client is `source/haiku/MoeClaudeClient.cpp` and is not linked. https://github.com/atomozero/Moe-AI |
| mediawerks | not released | GNU GPL v2 only. The native Kanso window for the Ardour 9.11 engine. The text is `Multimedia-Audio/mediawerks/COPYING`. |
| assistant, assistant-workspace | not versioned | MIT. Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. The text is the `LICENSE` file in each folder. |
| first-night | 1.0.0 | Sean Collins Software License (SCSL v1.0). Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. The text is `Multimedia-Audio/first-night/LICENSE`. |
| how-to-animate-with-svg | 1.0.0 | Sean Collins Software License (SCSL v1.0). Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. The text is `Graphics-Design/how-to-animate-with-svg/LICENSE`. |

| luanti | 5.18.1 | GNU LGPL v2.1 or later (code), CC BY-SA 3.0 and others (media). The texts are `Games/luanti/COPYING.LESSER` and `Games/luanti/LICENSE.txt`. https://www.luanti.org |
| opence | 0.1.0 (main branch) | GNU AGPL v3. The text is `Games/opence/LICENSE`. The game needs retail Halo CE assets (not included). https://github.com/OpenCommunityEdition/OpenCE |
| sauerbraten | 2020-12-29 edition | Zlib (engine), other (content). The text is `Games/sauerbraten/LICENSE`. https://sauerbraten.org |
| supertuxkart | 1.5 | GNU GPL v3 or later (code), mixed (data). The text is `Games/supertuxkart/COPYING`. https://supertuxkart.net |
| warzone2100 | 4.7.0 | GNU GPL v3 or later. The text is `Games/warzone2100/COPYING`. Bundled third-party libraries have their own licenses; see upstream `README-LICENSING.md`. https://github.com/Warzone2100/warzone2100 |

## Native applications

The source of each is in its own folder, with Kanso edits. The licence is the
one its README names. "Public Commons" marks an app whose
author published it with no licence. It is not a public-domain dedication: the
author can claim the work at any time, and that claim controls.

| Port | Version | License |
|---|---|---|
| 2pow | 1.2.2 | MIT. The text is `Games/2pow/LICENSE`. https://github.com/threedeyes/2Pow |
| a_book | 1.1 | MIT. The text is `Productivity-Office/a_book/LICENSE`. https://github.com/HaikuArchives/A-Book |
| aesaddon | 0.3.1 | MIT. The text is `Files-Backup/aesaddon/LICENSE`. https://github.com/HaikuArchives/AESAddOn |
| app2png | 1.0.0 | MIT. The text is `Development-Engineering/app2png/LICENSE`. https://github.com/HaikuArchives/app2png |
| attrify | 1.0.2 | BSD (3-clause). The text is `Files-Backup/attrify/LICENSE`. https://github.com/DigitalBox98/Attrify |
| auralillusion | 4.0 | BSD style, with an acknowledgment in the documentation. The text is `Multimedia-Audio/auralillusion/licenses/AuralIllusion`. http://www.blachford.info/blachtech/ai4.html |
| babybe | 2.2~git | Public Commons. The text is `Games/babybe/LICENSE`. https://github.com/HaikuArchives/BabyBe |
| backup | 0.0.1 | MIT. The text is `Files-Backup/backup/LICENSE`. https://codeberg.org/kallisti5/haiku-backup |
| bamkeys | 1.0.0 | MIT. The text is `Desktop-Input/bamkeys/LICENSE`. https://github.com/bvarner/bamkeys |
| batchrename | 0.2.0 | MIT. The text is `Files-Backup/batchrename/LICENSE`. https://github.com/axeld/rename |
| bdhcalc | 1.1 | Zlib. The text is `Productivity-Office/bdhcalc/LICENSE.txt`. https://github.com/HaikuArchives/BDH-Calc |
| bdirectconnect | 0.5.0~git | BSD (3-clause). The text is `Internet-Networking/bdirectconnect/LICENSE`. https://github.com/HaikuArchives/BeDC |
| bebattle | 1.0.0 | MIT. The text is `Games/bebattle/LICENSE`. https://github.com/HaikuArchives/BeBattle/ |
| bebuilder | 0.5.2~git | Be Sample Code License. The text is `Development-Engineering/bebuilder/LICENSE`. https://github.com/HaikuArchives/BeBuilder |
| becheckers | 1.0.1 | MIT. The text is `Games/becheckers/LICENSE`. https://github.com/HaikuArchives/BeCheckers |
| bemines | 1.2.1 | MIT. The text is `Games/bemines/LICENSE`. https://github.com/HaikuArchives/BeMines |
| benettris | 0.2 | GNU GPL v2. The text is `Games/benettris/LICENSE`. https://github.com/HaikuArchives/BeNetTris |
| beostilink | 0~git | GNU GPL v2. The text is `System-Utilities/beostilink/LICENSE.rtf`. https://github.com/HaikuArchives/BeOSTiLink |
| beshare | 3.04 | Public Commons for the BeShare sources, file `Internet-Networking/beshare/LICENSE`. MUSCLE is BSD, file `muscle/LICENSE`. Santa keeps `santa/LICENSE.md`. http://web.ncf.ca/au829/BeOS/BeShare_3.04.zip |
| bespider | 0.1.1 | MIT. The text is `Games/bespider/COPYING`. https://github.com/HaikuArchives/BeSpider/ |
| betex | 20220223 | MIT. The text is `Productivity-Office/betex/LICENSE`. https://github.com/HaikuArchives/BeTeX |
| bevexed | 20141224 | MIT. The text is `Games/bevexed/LICENSE`. https://github.com/HaikuArchives/BeVexed |
| bong | 1.4~git | Freeware, "do as you will". The text is `Games/bong/licenses/bong`. https://github.com/HaikuArchives/Bong |
| bshisen | 1.2 | MIT. The text is `Games/bshisen/LICENSE`. https://github.com/HaikuArchives/BShisen |
| bsnow | 1.0.0 | MIT. The text is `Games/bsnow/LICENSE`. https://github.com/HaikuArchives/BSnow |
| cdplayer | 1.0 | Be Sample Code License. The text is `Multimedia-Audio/cdplayer/LICENSE`. https://github.com/HaikuArchives/CDPlayer |
| chromium | 04f0d865 (not versioned) | BSD 3-Clause, the text comes with the upstream source. The Kanso patches and `Unfinished/chromium/kanso-ozone/` are MIT. https://www.chromium.org |
| colors | 2.3 | MIT. The text is `Graphics-Design/colors/LICENSE`. https://github.com/jscipione/Colors |
| connect4 | 1.0.0 | GNU GPL v2. The text is `Games/connect4/LICENSE`. https://github.com/HaikuArchives/Connect4 |
| conway | 0.9 | GNU GPL v2. The text is `Games/conway/COPYING`. https://github.com/HaikuArchives/Conway |
| copynametoclipboard | 1.0.1 | MIT. The text is `Files-Backup/copynametoclipboard/LICENSE`. https://github.com/HaikuArchives/CopyNameToClipboard |
| coveredcalc | 1.10.0 | MIT. The text is `Productivity-Office/coveredcalc/license.txt`. https://code.google.com/p/coveredcalc |
| deeperpeople | 1.0.0 | BSD (3-clause). The text is `Productivity-Office/deeperpeople/LICENSE`. https://github.com/HaikuArchives/$APP |
| desknotes | 1.2.1 | BSD (3-clause). The text is `Productivity-Office/desknotes/LICENSE.txt`. https://github.com/HaikuArchives/DeskNotes |
| dockbert | 1.0.2b1 | BSD (3-clause). The text is `Desktop-Input/dockbert/LICENSE`. https://github.com/HaikuArchives/DockBert |
| drumku | 0.5.0 | MIT. The text is `Multimedia-Audio/drumku/LICENSE`. https://github.com/rations/DRUMku |
| filwip | 2.0.0 | Somebody Public License: modified versions must say so; commercial bundling needs the author. The text is `Files-Backup/filwip/licenses/SPL`. https://github.com/HaikuArchives/FilWip |
| finance | 1.0.0 | GNU GPL v2. The text is `Productivity-Office/finance/LICENSE`. https://github.com/HaikuArchives/Finance |
| fontboy | 0.9.8 | Artistic. The text is `Graphics-Design/fontboy/LICENSE`. https://github.com/HaikuArchives/FontBoy |
| freerdp | 2.11.7 | Apache v2. The text is `Unfinished/freerdp/LICENSE`. https://freerdp.com |
| friss | 0.9.0 | MIT. The text is `Internet-Networking/friss/LICENSE`. https://pulkomandy/projects/fRiSS |
| ftppositive | 1.2.2 | MIT. The text is `Internet-Networking/ftppositive/LICENSE`. https://github.com/HaikuArchives/FtpPositive |
| functionplotter | 0.9.2 | GNU GPL v2. The text is `Productivity-Office/functionplotter/LICENSE`. https://github.com/HaikuArchives/FunctionPlotter |
| genesis_commander | 0.49 | MIT. The text is `Files-Backup/genesis_commander/LICENSE`. https://github.com/HaikuArchives/GenesisCommander |
| gloom3d | 1.0.0 | GNU GPL v3. The text is `Games/gloom3d/LICENSE`. https://github.com/HaikuArchives/Gloom3D |
| goingdown | 1.1 | MIT. The text is `Internet-Networking/goingdown/LICENSE.md`. https://codeberg.org/mattlacey/GoingDown/releases |
| haikuwebsearch | 0~git | MIT. The text is `Internet-Networking/haikuwebsearch/LICENSE`. https://github.com/Oyami-Srk/HaikuWebSearch |
| hakidecors | 0.1~git | MIT. The text is `Unfinished/hakidecors/MIT`. https://github.com/s40in/HakiDecors |
| hdialog | 0.2 | MIT. The text is `Development-Engineering/hdialog/LICENSE`. https://github.com/atalax/hdialog |
| hexvexed | 1.8 | MIT. The text is `Games/hexvexed/LICENSE`. https://bitbucket.org/scottmc/hexvexed |
| iceweasel | not versioned | MPL v2, the text comes with the upstream source. https://www.mozilla.org/firefox |
| iff_catalog | 0.5 | MIT. The text is `Unfinished/iff_catalog/LICENSE`. http://pulkomandy.tk/_/_Development/_IFFCatalog |
| imagetoicon | 1.0 | GNU GPL v2. The text is `Graphics-Design/imagetoicon/License.rst`. https://github.com/augiedoggie/ImageToIcon |
| jammin | 0.1.0 | MIT. The text is `Development-Engineering/jammin/LICENSE`. https://github.com/HaikuArchives/JamMin |
| kansotask | 1.0.0 | MIT. The text is `System-Utilities/kansotask/LICENSE`. Native Kanso app. |
| kasen | 1.0.0 | MIT. The text is `Multimedia-Audio/kasen/LICENSE`. https://github.com/rations/kasen |
| keycursor | 1.2 | Be Sample Code License. The text is `Desktop-Input/keycursor/LICENSE`. https://github.com/HaikuArchives/KeyCursor |
| lightsoff | 1.1 | MIT. The text is `Games/lightsoff/LICENSE`. https://github.com/HaikuArchives/$APP |
| mailhound | 160.0 | MPL v2, the text comes with the upstream source. https://www.thunderbird.net |
| matching-columns | 0.1.0~git | MIT. The text is `Games/matching-columns/LICENSE.md`. https://github.com/spiceweasel/matching-columns |
| mediaplayer | not versioned | MIT, the text comes with the upstream source. |
| medicationmanager | 1.2.1 | MIT. Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. The text is `Productivity-Office/medicationmanager/LICENSE`. Native Kanso app (grew out of Peptide Dose). |
| melt | 1.3.0 | MIT. The text is `Multimedia-Audio/melt/LICENSE.TXT`. https://github.com/matthiasr/melt |
| midikeyboard | 1.0.0 | GNU LGPL v2. The text is `Multimedia-Audio/midikeyboard/COPYING`. https://github.com/HaikuArchives/MidiKeyboard |
| minesweeper | 20150109 | MIT. The text is `Games/minesweeper/LICENSE`. https://github.com/HaikuArchives/Minesweeper |
| mpv | 0.41.0 | GNU GPL v2. The text is `Unfinished/mpv/LICENSE.GPL`. https://mpv.io/ |
| mrpeeps | 1.2 | MIT. The text is `Productivity-Office/mrpeeps/LICENSE`. https://github.com/HaikuArchives/MrPeeps |
| namku | 0.5.0 | MIT. The text is `Multimedia-Audio/namku/LICENSE`. https://github.com/rations/NAMku |
| namp | 0.8.0 | MIT. The text is `Multimedia-Audio/namp/LICENSE`. https://github.com/rations/NAMp-rations |
| peptidedose | 1.0.1 | MIT. Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. The text is `Productivity-Office/peptidedose/LICENSE`. Native Kanso app. |
| rations-pedals | 0.2.0 | MIT. The text is `Multimedia-Audio/rations-pedals/LICENSE`. https://github.com/rations/rations-pedals |
| big-bubble-muff | 0.1.0 | MIT. The text is `Multimedia-Audio/big-bubble-muff/LICENSE`. https://github.com/rations/Big-Bubble-Muff-VST3 |
| chow-tape | 2.11.4 | GPL-3.0. The text is `Multimedia-Audio/chow-tape/LICENSE`. https://github.com/jatinchowdhury18/AnalogTapeModel |
| chowcentaur | 1.4.0 | BSD 3-Clause. The text is `Multimedia-Audio/chowcentaur/LICENSE`. https://github.com/jatinchowdhury18/KlonCentaur |
| dragonfly-reverb | 3.2.11 | GPL-3.0-or-later. The text is `Multimedia-Audio/dragonfly-reverb/LICENSE`. Freeverb3 is GPL-2.0-or-later, KISS FFT is BSD 3-Clause; their texts are in the package. https://github.com/michaelwillis/dragonfly-reverb |
| zl-equalizer | 1.4.2 | AGPL-3.0. The text is `Multimedia-Audio/zl-equalizer/LICENSE`. Highway: Apache 2.0 or BSD 3-Clause. zldsp_fft: Apache 2.0. https://github.com/ZL-Audio/ZLEqualizer |
| byod | 1.3.1 | GPL-3.0. The text is `Multimedia-Audio/byod/LICENSE`. JUCE and some modules of chowdsp_utils: GPL 3. The other modules, RTNeural, xsimd, chowdsp_wdf and math_approx: BSD 3-Clause. magic_enum and sst-cpputils: MIT. ea_variant: Boost 1.0. https://github.com/Chowdhury-DSP/BYOD |
| dexed | 1.1.1 | GPL-3.0. The text is `Multimedia-Audio/dexed/LICENSE`. The FM engine (msfa): Apache 2.0, text in `LICENSE.msfa` there. The library for scales: MIT. https://github.com/asb2m10/dexed |
| surge-xt | 1.4.2 | GPL-3.0. The text is `Multimedia-Audio/surge-xt/LICENSE`. Most libraries are GPL-3.0 or MIT, PFFFT has its own BSD-like terms; the texts are in the package. The Voxengo impulses may only be passed on complete, unaltered and free of charge. https://github.com/surge-synthesizer/surge |
| noise-suppression | 1.22 | GPL-3.0. The text is `Multimedia-Audio/noise-suppression/LICENSE`. RNNoise: BSD 3-Clause, the text is in the package. https://github.com/werman/noise-suppression-for-voice |
| neural-amp-modeler | 0.8.2 | MIT. The text is `Multimedia-Audio/neural-amp-modeler/LICENSE`. NeuralAmpModelerCore, AudioDSPTools, nlohmann/json: MIT. Eigen: MPL 2.0. Parts of iPlug2 and WDL: zlib-like. The texts are in the package. https://github.com/sdatkinson/NeuralAmpModelerPlugin |
| cardinal | 26.02 | GPL-3.0-or-later as a whole. The text is `Multimedia-Audio/cardinal/LICENSE`. Many panels and the Rack knobs and sockets are CC-BY-NC, CC-BY-NC-SA or CC-BY-NC-ND, and some are used with a permission given to Cardinal, so the package may only be given away free of charge. `LICENSES.md` and `LICENSE-PERMISSIONS.md` in the package have the terms of every part. libsndfile: LGPL-2.1. libogg, libvorbis, FLAC, Opus: BSD. https://github.com/DISTRHO/Cardinal |
| nightandday | 0.1.2 | GNU GPL v2. The text is `Desktop-Input/nightandday/License`. https://github.com/HaikuArchives/NightAndDay |
| niue | 20140701 | Non-commercial use and redistribution only. The text is `Development-Engineering/niue/licenses/Niue`. https://github.com/HaikuArchives/Niue |
| openoriginpackage | 1.1.3 | MIT. The text is `Files-Backup/openoriginpackage/LICENSE`. https://github.com/humdingerb/OpenOriginPackage |
| peek | 20140206 | BSD (3-clause). The text is `Graphics-Design/peek/license`. https://github.com/HaikuArchives/Peek |
| peggy | 0.7.5 | MIT. The text is `Games/peggy/LICENSE`. https://codeberg.org/andimachovec/Peggy |
| ponpokodiff | 0.5.2 | MIT. The text is `Development-Engineering/ponpokodiff/LICENSE`. https://github.com/HaikuArchives/PonpokoDiff |
| qemu | 8.2.2 | GNU GPL v2, the text comes with the upstream source. https://www.qemu.org/ |
| quicklaunch | 1.9 | MIT. The text is `Desktop-Input/quicklaunch/LICENSE`. https://codeberg.org/humdinger/quicklaunch |
| randomizer | 1.2.2 | MIT. The text is `System-Utilities/randomizer/LICENSE`. https://github.com/HaikuArchives/Randomizer/ |
| rawaes | 1.1 | Free to distribute, only with its source. The text is `Files-Backup/rawaes/licenses/Rawaes`. https://github.com/bbjimmy/rawaes |
| rename | 3.9.0 | Public Domain. The text is `Files-Backup/rename/License`. https://github.com/bbjimmy/ReName_for_HAIKU |
| resourcer | 3.0 | BSD (3-clause). The text is `Development-Engineering/resourcer/LICENSE`. https://github.com/HaikuArchives/Resourcer |
| rktuner | 0.5.0 | MIT. The text is `Multimedia-Audio/rktuner/LICENSE`. https://github.com/rations/rktuner |
| romannumbers | 1.0~git | MIT. The text is `Productivity-Office/romannumbers/LICENSE`. https://github.com/cnelmortimer/RomanNumbers |
| runprogram | 1.0rc1 | MIT. The text is `System-Utilities/runprogram/LICENSE`. https://github.com/HaikuArchives/RunProgram/ |
| samedi | 1.3 | MIT. The text is `Multimedia-Audio/samedi/LICENSE`. https://codeberg.org/humdinger/samedi |
| scoundrel | 1.0.0 | MIT. The text is `Games/scoundrel/LICENSE`. https://github.com/D3codes/ScoundrelHaiku |
| searxng | 2026.12.23 | GNU AGPL v3 or later. The text is `Internet-Networking/searxng/COPYING`. https://github.com/searxng/searxng |
| serviceswatcher | 1.0 | BSD (3-clause). The text is `System-Utilities/serviceswatcher/License`. https://Perelandra0x309.github.io/serviceswatcher |
| shredder | 1.0.0 | MIT. The text is `Files-Backup/shredder/LICENSE`. https://github.com/HaikuArchives/Shredder |
| sidplayer | 4.4 | GNU GPL v2. The text is `Multimedia-Audio/sidplayer/COPYING`. http://sidplayer.cebix.net/ |
| simplebackup | 2.0.1 | BSD (3-clause). The text is `Files-Backup/simplebackup/License`. https://perelandra0x309.github.io/simplebackup |
| snapshot | 1.0 | BSD (3-clause). The text is `Files-Backup/snapshot/LICENSE`. https://github.com/HaikuArchives/SnapShot |
| stylededitplus | 1.0 | MIT. The text is `Productivity-Office/stylededitplus/LICENSE`. https://github.com/Paradoxianer/StyledEditPlus |
| superfreecell | 0.1.0 | MIT. The text is `Games/superfreecell/LICENSE`. https://github.com/aarroyoc/SuperFreeCell |
| superprefs | 1.0 | MIT. The text is `System-Utilities/superprefs/LICENSE`. https://github.com/HaikuArchives/SuperPrefs |
| systeminfo | 2 | MIT. The text is `System-Utilities/systeminfo/LICENSE`. https://github.com/disreali/SystemInfo |
| taskmanager | 0.1.7 | Apache v2. The text is `System-Utilities/taskmanager/LICENSE.TXT`. https://github.com/HaikuArchives/TaskManager |
| thememanager | 1.0~git | MIT. The text is `Desktop-Input/thememanager/LICENSE`. https://github.com/mmuman/HaikuThemeManager/ |
| timetracker | 0.2 | GNU GPL v1. The text is `Productivity-Office/timetracker/LICENSE`. https://github.com/HaikuArchives/TimeTracker |
| tipster | 1.1.3 | MIT. The text is `System-Utilities/tipster/LICENSE`. https://github.com/HaikuArchives/Tipster |
| tolmach | 1.1.0 | GNU GPL v2. The text is `Productivity-Office/tolmach/COPYING`. https://github.com/HaikuArchives/tolmach |
| trackrunner | 0.3 | MIT. The text is `Files-Backup/trackrunner/License.rst`. https://github.com/augiedoggie/TrackRunner |
| transplus | 0.6 | GNU GPL v2. The text is `Unfinished/transplus/LICENSE`. https://github.com/HaikuArchives/TransPlus |
| trax | 1.1.1 | GNU GPL v2. The text is `Files-Backup/trax/GPL`. https://github.com/HaikuArchives/TraX/ |
| universalscroller | 4.0.1~20171227 | GNU GPL v2. The text is `Desktop-Input/universalscroller/LICENSE.txt`. https://github.com/HaikuArchives/UniversalScroller |
| vision | 0.10.6 | MPL v1.1. The text is `Internet-Networking/vision/LICENSE`. https://github.com/HaikuArchives/Vision/ |
| vncviewer | 3.3.1r6 | GNU GPL v2. The text is `Internet-Networking/vncviewer/LICENCE.TXT`. https://github.com/HaikuArchives/VNCViewer |
| vwget | 20141229 | GNU GPL v2. The text is `Internet-Networking/vwget/COPYING`. https://github.com/HaikuArchives/VWGet |
| weather | 1.2 | MIT. The text is `Internet-Networking/weather/LICENSE`. https://github.com/HaikuArchives/Weather |
| wine | 11.8 | LGPL v2.1 or later, the text comes with the upstream source. https://www.winehq.org |
| wonderbrush | 2.1.2 | MIT. The text is `Graphics-Design/wonderbrush/LICENSE`. https://github.com/stippi/WonderBrush-v2 |
| wordclock | 0.1.1 | MIT. The text is `Productivity-Office/wordclock/LICENSE`. https://github.com/Janus2/WordClock |
| zookeeper | 2.1.1 | Public Domain. The text is `Development-Engineering/zookeeper/License`. https://github.com/HaikuArchives/ZooKeeper |

## System libraries

Shared library packages, in `System-Libraries/`. Each package carries its own
licence texts.

| Port | Version | License |
|---|---|---|
| qt | 6.10.3 | Qt: LGPL v3, GPL v2 or v3. PCRE2, double-conversion: BSD. md4c: MIT. libb2: CC0. Kanso's plug-ins come from threedeyes/qt6-haikuplugins; the text is `System-Libraries/qt/qt6/LICENSE` |
| x11 | see `packages.json` | MIT; libbsd and libmd: BSD and ISC |
| text | see `packages.json` | ICU: Unicode licence. HarfBuzz: MIT. Graphite2: LGPL v2.1 or later |
| media | see `packages.json` | FFmpeg: LGPL v2.1 or later. The others: BSD |
| system | see `packages.json` | libgomp: GPL v3 with the GCC exception. libsystemd, libgcrypt, libgpg-error: LGPL v2.1 or later. D-Bus: AFL v2.1 or GPL v2. The others: BSD and MIT |
| audio-plugins | commits in `SOURCES` | VST3-renku: MIT. LV2-renku: ISC |
