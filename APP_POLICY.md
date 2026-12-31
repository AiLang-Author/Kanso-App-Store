# App policy

Every app in this repository is easy to find, easy to build, and honest about
what works. Anyone, a person or an agent, can open an app's folder and build
it without asking where anything is. This rule exists because the HaikuPorts
layout we inherited was the opposite: managing the work took more effort than
the work.

A folder that does not meet this policy is not packed, signed or published.
Quality, usability, and clean asset setup are publication gates across **every** category in the App Store—not just `Games`. Games must also meet the controller support gate in [Games/README.md](Games/README.md).

## Quality, Usability & Asset Setup (All Categories)

Every app entering the App Store—across `Multimedia-Audio`, `Games`, `Graphics-Design`, `Productivity-Office`, `Internet-Networking`, `Development-Engineering`, `Files-Backup`, `Desktop-Input`, `System-Utilities`, and `Command-Line-Tools`—must meet a minimum consumer usability and engineering standard:

- **Actually works end-to-end:** Launches cleanly, runs reliably without crashes, and has working rendering, audio, and input (no half-working ports or broken core features).
- **No mystery-meat UI:** GUI controls, menus, and settings must be clear, labeled, and discoverable without guessing hidden shortcuts or reading source code (see [AGENT/UI_STANDARDS.md](AGENT/UI_STANDARDS.md)).
- **Code quality:** Follow [AGENT/ENGINEERING_STANDARD.md](AGENT/ENGINEERING_STANDARD.md) and [AGENT/CODE_HYGIENE.md](AGENT/CODE_HYGIENE.md). No hacky workarounds or silently disabled features.
- **Easy-to-locate assets & point-and-click setup:** GUI apps that depend on external data—such as game data, discs/ISOs, soundfonts, sample libraries, plugins, firmware, or dictionaries—must keep packaged assets easy to locate and provide a graphical point-and-click setup/import flow (e.g. picking an ISO, archive, folder, or disc and extracting into the app's own packaged data folder). Never require users to open a terminal or manually copy files into hidden paths.
- **Verified test record:** `docs/test-record.txt` must honestly record what was tested and what works on Kanso OS.

## One folder per app

An app lives in exactly one folder, `<Category>/<app>/`. Everything the app
needs is in that folder or named in it with an exact version:

| Required | What it is |
|---|---|
| `README.md` | What the app is, its status, how to build it, how to test it, what does not work. Use the template below. |
| Licence | The app's own licence file (`COPYING`, `LICENSE`, ...), and a line in [THIRD_PARTY.md](THIRD_PARTY.md). |
| Source | In the folder, or a `.recipe` with the source address and its SHA-256. |
| Build files | One entry point: `CMakeLists.txt` (native apps), or a `.recipe` plus `kanso.build` (ports), or `build.sh`. |
| Patches | `patches/`, one file per change, each starting with a few lines on what it changes and why. |
| Package metadata | Name, version, store category, summary and dependencies, in the recipe, `kanso.build` or CMake package call. |

Code several apps use goes in `System-Libraries/<group>/` (Qt, X11, ...), once.
It is never copied into each app.

## Builds

- The compiler is the Kanso SDK's: buildroot GCC 13.2. The SDK also has clang,
  for projects that cannot be built with GCC. See
  [App-Store-Scripts-Tools-Packager/README.md](App-Store-Scripts-Tools-Packager/README.md).
- A package ships no libstdc++ or libgcc_s of its own. The base system has
  them. libgomp is the shared package in `System-Libraries/system/`.
- Every check in [App-Store-Scripts-Tools-Packager/README.md](App-Store-Scripts-Tools-Packager/README.md) exits 0 before the
  package is signed.
- Paths come from settings (`KANSO_APP_STORE_DIR`, `KANSO_OS_DIR`,
  `KANSO_BR_OUT`, `PREFIX`), never from one machine: no `/home/<name>`,
  `/users/<name>`, `/data/sandboxes` or `/tmp` paths in build files.
- A build script that only exists on someone's machine does not exist.
  Commit it to the app's folder the day it first works.

## What stays out of git

- Built packages (`.kpac`), build output, and caches.
- Source archives. The recipe names them by address and checksum. For GPL
  source we change, the trimmed source is published as a release file or
  the package's source archive.
- Secrets: keys, tokens, API logins and OAuth data.

## Status is stated, not guessed

- **Store apps** build, pack, pass the checks, and open on a Kanso machine.
- **`Unfinished/`** holds apps with real Kanso work that do not ship yet. Their
  README says exactly what fails and where.
- **Dead apps are deleted.** An app nobody builds, ships or works on does not
  stay "for later". Git history keeps it.

## README template

Copy this into the app's `README.md` and fill in every heading.

```markdown
# <App name>

<One sentence: what it does.>

- Upstream: <project address>, version <x.y.z> (or "native Kanso app")
- Licence: <licence>, file <COPYING>
- Store category: <Category>; Deskbar section: <section>
- Status: works | works with gaps | does not build

## Build

<The exact commands, from a fresh checkout.>

## Dependencies

<Store packages and base system libraries it needs, with versions.>

## Test

<How to check it works: what to open, what should appear.>

## What does not work

<Known problems, plainly. "Nothing known" is an answer.>

## Notes

<Patches and why, anything unusual about the build.>
```

## Apps from other repositories

Public, private and commercial repositories are welcome in the store. A
package from another repository meets the same rules for its package: a
README, a licence, dependencies, metadata, the compiler rule and the package
checks. A commercial app may keep its source private.
