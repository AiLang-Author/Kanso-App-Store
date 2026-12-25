# Kanso App Store

The source of the apps in the Kanso store: native apps, and the ports we are making native. Kanso is based on Haiku, but it is not the official distribution from the Haiku Project. https://haiku-os.org

**Read [APP_POLICY.md](APP_POLICY.md) before you add or change an app.** Every app folder holds its source, licence, build files, dependencies and an honest README; a folder that does not is not packed or signed.

## Where things are

Every app has one folder, `<Category>/<app>/`, with its source, recipe, patches, icons, launcher and docs.

| Folder | What is in it |
|---|---|
| `Command-Line-Tools` | Terminal programs |
| `Desktop-Input` | Docks, launchers, Deskbar and desktop add-ons, keyboard and mouse tools |
| `Development-Engineering` | Editors, GUI and resource tools, FreeCAD, Wine, the SDK |
| `Files-Backup` | File managers, renaming, search, encryption, backup, Tracker add-ons |
| `Games` | Games |
| `Graphics-Design` | Drawing, images, fonts |
| `Internet-Networking` | Browser, mail, chat, transfers, remote control |
| `Multimedia-Audio` | Audio, video, music, MIDI |
| `Productivity-Office` | Office, notes, calendars, calculators, dictionaries, the Assistant |
| `System-Utilities` | Monitoring and system tools |
| `Unfinished` | Ports with Kanso work in them that are not store packages yet |
| `System-Libraries` | Libraries several apps use, one folder per group: Qt, X11, text, media, system |
| `appstore` | The tools that build, check, sign and publish packages |

Store categories are not Deskbar menu sections. A package names its menu section itself.

## Build

Native apps build from a Kanso OS checkout, which provides the kits:

```sh
export KANSO_APP_STORE_DIR=/path/to/this/checkout
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_BeSpider
```

An app with a recipe and a `kanso.build` file builds with [appstore/kpac-port.sh](appstore/README.md).

The Kanso system image takes three programs from here: Mail Hound's launcher, the Assistant and its workspace.

## License

Recipes, patches and tools are MIT licensed; see [LICENSE.md](LICENSE.md). Each app keeps its own license; see [THIRD_PARTY.md](THIRD_PARTY.md).
