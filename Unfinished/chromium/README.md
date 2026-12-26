# Chromium (incomplete, needs attention)

The Chromium browser built against the Kanso root, with a Kanso Ozone
display module.

- Upstream: https://www.chromium.org/, revision in `REVISION`
  (04f0d865173792778c5bdf43cad9c723d056f918)
- Licence: Chromium is BSD 3-Clause (`LICENSE` in the Chromium source).
  The patches and `kanso-ozone/` are MIT, like the rest of this repository.
- Store category: none until it is finished
- Status: links and starts headless. No window yet.

## What is here

| Path | What it is |
|---|---|
| `REVISION` | The Chromium commit the patch applies to |
| `kanso-args.gn` | The `gn` arguments of the Kanso build (`out/Kanso/args.gn`) |
| `patches/kanso-chrome.patch` | Every Kanso change to the Chromium tree; its header says what each part does |
| `kanso-ozone/` | `libkanso_ozone.so`, the native half of a Kanso Ozone platform, with its tests and `PLAN.md` |

These came from the Kanso-Ports repository (`www-client/chromium` and
`dev-libs/kanso_ozone`, last commit 194eda713, 2026-12-26).

## Build

The first full build ran on the Kanso PC from 2026-12-24 to 2026-12-26:
8,579 steps, ending `LINK ./chrome`, exit 0 (2026-12-26 07:07 UTC). It took
about 20 hours on that machine.

1. Fetch Chromium with depot_tools at `REVISION` into
   `/var/tmp/chromium/src` (`fetch --nohooks chromium`, then
   `gclient sync --revision src@<REVISION>`).
2. `git apply patches/kanso-chrome.patch` in `src`.
3. Make `/var/tmp/chromium/kanso-link`: unversioned `libfoo.so` links for
   the Kanso libraries that ship only as `libfoo.so.N` (`libresolv.so.2`
   and the glibc stubs).
4. `gn gen out/Kanso`, with `kanso-args.gn` as `out/Kanso/args.gn`, then
   `autoninja -C out/Kanso chrome`.

The build output of that run, objects included, is meant to be attached
to a release of this repository, so a build can continue from it instead
of starting again. Unpack it at the same path, `/var/tmp/chromium/src/out/Kanso`:
ninja's records hold absolute paths.

The Ozone module builds on its own:
`cmake -S kanso-ozone -B build -DKANSO_OS_DIR=<Kanso OS checkout>`.

## Dependencies

The Kanso root itself (`use_sysroot = false`), Chromium's bundled clang,
and the Kanso gcc directory for `crtbeginS.o` and libgcc.

## Test

`chrome --headless` starts on Kanso after the shortcut-listener fix
(194eda713). No page load, window or input test has been recorded.

## What does not work

- **Built against GCC 12.** `kanso-args.gn` points `kanso_gcc_lib_dir` at
  `/usr/lib/gcc/x86_64-buildroot-linux-gnu/12.3.0`. Kanso is on GCC 13.2
  now, so the store's signing check refuses this build. Change the
  directory to `13.2.0` and relink before packing.
- **Headless only.** The Ozone platform subclass that calls
  `libkanso_ozone.so` is not written yet (`kanso-ozone/PLAN.md`, lane 4).
- **No NSS, no D-Bus.** The link uses stubs; real NSS comes after chrome
  links.
- No package, no launcher, no menu entry.
- `kanso-ozone/` refuses screen reading, input injection, clipboard writes
  and browser-started drags (`-EPERM`) on purpose.
- Widevine stays on Iceweasel.
