# BStreamingGameSound

- Header: `<StreamingGameSound.h>`
- Kit: game
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A sound whose samples are produced while it plays, either by a hook or by a
`FillBuffer()` override. The `device` argument is not used. `BGameSound`
always takes `BGameSoundDevice::GetDefaultDevice()` and ignores the pointer
you passed. `Clone()` returns `NULL`. `Perform()` returns `B_ERROR`.

Nothing under `src/kanso` calls `GameSoundBuffer::Play()`, which is the only
function that calls `StreamingSoundBuffer::FillBuffer()`, which is what calls
this object's `FillBuffer()`. The hook is stored and is not invoked by any
current caller.

## Methods

### Constructor

```cpp
BStreamingGameSound(size_t bufferFrameCount, const gs_audio_format* format, size_t bufferCount = 2, BGameSoundDevice* device = NULL);
BStreamingGameSound(BGameSoundDevice* device);
```

Both clear the hook and the cookie. The public one, when `BGameSound`'s
`InitCheck()` is `B_OK`, calls `SetParameters()` and stores that status as the
init error. The base `InitCheck()` is the default device's status, because the
device pointer was discarded. A `NULL` `format` is not dereferenced here. The
device's `CreateBuffer()` returns `B_BAD_VALUE` for a `NULL` format, and that
becomes the init error. `bufferFrameCount` and `bufferCount` are passed into
the device and the streaming buffer does not store them. Playback, if
something called `Play()`, would use the frame count of that call.

The protected constructor only clears the hook. It does not create a buffer.
`device` is ignored the same way. The sound id stays -1 until some later
`SetParameters()`.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:12`, `src/kanso/kits/game/StreamingGameSound.cpp:28`

### Clone

```cpp
virtual BGameSound* Clone() const;
```

Returns `NULL`. It does not copy the hook, the cookie, or the buffer.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:43`

### SetStreamHook

```cpp
virtual status_t SetStreamHook(hook h, void* cookie);
```

Stores `h` and `cookie` and returns `B_OK`. Does not take `Lock()`. A `NULL`
hook makes `FillBuffer()` skip the call. `cookie` is not owned. `BPushGameSound`
overrides this and refuses it, so a push sound does not keep a hook.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:50`

### FillBuffer

```cpp
virtual void FillBuffer(void* buffer, size_t byteCount);
```

When the hook is not `NULL`, calls it as `hook(cookie, buffer, byteCount, this)`.
Does not check `buffer` for `NULL`. Does not lock. Does not write silence when
the hook is `NULL`. The bytes are whatever the hook writes. The device's
`Play()` is the path that would get here, for a one-channel buffer as-is and
for a two-channel buffer before gain and pan. Any other channel count makes
`Play()` skip `FillBuffer()`. `Play()` has no caller in this tree, so this
method does not run on the mix.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:59`, `src/kanso/kits/game/GameSoundBuffer.cpp:401`

### SetAttributes

```cpp
virtual status_t SetAttributes(gs_attribute* attributes, size_t attributeCount);
```

Forwards to `BGameSound::SetAttributes()`, which forwards to the default
device with this sound's id. An id that is still -1 makes the device return
`B_BAD_VALUE`. The buffer applies gain, pan, and looping. Other attribute ids
are ignored by the buffer and the status stays `B_OK` when the id was valid.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:74`

### Perform

```cpp
virtual status_t Perform(int32 selector, void* data);
```

Returns `B_ERROR`. `selector` and `data` are ignored.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:67`

### SetParameters

```cpp
virtual status_t SetParameters(size_t bufferFrameCount, const gs_audio_format* format, size_t bufferCount);
```

Protected. Asks the default device to create a streaming buffer for `this`,
`format`, `bufferFrameCount`, and `bufferCount`. Returns `B_BAD_VALUE` when
`format` is `NULL`, `B_NO_MEMORY` when the device cannot allocate an id or the
buffer, and `B_OK` after `BGameSound::Init()` records the id. `Init()` keeps
the first id if one was already set and still returns `B_OK`. A second call
therefore creates another device buffer and leaves the new id unused. The
streaming buffer does not keep the two counts.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:82`

### Lock

```cpp
bool Lock();
```

Protected. Returns the result of locking this object's `BLocker`. Nothing else
in this class calls it. `SetStreamHook()` and `FillBuffer()` do not.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:96`

### Unlock

```cpp
void Unlock();
```

Protected. Unlocks that same locker. `BLocker` allows an unlock from a thread
that does not hold it and prints a warning when that happens.

Source: `src/kanso/kits/game/StreamingGameSound.cpp:102`
