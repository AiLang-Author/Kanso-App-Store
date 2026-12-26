# Lane plan: a browser on the Ozone module

The native side is `libkanso_ozone.so` in this directory. It is not part of
the OS image and it does not change app_server. Iceweasel does not call it.
Chromium, Electron, and VS Code are not in this checkout. Nothing is pushed.

A browser becomes useful when a Chromium built for the SSE2 floor runs an
Ozone platform that calls this module. Lanes 1–3 are that platform's native
half. Lanes 4–6 are the browser tree, which is not here.

## Lane 1: first software frame

`KansoOzoneShowSoftwareFrame` is the call order the platform uses for the
first paint:

1. `kanso_ozone_initialize`
2. `kanso_ozone_screen`
3. `kanso_ozone_window_create`
4. `kanso_ozone_window_show(window, 1)`
5. pack the dirty rectangle and `kanso_ozone_window_present`

The test drives that order through function pointers. It does not open a
window and it does not start app_server.

## Lane 2: dirty rectangle

Chromium's software canvas presents a damaged rectangle, not the whole
window. `KansoOzonePackFrame` copies that rectangle into a tightly packed
BGRA buffer. The clip matches `OzoneWindow::Present`: a non-positive size
means the whole frame, an origin outside the frame is `-EINVAL`, and a
width past the edge is clipped.

## Lane 3: events the platform can apply

`KansoOzoneTranslate` copies one pipe event into the fields a platform
event source needs. Mouse `detail` is the button that changed. Modifier
bits are the Haiku set (`B_SHIFT_KEY` 0x1, `B_COMMAND_KEY` 0x2,
`B_CONTROL_KEY` 0x4, `B_OPTION_KEY` 0x40).

`KansoOzoneStateFromEvent` does not treat a title-bar zoom as maximize.
That button posts `KANSO_OZONE_EVENT_ZOOM` and leaves `get_state` at
NORMAL. Minimize with detail 1 is MINIMIZED. An unminimize does not guess
the restored mode; the platform calls `get_state`.

## Browser shell

`kanso_ozone_browser` is the program that runs on this module today. It
opens one window through the lane 1 sequence, fetches http and https with
libcurl, and paints the page with the public kit. Events go through lane 3.
It does not modify app_server. Close the window to exit.

Chromium 120's official source tarball is 3.3 GB. This machine has no
`gn`, 16 GB of RAM, and Chromium 120's build turns on SSE3. That binary
is not the SSE2 floor this module is built for, so the Chromium subclass
and lanes 5–6 stay put.

## Lane 4: platform window list

`KansoOzoneClient` tracks up to eight windows. Bounds and zoom update the
size. Zoom does not change the state. Minimize with detail 1 sets
MINIMIZED. Close marks the window dead.

`KansoOzoneReadHtml` is the page reader. A script or style element is
omitted even when the opening tag has attributes, and a `<` inside the
script does not end it. Links keep their href and label. The browser
paints those links and follows a click. Widevine stays on the Firefox
build. The Chromium subclass is still blocked.

Needs a Chromium tree for the subclass. The platform is a thin forwarder:

- `OzonePlatform::InitializeUI` calls the lane 1 sequence
- `PlatformEventSource` waits on the event fd and calls lane 3
- `SurfaceOzoneCanvas::PresentCanvas` calls lane 2, then present
- `PlatformScreen` reads `struct kanso_ozone_screen`
- `PlatformWindow` forwards bounds, state, cursor, capture, and title

No file in this lane includes a Chromium header until that tree exists.
The surface is the software canvas. This module has no GL surface.

## Lane 5: build Chromium on the SSE2 floor (blocked)

Depends on lane 4. This machine has SSE2 only. An upstream Chrome binary
will not load the module. The build stays on `-march=x86-64`. Do not
start it in the OS tree, and do not push.

## Lane 6: Electron and VS Code (blocked)

Depends on lane 5. Those apps ship their own Chromium and have to be
rebuilt with the same platform.

## Stays refused

`kanso_ozone_read_framebuffer`, `kanso_ozone_inject_input`,
`kanso_ozone_clipboard_put`, and `kanso_ozone_start_drag` return `-EPERM`.
Copy and a browser-started drag stay unavailable. Widevine is the jail fd
work, not this module.
