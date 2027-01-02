# BVideoCapture

- Header: `<VideoCapture.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Opens a camera through the `media_camera` service and turns its frames into
`B_RGB32` bitmaps. Frames can be taken with `CurrentFrame()` or handed to a
hook on the reader thread. `AudioSource()` tries to name a PipeWire source
on the same USB device, for `BMediaRecorder`.

The service socket is the abstract address `kanso/system/service/media_camera`.
`LIST` returns one `DEV` line and its `MODE` lines per camera, then `END`.
`OPEN` is answered with `OK` and two file descriptors, or with `ERR` and
none. The shared ring is I420. This class converts it.

## Methods

### Constructor

```cpp
BVideoCapture(const char* name);
```

Stores `name` for the reader thread, at most 63 bytes plus a terminator.
A NULL `name` leaves the name empty, and `Start()` then calls the thread
`BVideoCapture`. Nothing is opened. `InitCheck()` is `B_OK`.

Source: `src/kanso/kits/media/VideoCapture.cpp:89`

### Destructor

```cpp
virtual ~BVideoCapture();
```

Calls `Close()`, which stops the reader and releases the camera.

Source: `src/kanso/kits/media/VideoCapture.cpp:113`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the status stored by the last `Open()`. It is `B_OK` after
construction and after a successful `Open()`. A failed `Open()` stores
`B_NAME_NOT_FOUND`, `B_ERROR`, `B_NOT_ALLOWED`, or `B_NO_MEMORY`. `Close()`
does not change it, so `B_OK` does not mean the camera is open. Use
`IsOpen()`.

Source: `src/kanso/kits/media/VideoCapture.cpp:120`

### ListSources

```cpp
static status_t ListSources(BObjectList<video_capture_info, true>& into);
```

Connects to `media_camera`, sends `LIST`, and appends one
`video_capture_info` per `DEV` line. It does not empty `into` first. The
list owns the objects. `id` is the device token (a V4L2 node name such as
`video0`). `name` is the rest of that line. `serial` is left empty. Each
following `MODE` line for that id adds a `video_capture_mode` with width,
height, frames per second, and a fourcc such as `MJPG` or `YUYV`. Parsing
stops at `END`.

Returns `B_NAME_NOT_FOUND` when the service socket cannot be opened,
`B_ERROR` when the request cannot be sent or the reply cannot be read, and
`B_OK` otherwise. A reply with no `DEV` lines still returns `B_OK`.

Source: `src/kanso/kits/media/VideoCapture.cpp:127`

### Open

```cpp
status_t Open(const char* deviceId, uint32 width, uint32 height, uint32 fps);
```

Closes an existing session, then sends `OPEN <deviceId> <width> <height>
<fps>`. No consumer pidfd is attached, so the service checks this process.
Width, height, or fps of 0 is a request for 1280, 720, or 30. The service
picks the closest advertised mode and prefers MJPEG over YUYV. The reply's
width, height, and fps are stored by `Format()`, with `pixelFormat` set to
`B_RGB32`. The negotiated size is what later frames use, not the numbers
passed in.

`deviceId` is not checked. It is one token: a space or a newline makes the
service answer `ERR bad request`.

Returns `B_NAME_NOT_FOUND` when the service is not there, `B_ERROR` when
the socket or the shared-memory map's `fstat` fails, and `B_NO_MEMORY` when
`mmap` fails. Any other refusal, including no grant, an unknown id, and a
bad reply, is `B_NOT_ALLOWED`. The `ERR` text is printed to stderr and is
not returned. On success the call also runs the audio-source search.

The `BBitmap` for frames is created and not checked. A bitmap that failed
inside its constructor is still treated as an open camera.

Source: `src/kanso/kits/media/VideoCapture.cpp:206`

### Close

```cpp
void Close();
```

Calls `Stop()`, unmaps the ring, closes the descriptors, and sends `CLOSE`
before closing the socket. The current bitmap is deleted and `Format()`
goes back to zeros. `AudioSource()` becomes NULL. It is safe when nothing
is open: `Stop()` returns at once and the rest is skipped.

Source: `src/kanso/kits/media/VideoCapture.cpp:292`

### IsOpen

```cpp
bool IsOpen() const;
```

Returns true when the service socket is still held, including after `Open()`
and before `Start()`.

Source: `src/kanso/kits/media/VideoCapture.cpp:324`

### Start

```cpp
status_t Start();
```

Spawns the reader thread at `B_DISPLAY_PRIORITY` and resumes it. The thread
name is the constructor's name, or `BVideoCapture`. Returns `B_NO_INIT` when
the camera is not open, `B_OK` when it is already running, and `B_ERROR`
when the thread cannot be spawned. The service is already filling the ring
after `Open()`; this only starts the local conversion.

Source: `src/kanso/kits/media/VideoCapture.cpp:331`

### Stop

```cpp
status_t Stop();
```

Clears the running flag and waits for the reader thread. The thread wakes
from its poll at least every 200 ms, finishes the current conversion and
hook, then exits. Returns `B_OK`, including when it was not running. It
does not close the camera.

Calling it from the frame hook waits for the thread that is running the
hook, so that call does not return.

Source: `src/kanso/kits/media/VideoCapture.cpp:351`

### IsRunning

```cpp
bool IsRunning() const;
```

Returns the flag `Start()` sets and `Stop()` clears. It is true before the
thread has been scheduled, and false while `Stop()` is still waiting for
the thread.

Source: `src/kanso/kits/media/VideoCapture.cpp:367`

### SetFrameHook

```cpp
void SetFrameHook(FrameHook hook, void* cookie);
```

Stores the function and cookie with no lock. `FrameHook` is
`void (*)(void* cookie, BBitmap* frame, bigtime_t timestamp)`. The reader
calls it after each converted frame, on that thread, and not while holding
the frame lock. `frame` is the object's own bitmap. Do not delete it. The
next frame is written into the same bitmap after the hook returns, so copy
the bits before returning if they are still needed. A NULL hook turns
delivery off. `CurrentFrame()` can be used with or without a hook.

The pointer is read by the reader with no lock. Set it before `Start()`,
or while the reader is stopped.

Source: `src/kanso/kits/media/VideoCapture.cpp:374`

### CurrentFrame

```cpp
status_t CurrentFrame(BBitmap* into, bigtime_t* timestamp = NULL);
```

Copies the latest frame into `into->Bits()` and, when `timestamp` is not
NULL, the frame time. The copy is the internal bitmap's byte length. The
destination's size and color space are not checked. `into` must already
have bits at least that long, in `B_RGB32`. The bytes are B, G, R, 255.

Returns `B_BAD_VALUE` when `into` is NULL, `B_NO_INIT` when no frame bitmap
exists (not opened, or already closed), `B_ERROR` when the lock cannot be
taken, and `B_WOULD_BLOCK` when no frame has been stored. A stored time of
0 is treated as no frame. Otherwise `B_OK`. The lock makes this safe
against the reader thread. It does not lock against the frame hook, which
reads the same bitmap without the lock.

Source: `src/kanso/kits/media/VideoCapture.cpp:382`

### Format

```cpp
const video_capture_format& Format() const;
```

Returns the format stored by the last successful `Open()`: the service's
width, height, and fps, and `B_RGB32`. Before `Open()` and after `Close()`
every field is 0, so `pixelFormat` is not `B_RGB32` then. The reference
points at the object.

Source: `src/kanso/kits/media/VideoCapture.cpp:404`

### AudioSource

```cpp
const char* AudioSource() const;
```

Returns the PipeWire `node.name` stored by the last successful `Open()`, or
NULL when that search stored nothing. `Close()` clears it. The pointer
points at the object and is valid until the next `Open()` or `Close()`.

The search reads the camera's sysfs path, walks up to a directory that
contains `idVendor`, and takes the last path component as a USB bus id.
It then runs `pw-cli ls Node` and keeps an `Audio/Source` node when one of
the stored property values contains that id. The properties it actually
stores are those whose key contains `device.bus` or `alsa.card`. The
comparisons written for `object.path` and `api.alsa.path` require a key
length those names do not have, so those values are not stored.

Source: `src/kanso/kits/media/VideoCapture.cpp:411`
