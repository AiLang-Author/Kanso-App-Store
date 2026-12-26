# Wine, bottles, Proton, Steam: lanes

The goal is Steam on Kanso. The road is Wine with the native Kanso window driver, then DXVK and vkd3d-proton on Vulkan, then a Proton-equivalent stack, then the Windows Steam client inside a bottle. Every piece is a recipe in this tree and a `.kpac` in the store.

## Where things stand (2026-12-19)

| Piece | State |
|---|---|
| `Development-Engineering/wine/wine-11.0.recipe` | The package to build. Its patchset adds `dlls/winekanso.drv`: a borderless BWindow and a BView that copy Wine's bitmap, key input from the Haiku key code, mouse, close through a pipe so the kit thread never calls Wine, and the jail drive layout (prefix `/root/prefix`, C: inside it, Documents/Desktop/Downloads as D:/E:/F:, Shared as S:, no Z:). Syntax-checked only. **Never linked, never run.** Win64 only. |
| `wine-11.8.recipe` | Wayland driver. Not built. Retire it once 11.0 runs. |
| `wine-7.1.recipe` | The old HaikuPorts recipe. Retire it with 11.8. |
| `boxedwine` | A separate emulator. Not on this road. |
| X11 shim (`kanso_x11`, `x11chrome`, PC Grok, uncommitted in the OS tree) | In-process Xlib of about 30 calls. Each X toplevel is a BWindow. Built for Ardour and plugin editors. Not on Wine's road, see "Why winekanso.drv". |
| Kanso OS SDK 2026.4 | gcc/g++ 12.3, cmake, ninja, make, flex, bison, pkg-config, rust. Headers for freetype, fontconfig, alsa, pipewire, EGL, drm. |
| Image | Mesa with radeonsi/iris/crocus/nouveau/virgl/swrast GL and EGL, GBM, alsa-lib, PipeWire. No Vulkan. No gnutls. No SDL2. |
| Test PC | AMD Hawaii GPU (0x1002:0x67b1, R9 290/390 class) on amdgpu. RADV supports it, so DXVK and vkd3d-proton are in reach. 6 cores, 16 GB, 206 GB free. Kernel 6.6.18. |

## Why winekanso.drv, not winex11 on the shim

winex11.drv needs XRender, XInput2, XRandR, XComposite, XShm, XKB, XIM, GLX, and Xlib Vulkan surfaces. Feeding it is writing an X server. The shim is in-process Xlib for one GTK program and its plugin windows; it grows on its own lane for Linux programs. Wine owns its window driver interface, and winekanso.drv implements it straight onto app_server. That is the shortest path and keeps app_server owning the glass.

## Build hosts

- **Wine and everything after it build natively on the PC**, under `/data/build/<port>`, at `nice -n 19`. The SDK wrappers cap jobs at one per 1.5 GiB. PC Grok is porting Ardour there; leave its sandbox and uncommitted tree alone.
- **The SDK additions (lane 0) cross-build on the dev host** with `~/kanso-sdk-work/build-sdk.sh`'s method (buildroot cross compiler, buildroot-pinned versions). The dev host has about 15 GB free: build, pack, delete the work tree.
- **The QEMU guest** is the jail and store test bench, with lavapipe for Vulkan smoke tests. It is too small to build Wine.

## Security rules for every lane

- Wine runs under `kanso-jaild` like Iceweasel. A bottle sees its prefix and the folders the user mapped as drives. Nothing else.
- Each extra reach is a declared, visible grant in the package and the bottle: `net yes`, `gpu yes` (`/dev/dri/renderD*` only, never `card*`), `gamepad yes` (the event nodes of game controllers only, never keyboards or pointers). The App Store shows them. Nothing is granted to make a program start.
- No setuid, no file capabilities, no container manager, no bubblewrap, no Steam Linux Runtime container.
- If a jail rule blocks Wine (low mmap, signals, `futex_waitv`, `prctl(PR_SET_SYSCALL_USER_DISPATCH)`), stop and report the exact syscall. The owner decides the rule.

## Lanes

Dependencies: 0 → 1 → (3, 4, 5) → 6 → 7 → 8. Lane 2 runs beside lane 1. Lane 9 runs on its own.

### Lane 0. SDK 2026.5: the tools Wine needs

Wine builds its Windows DLLs as PE files, which needs a Windows cross compiler. DXVK and vkd3d-proton need meson and glslang. None of these are in 2026.4.

Add to the SDK, built the 2026.4 way, versions pinned:
1. mingw-w64 cross toolchains for `x86_64-w64-mingw32` and `i686-w64-mingw32`: binutils, gcc 13.2 (C, C++), mingw-w64 headers, CRT, and winpthreads. Running on Kanso, producing PE.
2. autoconf, automake, libtool (the patchset edits `configure.ac`).
3. perl (autotools and Wine's build scripts).
4. meson (pure Python; the image has python3) and glslang (`glslangValidator`).
5. Headers and pkg-config files for vulkan (headers + loader), gnutls, SDL2. These come from lane 2's image packages.

Ship it as release `2026.5` with its sources archive. Prepare it, then ask the owner before publishing.

**Done when:** on the PC, `x86_64-w64-mingw32-gcc` and `i686-w64-mingw32-gcc` build a hello world that runs under the lane 1 Wine; `autoreconf --version`, `perl -v`, `meson --version`, `glslangValidator --version` all answer.

### Lane 1. Wine 11.0 links, runs, and lives in the jail

1. On the PC, build `wine-11.0.recipe` by hand in `/data/build/wine`: apply the patchset to the 11.0 tag, build `kanso_view` with the SDK g++, `autoreconf -i`, configure `--enable-archs=x86_64 --disable-tests --without-x --without-wayland`, make.
2. Fix what fails to link. Fix it in the patchset and the recipe, not on the PC.
3. Run unjailed first as the admin account: `wineboot -i`, `winecfg`, `notepad`, `winemine`, `regedit`. Windows appear as Kanso windows with app_server chrome; typing, mouse, resize, close all work.
4. Run in the jail with the drive layout. Report every jail denial (see security rules).
5. Write `kpac-port.sh` output for it (`kind runtime`, no Deskbar entry, source tarball alongside). Do not sign.

**Done when:** notepad saves a file to Documents (D:), it shows up in Tracker under the user's Documents, and a second account cannot see it.

### Lane 2. Vulkan and the libraries in the image (OS tree)

In the Kanso OS defconfig:
1. `BR2_PACKAGE_MESA3D_VULKAN_DRIVER_AMD` (RADV, the PC) and `BR2_PACKAGE_MESA3D_VULKAN_DRIVER_SWRAST` (lavapipe, QEMU).
2. `vulkan-loader`, `vulkan-headers`, `vulkan-tools` (vulkaninfo, vkcube).
3. `gnutls` (Wine's TLS, and Steam needs it), `sdl2` (controllers; built without udev, it scans `/dev/input` itself).
4. jaild: the `gpu` grant exposes `/dev/dri/renderD*` and nothing else.

**Done when:** `vulkaninfo --summary` on the PC lists the AMD Radeon R9 200/300 Series (RADV HAWAII) and lavapipe; in QEMU lists lavapipe; a jailed program with `gpu yes` opens the render node and one without it cannot. Report image size before and after.

### Lane 3. Graphics inside Wine

1. **GDI**: done by the bitmap copy. Measure the frame cost for a 1920x1080 window.
2. **Vulkan**: winekanso.drv implements Wine 11's vulkan driver hooks. First cut: render offscreen and copy the image into the BView's BBitmap per present. Second cut, in the OS tree: app_server imports a client dma-buf so presents are zero-copy. The second cut is its own brief.
3. **OpenGL (WGL)**: EGL surfaceless or pbuffer on the render node, copied into the BView the same way.
4. **DXVK** (D3D9/10/11 → Vulkan) and **vkd3d-proton** (D3D12 → Vulkan) as recipes in this tree, built with meson and the mingw cross files from lane 0.
5. Fullscreen: a game asking for a mode gets the desktop mode and Wine scales. No real mode switch.

**Done when:** vkcube.exe and a D3D11 demo run through DXVK on the PC at the monitor's refresh rate in a window and fullscreen.

### Lane 4. Sound and input

1. Sound: winealsa.drv onto the same output Mail Hound and MediaPlayer reach. First, find out which path the image uses (ALSA PipeWire plugin, or the Kanso mixer) and use that one. No second mixer.
2. Mouse for games: ClipCursor, pointer warp, relative motion, hidden cursor. Use the kit's existing calls (`set_mouse_position`, event masks, `B_LOCK_WINDOW_FOCUS`). Name any app_server gap; it gets its own OS-tree brief.
3. Controllers: winebus.sys through SDL2, behind `gamepad yes`. Check input_server does not grab game controllers.
4. IME and dead keys go through the key path the patchset already has.

**Done when:** a Windows game plays sound in sync, mouse-look works without the cursor leaving the window, and an Xbox-style controller works in it.

### Lane 5. 32-bit programs and sync

1. WoW64: configure `--enable-archs=i386,x86_64`. Wine's new WoW64 mode runs 32-bit Windows programs with no 32-bit Linux libraries. Most older Steam games are 32-bit.
2. Sync: kernel 6.6.18 has `futex_waitv`, so Proton's fsync works now. Upstream Wine's ntsync needs kernel 6.14 and `CONFIG_NTSYNC`. A kernel bump is a base-system change: measure, then ask the owner.

**Done when:** a 32-bit Windows program runs in the same prefix as a 64-bit one, and a sync-heavy game's frame time is measured before and after fsync.

### Lane 6. Bottles: the launcher app

A native Kanso app (BWindow, the kits, per `AGENT/UI_STANDARDS.md`). Working name **Cellar**; the owner picks the final name. Do not call it Bottles, that is another project.

- A bottle is one Wine prefix under the user's own folder, with its runner (Wine 11, or the lane 7 stack), its drive mappings, and its grants (`net`, `gpu`, `gamepad`), all shown and editable.
- Run an installer `.exe`, list the programs installed in a bottle, add one to Deskbar.
- Double-clicking an `.exe` in Tracker offers "Run in bottle…".
- Packaged as a `.kpac`, in the store, depending on the runners.

**Done when:** a user installs a Windows program from its installer, it appears in Deskbar, and it starts from there jailed with only the grants that bottle shows.

### Lane 7. A Proton-equivalent runner

Valve's Proton build needs Docker and the Steam Runtime SDK. That does not run here and is not wanted. Build the parts instead:
1. Valve's Wine fork (the current `proton_*` branch of ValveSoftware/wine) with winekanso.drv carried over from the 11.0 patchset. Rebase the driver, do not fork it twice.
2. DXVK and vkd3d-proton from lane 3 (Valve's tags).
3. The environment the `proton` script sets up (fsync, DXVK/vkd3d DLL overrides, the prefix template), done by Cellar, not by the Python script.
4. Leave out what needs the Steam Runtime: pressure-vessel, the container, anti-cheat runtimes. Media Foundation through gstreamer is a later item.

**Done when:** Cellar offers the runner, and the lane 3 D3D11 demo plus one real D3D12 game run on it.

### Lane 8. Steam

1. **The Windows Steam client in a Cellar bottle**, on the lane 7 runner, with `net yes` and `gpu yes`. Its web UI is Chromium (steamwebhelper); if GPU compositing breaks, run it with GPU compositing off first and fix it after. Log in, install a free game, play it.
2. **The native Linux Steam client is a separate, later road.** It needs a 32-bit Linux userland, a real X server, and the Steam Linux Runtime container. None of that fits the jail rules today. It waits on lane 9 and an owner decision.

**Done when:** Steam logs in, downloads a game into the bottle, and the game runs through DXVK with sound and controller.

### Lane 9. The X11 shim (PC Grok, OS tree)

Stays where it is. It serves Linux GTK/X11 programs and Ardour plugin editors. It is the start of any future native-Linux-Steam road, not part of Wine's. Commit it to the OS tree when Ardour is ready.

## Order and handoff

1. Lane 0 and lane 2 start now, in parallel (dev host and OS tree).
2. Lane 1 starts as soon as the mingw toolchain exists. Before that, step 1 of lane 1 can already find the link errors in `kanso_view` and the Unix side.
3. Grok stops after each lane, reports what passed, and hands the package to the owner for `kpac sign`. Grok never touches the key.
4. When Wine 11.0 runs, retire `wine-7.1.recipe` and `wine-11.8.recipe` in one commit.
