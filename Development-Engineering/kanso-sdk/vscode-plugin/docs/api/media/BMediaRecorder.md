# BMediaRecorder

- Header: `<MediaRecorder.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Records raw audio from PipeWire. There is no media-node graph. `name` and
`media_type` are ignored. The capture node is always named `SoundRecorder`.
It targets `KANSO_AUDIO_SOURCE` when that is set, otherwise the first line
of `$XDG_RUNTIME_DIR/kanso-default.source` (or
`/run/user/<uid>/kanso-default.source`).

`libpipewire-0.3.so.0` is loaded in the constructor. The stream itself is
created in `Connect()`. Buffers arrive on the PipeWire thread through
`BufferReceived()`. `B_WILL_SEEK` and `B_WILL_TIMEWARP` are never sent.

The media kit is built with `KANSO_HAVE_PIPEWIRE`. Without that define the
constructor's `InitCheck()` is `B_NOT_SUPPORTED` and `Connect()` returns
the same.

## Methods

### Constructor

```cpp
BMediaRecorder(const char* name, media_type type = B_MEDIA_UNKNOWN_TYPE);
```

Ignores `name` and `type`. Sets the accepted format and the negotiated
format to raw-audio wildcard. Loads PipeWire, creates a thread loop, a
context, and a core, and connects the core. Does not create a stream and
does not start the loop. `InitCheck()` is `B_OK` when the core connected,
`B_NOT_SUPPORTED` when the library did not load, and `B_ERROR` when the
loop, context, or core could not be created.

Source: `src/kanso/kits/media/MediaRecorder.cpp:207`

### Destructor

```cpp
virtual ~BMediaRecorder();
```

Calls `Stop()` when running and `Disconnect()` when connected, then
destroys the loop, stream, core, and context if they are still held.

Source: `src/kanso/kits/media/MediaRecorder.cpp:280`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the constructor's status. `Connect()` and `Start()` do not change
it.

Source: `src/kanso/kits/media/MediaRecorder.cpp:308`

### SetHooks

```cpp
status_t SetHooks(ProcessFunc recordFunc = NULL, NotifyFunc notifyFunc = NULL, void* cookie = NULL);
```

Stores the record hook, the notify hook, and the cookie. Always returns
`B_OK`. NULL hooks turn those calls off. The store is not locked against
the PipeWire thread. `ProcessFunc` is
`void (*)(void* cookie, bigtime_t timestamp, void* data, size_t size, const media_format& format)`.
`NotifyFunc` is `void (*)(void* cookie, notification what, ...)`.

Source: `src/kanso/kits/media/MediaRecorder.cpp:332`

### SetAcceptedFormat

```cpp
void SetAcceptedFormat(const media_format& format);
```

Stores `format` for `AcceptedFormat()`. `Connect()` does not read this
field. It uses the format argument of `Connect()`, or a built-in raw
default.

Source: `src/kanso/kits/media/MediaRecorder.cpp:316`

### AcceptedFormat

```cpp
const media_format& AcceptedFormat() const;
```

Returns the format last stored by `SetAcceptedFormat()`, or the raw-audio
wildcard from the constructor. The reference is the object's own field.

Source: `src/kanso/kits/media/MediaRecorder.cpp:324`

### Start

```cpp
virtual status_t Start(bool force = false);
```

Sets the PipeWire stream active, sets the running flag, then calls the
notify hook with `B_WILL_START`. The hook runs after the stream is
activated, not before. Returns `InitCheck()` when that is not `B_OK`,
`B_MEDIA_NOT_CONNECTED` when `Connect()` has not succeeded, and
`EALREADY` when already running and `force` is false. `force` true skips
that last check and notifies again. `EALREADY` is the positive errno, not
a negative Be status.

Source: `src/kanso/kits/media/MediaRecorder.cpp:586`

### Stop

```cpp
virtual status_t Stop(bool force = false);
```

Sets the stream inactive, clears the running flag, then notifies
`B_WILL_STOP`. Returns `EALREADY` when it was not running and `force` is
false. It does not check `InitCheck()` or `IsConnected()`. `force` true
runs the same deactivate and notify even when it was already stopped.

Source: `src/kanso/kits/media/MediaRecorder.cpp:615`

### Connect

```cpp
virtual status_t Connect(const media_format& format);
virtual status_t Connect(const dormant_node_info& dormantInfo, const media_format& format);
virtual status_t Connect(const media_node& node, const media_output* output = NULL, const media_format* format = NULL);
```

The dormant-node form ignores `dormantInfo` and calls the format form.
The node form ignores `node` and `output`. A NULL `format` there is
replaced with raw-audio wildcard and then passed to the format form.

The format form returns `InitCheck()` when that is not `B_OK`, and
`B_MEDIA_ALREADY_CONNECTED` when a stream is already up. When `format` is
raw audio and its frame rate is greater than 0, that raw struct is used.
Otherwise the call substitutes 16-bit, 2 channels, 48000 Hz, little
endian, and a buffer size of 4096. Zero fields in a used raw struct are
filled with those same defaults. The result is stored for `Format()`.
Encoded or video formats are not recorded; they take the substitute.

The stream is an input, autoconnected, with mapped buffers and the
realtime process flag. The thread loop is started and the call waits until
the stream is paused, streaming, or in error. Error destroys the stream
and returns `B_ERROR`. A failed `stream_new` or `stream_connect` also
returns `B_ERROR`. Paused or streaming sets connected and returns `B_OK`.
The wait is woken on paused and error. If it returns for another reason
50 times, the method still returns `B_OK`.

`MediaSource()` is not filled in. The `pw_stream_events` object allocated
for the listener is not freed on success.

Source: `src/kanso/kits/media/MediaRecorder.cpp:356`, `src/kanso/kits/media/MediaRecorder.cpp:534`, `src/kanso/kits/media/MediaRecorder.cpp:544`

### Disconnect

```cpp
virtual status_t Disconnect();
```

Returns `B_MEDIA_NOT_CONNECTED` when nothing is connected. Otherwise calls
`Stop()` if running, stops the thread loop, destroys the stream, clears
the connected flag, and returns `B_OK`. The core and the loop object stay
alive for another `Connect()`.

Source: `src/kanso/kits/media/MediaRecorder.cpp:562`

### IsConnected

```cpp
bool IsConnected() const;
```

Returns the flag `Connect()` sets and `Disconnect()` clears.

Source: `src/kanso/kits/media/MediaRecorder.cpp:648`

### IsRunning

```cpp
bool IsRunning() const;
```

Returns the flag `Start()` sets and `Stop()` clears. The process callback
does not read it.

Source: `src/kanso/kits/media/MediaRecorder.cpp:640`

### Format

```cpp
const media_format& Format() const;
```

Returns the negotiated format. Before a successful `Connect()` that is the
raw-audio wildcard from the constructor. After `Connect()` it is the raw
format that was actually requested from PipeWire, with `B_MEDIA_RAW_AUDIO`.
The reference is the object's field.

Source: `src/kanso/kits/media/MediaRecorder.cpp:674`

### MediaSource

```cpp
const media_source& MediaSource() const;
```

Protected. Returns the source member, which the constructor zeroes and
nothing else writes. It is not a live PipeWire node id.

Source: `src/kanso/kits/media/MediaRecorder.cpp:656`

### MediaInput

```cpp
const media_input MediaInput() const;
```

Protected. Returns a zeroed `media_input` by value. The connection is not
described.

Source: `src/kanso/kits/media/MediaRecorder.cpp:664`

### BufferReceived

```cpp
virtual void BufferReceived(void* buffer, size_t size, const media_header& header);
```

Protected. Called on the PipeWire thread for each captured chunk. The
header's `start_time` is `system_time()` at the callback, and `type` is
`B_MEDIA_RAW_AUDIO`. The other header fields are 0. When a record hook is
set, it is called with the cookie, that start time, `buffer`, `size`, and
`Format()`. `buffer` points into the PipeWire buffer and is only valid
during the call. The hook's format argument is the negotiated format, not
a format stored in the header.

Source: `src/kanso/kits/media/MediaRecorder.cpp:344`

### SetUpConnection

```cpp
status_t SetUpConnection(media_source outputSource);
```

Protected. Ignores `outputSource` and returns `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/MediaRecorder.cpp:682`
