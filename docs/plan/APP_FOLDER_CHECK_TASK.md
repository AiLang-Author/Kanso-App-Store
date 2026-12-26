# Task: the app folder check

Enforce [APP_POLICY.md](../../APP_POLICY.md) with a tool, so no store app is a
stubbed-out demo, a half-built port or a folder nobody can build. The owner,
2026-12-25: "nothing is more infuriating than spending hours downloading and
fixing someone else's half baked port to find it is basically a stubbed out
broken demo ... app quality determines user interaction." Some developers will
find this strict. That is intended.

## What to build

`App-Store-Scripts-Tools-Packager/app-folder-check.py`, a new script. `kpac-layout-check.py` checks
the inside of a built `.kpac`; leave it as it is. This one checks the source
folder `<Category>/<app>/`.

```
python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py <Category>/<app> [...]
python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py --all [--report docs/plan/APP_FOLDER_REPORT.md]
```

Output is one line per finding, `FAIL <folder> <rule> <file>:<line> <reason>`,
then `PASS <folder>` or `FAIL <folder> (<n> findings)`. Exit 0 only when every
folder passes. It reports; it never edits a folder.

Code rules: Python 3 standard library only, run with `python3 -I`, one
function per check, under 2000 lines (split into a module beside it if
needed). Tests in `App-Store-Scripts-Tools-Packager/tests/` with small fixture folders: one that
passes, and one that fails each rule.

## Rules

### A. The folder is complete

1. `README.md` exists and has every heading of the template in
   APP_POLICY.md. No heading is empty, and none holds template text (`<...>`),
   `TODO`, `TBD` or `?`.
2. `Status:` is exactly `works`, `works with gaps` or `does not build`. A
   folder outside `Unfinished/` is `works` or `works with gaps`. `works with
   gaps` needs a non-empty "What does not work" section. `does not build`
   belongs only in `Unfinished/`.
3. A licence file is in the folder, and the app has a line in
   `THIRD_PARTY.md`.
4. Exactly one build entry point: `CMakeLists.txt`, or a `.recipe` with
   `kanso.build`, or `build.sh`.
5. A `.recipe` has `SOURCE_URI`, a 64-hex `CHECKSUM_SHA256`, `LICENSE` and
   `SUMMARY`, and its name and version match its file name.
6. Patches are in `patches/`, and each starts with at least two comment
   lines saying what it changes and why.
7. The package metadata names its store category, and it matches the
   folder's category.
8. The dependencies in the metadata are also listed in the README.

### B. Nothing is tied to one machine

9. No build file (CMake, Makefile, `*.sh`, `kanso.build`, `.recipe`) names
   `/home/`, `/users/`, `/data/`, `/tmp/`, `/var/tmp/`, `/dev/shm/`, a
   `sandboxes` path, or `/opt/kanso-gcc-*`. Paths come from settings
   (`KANSO_APP_STORE_DIR`, `KANSO_OS_DIR`, `KANSO_BR_OUT`, `PREFIX`).
10. No compiler other than the SDK's: no `clang`, `/usr/bin/c++`,
    `/usr/bin/gcc`, `gcc-12`, `gcc-14` in build files. The owner may allow a
    named exception (Chromium); keep exceptions in one list in the script,
    each with the owner's reason.

### C. Nothing in git that should not be

11. No `.kpac`, no build output (`build/`, `obj/`, `*.o`, `*.so` built here),
    no source archives (`*.tar.*`, `*.zip`, `*.7z`), and no file over 5 MB
    unless it is listed in one allow-list with a reason.
12. No secrets: `*.pem`, `*.key`, `.env`, `id_*`, and text matching API-key
    or token patterns.

### D. It is not a stub

These catch the half-baked port. They look at Kanso's own code: a native
app's sources, and the added lines (`+`) of a port's patches. Upstream source
that a recipe downloads is not scanned.

13. Stub markers: `not implemented`, `unimplemented`, `stub`, `KANSO-TODO`,
    `FIXME`, `XXX`, `TODO`. Each one is a finding unless the README's "What
    does not work" names it, by file or by feature.
14. Do-nothing functions: a function whose whole body is `return B_OK;`,
    `return 0;`, `return true;`, `return B_ERROR;` or
    `return B_NOT_SUPPORTED;`, or is empty, where the function name says it
    does work (Open, Save, Load, Play, Record, Print, Export, Import, Connect,
    Send, Sync, Apply, Install, Delete, and the like). Accessors and
    callbacks Haiku requires to exist are left out.
15. Dead controls (native apps): every message code used by a `BMenuItem`,
    `BButton`, `BCheckBox` or `BMessenger` send appears as a `case` in some
    `MessageReceived`, or is a system code (`B_QUIT_REQUESTED`, `B_ABOUT_REQUESTED`, ...).
    A menu item that does nothing is a finding.
16. Switched-off features: `#if 0` added by Kanso code or patches, CMake
    options forced `OFF`, and configure flags `--disable-*` / `-D*=OFF`. Each
    one is named in "What does not work", or listed as a deliberate
    exclusion in the README's Notes.
17. Silent fallbacks: `#ifdef __KANSO__` or `#ifdef __HAIKU__` kept with two
    code paths in Kanso's own code (Kanso OS CLAUDE.md: keep one path).

### E. It was seen working

18. A folder outside `Unfinished/` has a test record, `docs/test-record.txt`
    in its folder: date, App Store commit, package version, the machine or VM,
    and the result, from `scripts/kanso-app-smoke.sh` (GUI: `OK` with the
    screenshot path) or `--version` output (command-line). The package
    version in the record matches the metadata. A record older than the
    current version is a finding.

## Where it runs

A failure is a warning, not a stop (the owner, 2026-12-25).

- `App-Store-Scripts-Tools-Packager/kpac-port.sh` runs it on the folder before building, and warns on
  a failure.
- `App-Store-Scripts-Tools-Packager/kpac-sign.sh` runs it on each package's folder and warns on a
  failure. Each package records its App Store folder and commit at pack time
  (new metadata fields `origin_folder` and `origin_commit`), so signing can
  check the exact folder that was built. The Kanso OS native pack targets
  (`kpac-<name>`) write the same fields.
- `--all` writes `docs/plan/APP_FOLDER_REPORT.md`: one line per folder, pass
  or fail and the count of findings by rule.

## Order

1. Write the script and its tests. All tests pass.
2. Run `--all` on the reorg tree and commit the report. Expect most folders to
   fail at first. That is the purpose: the report is the work list.
3. Wire it into `kpac-port.sh` and `kpac-sign.sh`, and add the two metadata
   fields.
4. Report to the owner: counts per rule, the ten worst folders, and which
   rules (if any) give false findings, with examples. Don't loosen a rule to
   make apps pass; change a rule only with the owner's OK.

Fixing the apps is separate work, done from the report. Don't fix apps in
this task.

## Rules for the work

- Work in `~/kanso-wt/app-store` on `reorg`, as the reorg does. Commit as
  Ailang-author, named files only. Don't push; cut-over carries it.
- Don't sign or publish packages, and don't touch `~/kanso-keys`.
