# Qt

The Qt 6 libraries every Qt app shares, and Kanso's window, style and icon plug-ins for Qt.

- Upstream: https://www.qt.io, version 6.10.3
- Licence: LGPL v3 or GPL v2/v3 (Qt), BSD, MIT and CC0 for the small libraries; Qt's texts come with its source
- Store category: System-Libraries
- Status: works with gaps

## Build

```sh
KANSO_QT_WORK=... KANSO_QT_EXTRA=... qt6/build-modules.sh   # qt6-svg, qt6-imageformats, bglstub
KPAC=/path/to/kpac ./build.sh              # every package below
KPAC=/path/to/kpac ./build.sh qt6-base     # one of them
```

`packages.json` lists the packages, their versions and where each file comes from. The packages install under `/usr/lib/kanso/lib/<package>/`, and apps name them in `requires`.

| Package | Version | What it is |
|---|---|---|
| `qt6-base` | 6.10.3.5 | Qt 6 base libraries |
| `qt6-svg` | 6.10.3 | Qt 6 SVG libraries |
| `qt6-imageformats` | 6.10.3 | Qt 6 image format plug-ins |
| `bglstub` | 1.0.0 | BGLView preload stub |
| `pcre2-16` | 10.42 | PCRE2 16-bit library |
| `double-conversion` | 3.3.0 | Binary to decimal conversion |
| `md4c` | 0.4.8 | Markdown parser |
| `libb2` | 0.98.1 | BLAKE2 hash library |

## Dependencies

`kanso_base >= 2026.4`. From the other groups: `brotli` (system), `dbus` (system), `harfbuzz` (text), `icu74` (text), `libglvnd` (x11), `libgomp` (system), `libx11-6` (x11).

## Test

KMyMoney or any other Qt app: it should open its window and draw text and icons.

## What does not work

**Not built from source yet:** `pcre2-16`, `double-conversion`, `md4c`, `libb2`. The packer copies them from the machine it runs on (Ubuntu 24.04), so they were not built with the SDK compiler. Each needs a recipe here before it can be signed for R4.

**OpenGL:** off unless a program asks for it with `KANSO_QT_OPENGL=1` in its environment, as FreeCAD's launcher does. Other programs are told that there is none, and draw without it. Each picture is copied from the graphics memory into the window, so this is for 3D views, not for video. `bglstub` is only for programs from before this.

**Small drawing gaps in the style**, from the original plug-ins (`qhaikustyle.cpp`): round option buttons have no bevel at the edge, because it came out wrong in LibreOffice (`drawPrimitive`). For windows inside another window, the width of the title tab is corrected by a fixed 10 pixels (`eventFilter`, `subControlRect`).

**Picture formats:** `qt6-imageformats` does not read TIFF, JPEG 2000 or MNG (`QT_FEATURE_tiff`, `QT_FEATURE_jasper`, `QT_FEATURE_mng`).

**Vulkan:** not built (`QT_FEATURE_vulkan`).

## Notes

Switched off on purpose: `QT_FEATURE_xcb` and `QT_FEATURE_xkbcommon`, because Kanso's own plug-in draws the windows and reads the keyboard, and `QT_FEATURE_system_webp`, because Qt's own copy of the WebP library is used. Qt's examples and tests are not built (`QT_BUILD_EXAMPLES`, `QT_BUILD_TESTS`).

`qt6/` is Kanso's own part: the platform plug-in `libqhaiku.so`, the style, the icon loader and `build-qtbase.sh`, which builds stock Qt 6.10.3. The other libraries here are what Qt needs.

`qt6-base` 6.10.3.4 is the published 6.10.3 with a rebuilt `libqhaiku.so`; `qt6/repack-plugin.sh` makes it from 6.10.3.3. The old plug-in answered a quit request itself when a program ran its own event loop, as LibreOffice does, and the program then never got another one (fixed in 6.10.3.1). It also filled the environment with pointers to freed memory, so `getenv()` and child processes got garbage (fixed in 6.10.3.2). It told programs that OpenGL works, and Telegram crashed in its first OpenGL call (fixed in 6.10.3.3).

New in 6.10.3.5: programs such as Telegram get their icon in the Deskbar's tray. It needs the system's `/usr/bin/qsystray`, which comes after Kanso OS 2026.4.9. Without that, programs are told that there is no tray, so they do not hide where nobody finds them.

New in 6.10.3.4:

- OpenGL for programs that ask for it. `qhaikuglcontext.cpp` draws into memory through EGL, with or without a graphics card.
- A window no longer handles waiting events while Qt creates it. Moving over a toolbar could delete a tooltip while it was made, and the program crashed.
- When a window was busy for a moment, what Qt drew was lost, and a new window could stay cut off at a small size. Now it is drawn again.
- A new window stays inside the free part of the screen, above the taskbar.
- The file window opens the home folder when the program asks for a folder that the user may not read. It crashed before.
- Quit has the key Ctrl+Q. Menus showed "Exit" as the key.

An app that uses private Qt functions (KMyMoney, Telegram) has to be tested again when `qt6-base` moves to another Qt version.
