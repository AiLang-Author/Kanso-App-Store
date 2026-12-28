# Chromium (incomplete, needs attention)

The Chromium browser built against the Kanso root, with a Kanso Ozone
display module.

- Upstream: https://www.chromium.org/, revision in `REVISION`
  (04f0d865173792778c5bdf43cad9c723d056f918)
- Licence: Chromium is BSD 3-Clause (`LICENSE` in the Chromium source).
  The patches and `kanso-ozone/` are MIT, like the rest of this repository.
- Store category: none until it is finished
- Status: runs in a native window, started by hand with the flags under Test.
  Not packaged.

## What is here

| Path | What it is |
|---|---|
| `REVISION` | The Chromium commit the patch applies to |
| `kanso-args.gn` | The `gn` arguments of the Kanso build (`out/Kanso/args.gn`) |
| `patches/kanso-chrome.patch` | Every Kanso change to the Chromium tree; its header says what each part does |
| `ozone-platform/` | The Chromium half of the Kanso Ozone platform. Goes in `src/ui/ozone/platform/kanso/` |
| `sdk-view.py` | Runs a command with the unpacked kanso-sdk laid over `/usr` |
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

### Continue from the saved build

Do not start again. The tree of that run, objects included, is the archive
`chromium-04f0d865-20261226` (13 GB packed, 37 GB unpacked). On 2026-12-28 the
window platform was added to it with 34 build steps, in under a minute.

1. Unpack it at `/`, so it lands in `/var/tmp/chromium`. Ninja's records hold
   absolute paths.
2. Kanso's `tar` does not restore folder dates, and ninja checks some of them:
   `find src -type d -newermt <unpack day> -exec touch -d "2026-12-24 12:00" {} +`
3. `kpac extract --dest /var/tmp/chromium/sdkroot kanso-sdk-<version>.kpac`,
   then date every file in it before 2026-12-24. Newer headers rebuild
   everything.
4. In `sdkroot/usr/lib/gcc/x86_64-buildroot-linux-gnu`, link `12.3.0` to
   `13.2.0`, and keep `12.3.0` in this tree's `args.gn`. It is only the name
   the saved build used, the files are GCC 13.2. Changing the name relinks the
   code generators and causes about 12,600 compiles.
5. Copy `ozone-platform/*` and `kanso-ozone/kanso_ozone.h` to
   `src/ui/ozone/platform/kanso/`, and add the last block of `kanso-args.gn`
   to `args.gn`.
6. As root, through `sdk-view.py /var/tmp/chromium/sdkroot`: `gn gen out/Kanso`,
   then `ninja.kanso -C out/Kanso -n chrome`. Read the step count before
   building without `-n`.

The Ozone module builds on its own:
`cmake -S kanso-ozone -B build -DKANSO_OS_DIR=<Kanso OS checkout>`.

## Dependencies

The Kanso root itself (`use_sysroot = false`), Chromium's bundled clang,
and the Kanso gcc directory for `crtbeginS.o` and libgcc.

## Test

2026-12-28, R4.1 in QEMU, as the signed-in user, with `libkanso_ozone.so` on
the library path:

`chrome --in-process-gpu --disable-gpu --no-sandbox`

A window opened, example.com and Wikipedia loaded, and the address bar took a
mouse click, typed text and Enter. Cursor changes and window moves worked.
Not tested: menus, dialogs, scrolling, resize, maximize, full screen, several
windows, closing, sound, video, a real PC.

`--in-process-gpu` is required. The window belongs to the browser process, and
a separate GPU process cannot draw in it.

## What does not work

- **Compiled by Chromium's clang.** `kpac-sign.sh` refuses any ELF that the
  Kanso GCC did not build, so this cannot be signed yet.
- **Runs with `--no-sandbox`.** The sandbox has not been tried on Kanso.
- **No GPU drawing.** Frames are drawn in software.
- **No system clipboard.** Copy and paste stay inside Chromium.
- **No input method text.** Composed text is dropped.
- **No sound.** `headless.gn` turns ALSA off.
- Some scripts have no font and show as boxes.
- **No NSS, no D-Bus.** The link uses stubs; real NSS comes after chrome
  links.
- No package, no launcher, no menu entry.
- `kanso-ozone/` refuses screen reading, input injection, clipboard writes
  and browser-started drags (`-EPERM`) on purpose.
- Widevine stays on Iceweasel.
