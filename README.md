# Kanso App Store

The source of the apps in the Kanso store: native apps, and the ports we are making native. Kanso is based on Haiku, but it is not the official distribution from the Haiku Project. https://haiku-os.org

**Read [APP_POLICY.md](APP_POLICY.md) before you add or change an app.** Every app in every category must meet the store's quality, code, packaging, and point-and-click setup standards, and hold its source, licence, build files, dependencies and an honest README; a folder that does not is not packed or signed.

## Store tools: build, check, sign, publish

Every script that makes a store package is in
**[App-Store-Scripts-Tools-Packager/](App-Store-Scripts-Tools-Packager/README.md)**:

- **Build:** `kpac-port.sh` builds a port from its recipe and `kanso.build`;
  `fetch-sources.sh` fetches outside sources; `kpac-pack-lib.py` packs the
  shared libraries in `System-Libraries/`.
- **Check:** `app-folder-check.py` (the app policy), `kpac-layout-check.py`,
  `kpac-deps-check.sh`, `kpac-needed-check.sh`, `kpac-self-contained.py`.
- **Sign and publish:** `kpac-sign.sh` (refuses anything not built by the
  Kanso GCC 13.2) and `kpac-publish.sh`. Only the key holder signs.
- **Launchers:** `launchers/`, small programs that start an app with its
  own library path.

`kpac` itself, the program that installs packages on a Kanso machine, is
part of Kanso OS: https://github.com/AiLang-Author/Kanso-Operating-System

## Where things are

Every app has one folder, `<Category>/<app>/`, with its source, recipe, patches, icons, launcher and docs.

| Folder | What is in it |
|---|---|
| `Command-Line-Tools` | Terminal programs |
| `Desktop-Input` | Docks, launchers, Deskbar and desktop add-ons, keyboard and mouse tools |
| `Development-Engineering` | Editors, GUI and resource tools, FreeCAD, Wine, the SDK |
| `Files-Backup` | File managers, renaming, search, encryption, backup, Tracker add-ons |
| `Games` | Games (must meet [Games/README.md](Games/README.md)) |
| `Graphics-Design` | Drawing, images, fonts |
| `Internet-Networking` | Browser, mail, chat, transfers, remote control |
| `Multimedia-Audio` | Audio, video, music, MIDI |
| `Productivity-Office` | Office, notes, calendars, calculators, dictionaries, the Assistant |
| `System-Utilities` | Monitoring and system tools |
| `Unfinished` | Ports with Kanso work in them that are not store packages yet |
| `System-Libraries` | Libraries several apps use, one folder per group: Qt, X11, text, media, system |
| `App-Store-Scripts-Tools-Packager` | The tools that build, check, sign and publish packages |

Store categories are not Deskbar menu sections. A package names its menu section itself.

## Build

Native apps build from a Kanso OS checkout, which provides the kits:

```sh
export KANSO_APP_STORE_DIR=/path/to/this/checkout
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_BeSpider
```

An app with a recipe and a `kanso.build` file builds with [App-Store-Scripts-Tools-Packager/kpac-port.sh](App-Store-Scripts-Tools-Packager/README.md).

The Kanso system image takes four programs from here: Mail Hound's launcher, the Assistant, its workspace and First Night.

## License

Recipes, patches and tools are MIT licensed; see [LICENSE.md](LICENSE.md). Each app keeps its own license; see [THIRD_PARTY.md](THIRD_PARTY.md).
