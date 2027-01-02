# BScreen

- Header: `<Screen.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BScreen` leaves
out. Both calls return `B_ERROR` when `fScreen` is `NULL`. The private
screen talks to the app server. The KMS and framebuffer backends reject
the request.

## Methods

### GetBrightness

```cpp
status_t GetBrightness(float* brightness);
```

If `fScreen` is `NULL`, returns `B_ERROR` and does not write
`brightness`. Otherwise returns `BPrivateScreen::GetBrightness`. A
`NULL` `brightness` there returns `B_BAD_VALUE`. Otherwise it sends
`AS_SCREEN_GET_BRIGHTNESS` with the screen id. `status` is declared and
not initialized. `FlushWithReply` writes that code only after `Flush`
succeeds; on failure it returns the flush error and leaves the code
unchanged, and this function then returns the uninitialized `status`.
`*brightness` is read from the reply only when the flush and the code
are both `B_OK`.

The server reads the screen id and does not pass it on. It calls
`HWInterface()->GetBrightness`. `LinuxKMSHWInterface` and
`LinuxFBHWInterface` return `B_NOT_SUPPORTED` and do not write the
float. `BitmapHWInterface` returns `B_UNSUPPORTED` and does not write
the float. The reply then is not `B_OK`, so the client does not write
`*brightness`.

Source: `src/kanso/kits/interface/Screen.cpp:337`, `src/kanso/kits/interface/PrivateScreen.cpp:664`, `src/kanso/servers/app_server/ServerApp.cpp:3434`, `src/kanso/servers/app_server/LinuxKMSHWInterface.cpp:528`, `src/kanso/servers/app_server/LinuxFBHWInterface.cpp:460`, `src/kanso/servers/app_server/drawing/BitmapHWInterface.cpp:177`

### SetBrightness

```cpp
status_t SetBrightness(float brightness);
```

If `fScreen` is `NULL`, returns `B_ERROR`. Otherwise returns
`BPrivateScreen::SetBrightness`, which sends `AS_SCREEN_SET_BRIGHTNESS`
with the screen id and the float. `status` starts as `B_ERROR`. The
return value of `FlushWithReply` is ignored, so a failed flush stays
`B_ERROR` rather than the link error. A flush that succeeds returns the
server's code.

The server calls `Desktop::SetBrightness(id, brightness)`, which calls
`HWInterface()->SetBrightness(brightness)` and ignores `id` until that
returns `B_OK`. On `B_OK` it reads the brightness back, stores it on
workspace 0's screen configuration for `id`, and
`StoreWorkspaceConfiguration(0)`. The KMS and framebuffer backends
return `B_NOT_SUPPORTED`. `BitmapHWInterface` returns `B_UNSUPPORTED`.
Those paths do not store a brightness.

Source: `src/kanso/kits/interface/Screen.cpp:346`, `src/kanso/kits/interface/PrivateScreen.cpp:682`, `src/kanso/servers/app_server/ServerApp.cpp:3420`, `src/kanso/servers/app_server/Desktop.cpp:1072`, `src/kanso/servers/app_server/LinuxKMSHWInterface.cpp:520`, `src/kanso/servers/app_server/LinuxFBHWInterface.cpp:452`, `src/kanso/servers/app_server/drawing/BitmapHWInterface.cpp:170`
