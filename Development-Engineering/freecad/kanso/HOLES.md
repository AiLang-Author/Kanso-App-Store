# FreeCAD 1.1.4 on Kanso

The dev guest opened FreeCAD, created a sketch, and padded it. The
navigation cube and the sketch both drew. There is no automated pass
over the whole GUI. Do not treat this as a finished package. It is not
signed and it is not in the store.

The program is stock FreeCAD 1.1.4, commit 4fd3bf3. The tree on the
guest is `/usr/local/freecad` (about 329 MB). Qt 6.10.3 is
`/usr/local/qt6`. `launcher.c` is the guest launcher. `fcgl.c` is
`LD_PRELOAD`ed as `libfcgl.so`. There is no HaikuPorts recipe for this
build.

## What the guest showed

A QEMU screendump of Unnamed1 showed the Part Design window, the
navigation cube, a rectangle sketch, and a translucent Pad with its
length arrow. File → New stays up. An earlier build crashed there.

## Why the 3D view needs libfcgl

Kanso libGL rejects BGL option bit 0x400 (`BGL_SHARE_CONTEXT`). The
rejected set is mask `0x4c9` (index, accum, overlay, underlay, and
share). The constructor then stores no EGL context, and Coin crashes
in `cc_glglue_instance`. `fcgl.c` strips that mask.

Coin draws into its own framebuffer. The Haiku software present never
samples it, so the 3D pane stays black. Qt passes `rhiFlush` the list of
3D views in the window. `fcgl.c` reads each view's own framebuffer and
copies it into the backing store at that view's position, only where
the pixel has alpha 0. Qt marks the area of a 3D view with alpha 0.
Anything painted on top, such as the Start page or the task panel, has
alpha 255 and is left alone.

Do not pick the frame by watching GL calls. That version pasted an old
picture of the model over the Start page, which then took the clicks,
and the view looked frozen.

`libqhaiku` rewrites an unspecified `QSurfaceFormat` to OpenGL 2.1.
The real context is 4.5 compatibility, Mesa llvmpipe. The version
script exports the two Qt 6 `QSurfaceFormat` symbols. `QT_WIDGETS_RHI=0`
does not turn compositing off. Do not preload `libbglstub.so`. Do not
ship the Phenom `libbe.so`, `libkanso.so`, or a private `libGL`.

Rebuild the shim on the host, glibc 2.34 or older:

```
gcc -shared -fPIC -O2 -Wall -Werror -march=x86-64 -mtune=generic -msse2 \
  -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 \
  -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi \
  -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa \
  -Wl,--version-script=fcgl.map -o libfcgl.so fcgl.c -ldl
```

`-mno-sse3` must not be read as `-msse3`. Do not add `-mno-sse4a`.

## Left out of the build

FEM, CAM, MeshPart, BIM, OpenSCAD, the web module, and the developer
tests are off. The in-tree PySide build is off. PySide6 6.10.3 Core,
Gui, Widgets, UiTools, Network, Svg, and SvgWidgets are installed
beside FreeCAD so the workbenches import. `pivy` is missing. That logs
once and did not stop the sketch.

Libraries beside FreeCAD: OCCT 7.8.1, Coin 4.0.10 built with EGL and
without GLX, Python 3.11.8, Boost 1.83, Eigen 3.4.0. CAD libraries
are generic x86-64 with SSE2 only. Same `-mno-*` set as the shim.

## Not done

No script drives the menus, workbenches, or geometry commands. The
sketch and one Pad are the GUI evidence. The construction-plane grid
was not checked as its own picture. Packing, signing, and the store
are not done.
