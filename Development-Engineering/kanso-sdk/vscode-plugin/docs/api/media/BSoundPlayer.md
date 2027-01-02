# BSoundPlayer

- Header: `<SoundPlayer.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Plays raw audio on a PipeWire playback stream. The media kit is built with
`KANSO_HAVE_PIPEWIRE`. Each period, the stream thread calls the buffer
hook. With no hook, the player fills the buffer from `BSound` objects
passed to `StartPlaying()`.

The node constructor does not connect to that node. `toNode` and `input`
are ignored. The stream targets `KANSO_AUDIO_SINK` when that variable is
set, otherwise the first line of `$XDG_RUNTIME_DIR/kanso-default.sink`
(or `/run/user/<uid>/kanso-default.sink`).

`libpipewire-0.3.so.0` is loaded with `dlopen`. If it is missing,
`InitCheck()` is `B_NOT_SUPPORTED`. If a later PipeWire call fails,
`InitCheck()` stays `B_ERROR`. The constructor waits until the stream
reports paused, streaming, or error. Error tears the stream down and
leaves `B_ERROR`. Paused or streaming sets `B_OK`. The wait is woken for
paused and error. If that wait returns for another reason 50 times, the
constructor still stores `B_OK`.

The same source file returns `B_NOT_SUPPORTED` when compiled without
`KANSO_HAVE_PIPEWIRE`. This tree's `kanso_media` target defines it.

## Methods

### Constructor

```cpp
BSoundPlayer(const char* name = NULL, BufferPlayerFunc playerFunction = NULL, EventNotifierFunc eventNotifierFunction = NULL, void* cookie = NULL);
BSoundPlayer(const media_raw_audio_format* format, const char* name = NULL, BufferPlayerFunc playerFunction = NULL, EventNotifierFunc eventNotifierFunction = NULL, void* cookie = NULL);
BSoundPlayer(const media_node& toNode, const media_multi_audio_format* format = NULL, const char* name = NULL, const media_input* input = NULL, BufferPlayerFunc playerFunction = NULL, EventNotifierFunc eventNotifierFunction = NULL, void* cookie = NULL);
```

Builds the PipeWire stream. The first form starts from
`media_raw_audio_format::wildcard`. A NULL format pointer does the same.
Fields that are 0 keep the defaults: 16-bit, 2 channels, 48000 Hz, little
endian, buffer size 1024. Any field that is not 0 replaces the default.
The third form copies a `media_multi_audio_format` as a raw format and
ignores `toNode` and `input`.

`name` becomes the PipeWire node name, or `BSoundPlayer` when NULL. A NULL
`playerFunction` installs an internal player and sets the cookie to this
object, discarding the cookie argument. A non-NULL function is stored with
the caller's cookie. The notifier may be NULL.

The constructor blocks in the PipeWire wait described above. Playback does
not start until `Start()`.

Source: `src/kanso/kits/media/SoundPlayer.cpp:270`, `src/kanso/kits/media/SoundPlayer.cpp:279`, `src/kanso/kits/media/SoundPlayer.cpp:293`

### Destructor

```cpp
virtual ~BSoundPlayer();
```

If `Start()` is in effect, calls `Stop(true, false)`, then destroys the
PipeWire stream, core, context, and thread loop. Sounds still in the play
list are not released and their list nodes are not freed.

Source: `src/kanso/kits/media/SoundPlayer.cpp:310`

### InitCheck

```cpp
status_t InitCheck();
```

Returns `B_OK` after the stream was created, `B_NOT_SUPPORTED` when
PipeWire could not be loaded, and `B_ERROR` when a PipeWire object could
not be created or the stream entered the error state during setup.

Source: `src/kanso/kits/media/SoundPlayer.cpp:336`

### Format

```cpp
media_raw_audio_format Format() const;
```

Returns the format stored at construction, by value. It is not updated
from what PipeWire actually connected.

Source: `src/kanso/kits/media/SoundPlayer.cpp:344`

### Start

```cpp
status_t Start();
```

Activates the PipeWire stream, sets the has-data flag, and records
`system_time()` as the start time. Returns `B_OK` when already started,
and `B_NO_INIT` when `InitCheck()` is not `B_OK`. The notifier, if set,
is called as `(cookie, B_STARTED, this)` before the started flag is set.

Source: `src/kanso/kits/media/SoundPlayer.cpp:352`

### Stop

```cpp
void Stop(bool block = true, bool flush = true);
```

Deactivates the stream and clears the started and has-data flags.
`flush` is ignored. If `block` is true the call then sleeps 10
milliseconds. The notifier is called as `(cookie, B_STOPPED, this)` after
that. A player that is not started returns immediately and does not
notify. Sounds in the play list are left there.

Source: `src/kanso/kits/media/SoundPlayer.cpp:381`

### BufferPlayer

```cpp
BufferPlayerFunc BufferPlayer() const;
```

Returns the buffer hook, which is the internal `BSound` player when the
constructor was given NULL.

Source: `src/kanso/kits/media/SoundPlayer.cpp:436`

### SetBufferPlayer

```cpp
void SetBufferPlayer(void (*)(void*, void*, size_t, const media_raw_audio_format&) PlayBuffer);
```

Replaces the buffer hook under the player lock. NULL makes later periods
leave the PipeWire buffer untouched while has-data is set. It does not
restore the internal `BSound` player.

Source: `src/kanso/kits/media/SoundPlayer.cpp:444`

### EventNotifier

```cpp
EventNotifierFunc EventNotifier() const;
```

Returns the notifier, or NULL.

Source: `src/kanso/kits/media/SoundPlayer.cpp:453`

### SetNotifier

```cpp
void SetNotifier(EventNotifierFunc eventNotifierFunction);
```

Replaces the notifier under the player lock. NULL turns notifications off.

Source: `src/kanso/kits/media/SoundPlayer.cpp:461`

### Cookie

```cpp
void* Cookie() const;
```

Returns the cookie passed to the buffer hook and the notifier. With the
internal player this is the `BSoundPlayer` until `SetCookie()` changes it.

Source: `src/kanso/kits/media/SoundPlayer.cpp:470`

### SetCookie

```cpp
void SetCookie(void* cookie);
```

Stores `cookie` under the player lock. The internal `BSound` player casts
that pointer back to `BSoundPlayer*`. Replacing it while that player is
installed makes the next period use the new pointer as the player.

Source: `src/kanso/kits/media/SoundPlayer.cpp:478`

### SetCallbacks

```cpp
void SetCallbacks(BufferPlayerFunc playerFunction = NULL, EventNotifierFunc eventNotifierFunction = NULL, void* cookie = NULL);
```

Under one lock, calls `SetBufferPlayer()`, `SetNotifier()`, and
`SetCookie()`. A NULL player function does not reinstall the internal
`BSound` player.

Source: `src/kanso/kits/media/SoundPlayer.cpp:487`

### CurrentTime

```cpp
bigtime_t CurrentTime();
```

Returns 0 when `InitCheck()` is not `B_OK`. Otherwise returns
`system_time() - fStartTime`. Before `Start()`, `fStartTime` is 0, so this
is `system_time()`. `Stop()` does not clear `fStartTime`, and this method
does not look at the started flag, so after `Stop()` it keeps growing from
the original start.

Source: `src/kanso/kits/media/SoundPlayer.cpp:499`

### PerformanceTime

```cpp
bigtime_t PerformanceTime();
```

Returns `system_time()` when init succeeded. When it did not, returns
`(bigtime_t)B_ERROR`.

Source: `src/kanso/kits/media/SoundPlayer.cpp:508`

### Preroll

```cpp
status_t Preroll();
```

Returns `B_OK` when init succeeded and `B_NO_INIT` otherwise. It does not
queue silence or wait for the device.

Source: `src/kanso/kits/media/SoundPlayer.cpp:517`

### StartPlaying

```cpp
play_id StartPlaying(BSound* sound, bigtime_t atTime = 0);
play_id StartPlaying(BSound* sound, bigtime_t atTime, float withVolume);
```

The first form calls the second with volume 1.0. `atTime` is ignored. The
sound is inserted at the head of the play list and `AcquireRef()` is
called. `sound` is not checked; NULL crashes on that call.

Returns `B_NO_MEMORY` when the list node cannot be allocated and `B_ERROR`
when the lock cannot be taken. Those are status codes in a `play_id`.
On success the id is the previous value of a process-wide counter that
starts at 1.

Only the head sound is copied into the buffer, and only by the internal
player. A caller-supplied buffer hook never reads this list. The per-sound
volume is stored and never applied. The list node's `wait_sem` is left
uninitialized.

Source: `src/kanso/kits/media/SoundPlayer.cpp:525`, `src/kanso/kits/media/SoundPlayer.cpp:532`

### SetSoundVolume

```cpp
status_t SetSoundVolume(play_id sound, float newVolume);
```

Stores `newVolume` on the matching list node. Returns `B_OK`, `B_ERROR`
if the lock fails, or `B_ENTRY_NOT_FOUND`. The playback path does not
read this field. The stream gain from `SetVolume()` is what scales
samples.

Source: `src/kanso/kits/media/SoundPlayer.cpp:564`

### IsPlaying

```cpp
bool IsPlaying(play_id id);
```

Returns true when `id` is in the play list. A sound that is not the head
is still reported as playing, even though its bytes are not copied.
If the lock fails the function returns `B_ERROR`, which converts to true.

Source: `src/kanso/kits/media/SoundPlayer.cpp:585`

### StopPlaying

```cpp
status_t StopPlaying(play_id id);
```

Removes the list node, `ReleaseRef()`s the sound, and frees the node.
Then notifies `B_SOUND_DONE` and, if the stored `wait_sem` is greater than
or equal to 0, releases that semaphore. The notifier is called as
`(cookie, B_SOUND_DONE)` only. The play id and the "got to play" flag are
not passed. If the player lock cannot be taken again inside that notify
path, the callback is skipped. Returns `B_OK`, `B_ERROR` when the
lock fails, or `B_ENTRY_NOT_FOUND`. The internal player calls this when
`BSound::GetDataAt()` returns false, which is how a sound ends.

Source: `src/kanso/kits/media/SoundPlayer.cpp:607`

### WaitForSound

```cpp
status_t WaitForSound(play_id id);
```

Blocks until `StopPlaying()` releases the sound's semaphore. If the stored
semaphore id is negative, a new semaphore is created and stored first.
Returns that `acquire_sem()` result, `B_ERROR` when the lock fails, or
`B_ENTRY_NOT_FOUND` when `id` is not in the list. A sound that already
finished is not in the list, so the wait returns `B_ENTRY_NOT_FOUND`
instead of `B_OK`.

Source: `src/kanso/kits/media/SoundPlayer.cpp:641`

### Volume

```cpp
float Volume();
```

Returns the linear gain, from 0 to 1. The initial value is 1. There is no
lock around the read.

Source: `src/kanso/kits/media/SoundPlayer.cpp:666`

### SetVolume

```cpp
void SetVolume(float volume);
```

Clamps `volume` to 0 through 1, stores it as the gain, and sets the dB
value to `20 * log10` of the gain, using 0.0001 when the gain is smaller
than that. The stream thread multiplies float, 16-bit, and 32-bit samples
by this gain when it is below 0.999. 8-bit formats are not scaled.

Source: `src/kanso/kits/media/SoundPlayer.cpp:674`

### VolumeDB

```cpp
float VolumeDB(bool forcePoll = false);
```

Returns the stored dB value. `forcePoll` is ignored. There is no hardware
read. The initial value is 0.

Source: `src/kanso/kits/media/SoundPlayer.cpp:685`

### SetVolumeDB

```cpp
void SetVolumeDB(float dB);
```

Clamps `dB` to -94 through 0, stores it, and sets the linear gain to
`10^(dB/20)`.

Source: `src/kanso/kits/media/SoundPlayer.cpp:694`

### GetVolumeInfo

```cpp
status_t GetVolumeInfo(media_node* _node, int32* _parameterID, float* _minDB, float* _maxDB);
```

Always returns `B_OK`. A non-NULL `_node` is zeroed, a non-NULL
`_parameterID` is set to 0, and the dB range written is -94 through 0.
There is no parameter web behind this.

Source: `src/kanso/kits/media/SoundPlayer.cpp:705`

### Latency

```cpp
bigtime_t Latency();
```

Returns 5333. That is 256 frames at 48000 Hz, and it does not change with
`Format()`.

Source: `src/kanso/kits/media/SoundPlayer.cpp:409`

### HasData

```cpp
virtual bool HasData();
```

Returns the has-data flag. `Start()` sets it. `Stop()` clears it. The
internal player clears it when the play list is empty. The stream thread
writes silence when this is false, and calls the buffer hook when it is
true.

Source: `src/kanso/kits/media/SoundPlayer.cpp:428`

### SetHasData

```cpp
void SetHasData(bool hasData);
```

Sets or clears the flag with an atomic update of the flags word.

Source: `src/kanso/kits/media/SoundPlayer.cpp:417`

### SetInitError

```cpp
void SetInitError(status_t error);
```

Protected. Stores `error` as the value `InitCheck()` returns. It does not
tear down a stream that was already built.

Source: `src/kanso/kits/media/SoundPlayer.cpp:725`
