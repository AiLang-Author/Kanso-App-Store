# Package tools

How to build, check, sign and publish one app. The tools find each other by their own location, so they work from any checkout.

| Setting | Meaning | Default |
|---|---|---|
| `KANSO_APP_STORE_DIR` | The tree of `<Category>/<app>/` folders. Set it to use these tools on another repository | The checkout the tool is in |
| `KANSO_OS_DIR` | Kanso OS checkout with a built `kpac` in `build/`, and the public key | `~/kanso-wt/main` |
| `KANSO_BR_OUT` | Buildroot output with the GCC 13 cross compiler | `~/kanso-br` |
| `KANSO_KPAC_OUT` | Where packages are written | `~/kanso-kpac-out` |

## 0. Check the app's folder

```sh
python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py Command-Line-Tools/ncdu
python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py --all --report docs/plan/APP_FOLDER_REPORT.md
```

It checks the folder against [APP_POLICY.md](../APP_POLICY.md): the folder is complete, tied to no one machine, holds no build output or secrets, is not a stub, and was seen working. Each problem is one line with its file and line. It finds stubs by pattern matching, so read the line before you change the code. A folder that fails is a warning in `kpac-port.sh` and `kpac-sign.sh`: the findings are printed and the run goes on.

The test record is `docs/test-record.txt` in the app's folder:

```
date: 2026-12-25
commit: <App Store commit>
version: 1.2.0
machine: QEMU x86_64
result: OK
screenshot: docs/screenshot.png
```

`result` is `OK` from `scripts/kanso-app-smoke.sh` for a window app, or `--version <output>` for a command. A new version has no record until it has been built once: build it with `KANSO_BEFORE_TEST=1`, test it, commit the record, then build it again to sign.

## 1. Build

```sh
App-Store-Scripts-Tools-Packager/kpac-port.sh Command-Line-Tools/ncdu
```

The app folder needs a `.recipe` (source address, checksum, license, summary) and a `kanso.build`, a shell file that defines `kanso_build` and `kanso_install`. The result is an unsigned `.kpac` and a source archive.

Native apps are packed by the Kanso OS build instead: `cmake --build build --target kpac-<name>`. An app with its own `pack-kpac.sh` is packed by that script.

## 2. Check

```sh
python3 -I App-Store-Scripts-Tools-Packager/kpac-self-contained.py STAGE --check
App-Store-Scripts-Tools-Packager/kpac-deps-check.sh BASE_PROVIDES DIR
App-Store-Scripts-Tools-Packager/kpac-needed-check.sh BASE_PROVIDES DIR
python3 -I App-Store-Scripts-Tools-Packager/kpac-install-check.py DIR/*.kpac
```

`kpac-install-check.py` applies the installer's own rules. An app may write only below `/usr/bin`, `/usr/lib/kanso` and `/usr/share/kanso`, and a directory that is not on the installer's shared list belongs to one package. Put licence texts in `/usr/share/kanso/<package>/licenses`: `/usr/share/licenses` is refused, and `/usr/share/kanso/licenses` would block the next package that uses it.

A package may use a library from a library package such as `qt6-base` instead of carrying it. Its metadata must then require that package by name and each library as `so:<library>`, and the file's RUNPATH must name `/usr/lib/kanso/lib/<package>/lib`. Pass the list with `--requires "qt6-base so:libQt6Core.so.6"`; `kpac-sign.sh` takes it from the package. See `Productivity-Office/libreoffice/kanso/pack-kpac.sh`.

`STAGE` is the staged package tree and `DIR` a folder of `.kpac` files. `BASE_PROVIDES` is `images/base-provides-2026.4.txt` in the Buildroot output. Every check must exit 0. `kpac-needed-check.sh` also runs `kpac-layout-check.py`.

Each check takes `--json`, for editors and agents. The exit code is the same, and standard output is one object:

```json
{"tool": "app-folder-check", "format": 1, "ok": false, "blocks_signing": false,
 "findings": [{"folder": "Games/luanti", "rule": 18, "rule_name": "test record",
   "file": "docs/test-record.txt", "line": 1, "message": "there is no test record", "upstream": ""}]}
```

| Field | Meaning |
|---|---|
| `format` | Raised when a field is removed or changes meaning. A new field does not raise it |
| `ok` | True when there are no findings, the same as exit code 0 |
| `blocks_signing` | True when `kpac-sign.sh` refuses a package with these findings. False when it prints a warning, or does not run this check |
| `findings` | Each has a `message`. The rest depends on the tool: `package`, `version`, `file`, `line`, `rule`, `kind` |

A tool that cannot run prints no object, only its message on standard error.

## 3. Sign and publish

Only the owner signs and publishes, after reading the check results. `kpac-sign.sh` runs the self-contained check again and `kpac-install-check.py`, and refuses the whole batch if one package fails. It also checks the app folder each package was built from, at the commit recorded in the package, and prints any findings as a warning. A program of the Kanso OS repository, such as the App Store itself, records its folder there instead; the script checks that `KANSO_OS_DIR` has that commit and skips the app folder check. A package that records no folder, or was packed with uncommitted changes, is refused.

```sh
App-Store-Scripts-Tools-Packager/kpac-sign.sh PACKAGE.kpac --key KEY.pem --pub KEY.pub
App-Store-Scripts-Tools-Packager/kpac-publish.sh PACKAGE.kpac --host SSH_TARGET --category NAME
```

## The other tools

| Tool | Job |
|---|---|
| `kpac-deps.sh` | Writes a package's `requires` and `provides`. Every packer calls it, including the Kanso OS build |
| `kpac-origin.py` | Records the source folder and commit in a package, through `kpac-deps.sh --origin APP_FOLDER`. They are the attributes `KANSO:origin_folder` and `KANSO:origin_commit`, because `kpac create` refuses an unknown metadata line |
| `kpac-pack-lib.py` | Packs the shared libraries listed in `System-Libraries/<group>/packages.json` as library packages |
| `kpac-share-qt.py` | Repacks a Qt app onto the shared Qt packages |
| `launchers/` | Launcher sources that `kpac-share-qt.py` compiles |

The `kpac` program itself and `kpac-activate-helper` are in Kanso OS, because they ship in the image.
