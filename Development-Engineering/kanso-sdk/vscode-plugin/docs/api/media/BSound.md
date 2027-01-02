# BSound

- Header: `<Sound.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Holds one raw sound, either a caller-owned memory buffer or a file opened
through `BTrackReader`. The memory constructor does not copy the bytes.
The file constructor ignores `loadIntoMemory` and always streams the first
raw-audio track. `Data()` stays `NULL` for a file.

The destructor is private. `ReleaseRef()` deletes the object when the
reference count drops from 1 to 0. `BindTo()` and `UnbindFrom()` do no
work.

## Methods

### Constructor

```cpp
BSound(void* data, size_t size, const media_raw_audio_format& format, bool freeWhenDone = false);
BSound(const entry_ref* soundFile, bool loadIntoMemory = false);
BSound(const media_raw_audio_format& format);
```

The memory constructor stores `data`, `size`, `format`, and
`freeWhenDone`, and sets the reference count to 1. It does not copy the
bytes. `data == NULL` leaves `InitCheck()` at `B_NO_INIT` and returns.
Any other pointer sets `InitCheck()` to `B_OK`. When `freeWhenDone` is
true the destructor `free()`s `data`. When it is false the caller keeps
the buffer for the life of the object.

The file constructor does not read `loadIntoMemory`. It opens `soundFile`
with `BFile` in `B_READ_ONLY`. A `NULL` ref makes that file's
`InitCheck()` `B_BAD_VALUE`, and this constructor returns with that
status. Allocation failure is `B_NO_MEMORY`. Otherwise it builds a
`BTrackReader` on the file, copies that reader's format, and stores the
reader's `InitCheck()`. The reader opens a `BMediaFile` and keeps the
first track whose decoded format is raw audio. `Data()` stays `NULL` and
`fDataSize` stays 0.

The protected constructor stores `format`, sets `InitCheck()` to
`B_ERROR`, prints `UNIMPLEMENTED`, and creates no buffer and no file.

Source: `src/kanso/kits/media/Sound.cpp:22`, `src/kanso/kits/media/Sound.cpp:40`, `src/kanso/kits/media/Sound.cpp:73`

### Destructor

```cpp
virtual ~BSound();
```

Private. Deletes the track reader and the file. `free()`s the memory
buffer only when `freeWhenDone` is true. Call `ReleaseRef()` instead of
deleting the object.

Source: `src/kanso/kits/media/Sound.cpp:89`

### InitCheck

```cpp
status_t InitCheck();
```

Returns the status stored by the constructor. It is not updated by
`GetDataAt()`, `BindTo()`, or `Perform()`.

Source: `src/kanso/kits/media/Sound.cpp:100`

### AcquireRef

```cpp
BSound* AcquireRef();
```

Adds one to the reference count and returns `this`. It does not look at
`InitCheck()`.

Source: `src/kanso/kits/media/Sound.cpp:107`

### ReleaseRef

```cpp
bool ReleaseRef();
```

Subtracts one from the reference count. When the value before the
subtraction was 1, it deletes the object and returns `false`. Otherwise
it leaves the object in place and returns `true`.

Source: `src/kanso/kits/media/Sound.cpp:114`

### RefCount

```cpp
int32 RefCount() const;
```

Returns the reference counter as a plain read. The header comment says
the count is unreliable. This method does not take a lock and does not
adjust the value.

Source: `src/kanso/kits/media/Sound.cpp:128`

### Duration

```cpp
virtual bigtime_t Duration() const;
```

Returns 0 when `frame_rate` is 0. Otherwise divides `Size()` by
`channel_count` times `(format & B_AUDIO_SIZE_MASK)` and converts that
frame count to microseconds with `ceil`. A zero channel count or a zero
size mask divides by zero.

For a file, `Size()` is the file length in bytes, not the decoded sample
count, so this duration treats the container bytes as raw audio.

Source: `src/kanso/kits/media/Sound.cpp:135`

### Format

```cpp
virtual const media_raw_audio_format& Format() const;
```

Returns the stored format. The memory constructor returns the format it
was given. The file constructor returns the format copied from the track
reader after a successful init. The protected constructor returns the
format it was given.

Source: `src/kanso/kits/media/Sound.cpp:151`

### Data

```cpp
virtual const void* Data() const;
```

Returns the pointer stored by the memory constructor. A file sound
returns `NULL`. The method does not decode the file into memory.

Source: `src/kanso/kits/media/Sound.cpp:158`

### Size

```cpp
virtual off_t Size() const;
```

When a file was opened, returns `BFile::GetSize()`, which is the file
length. `GetSize()` failure leaves the result at 0 and that 0 is
returned. With no file, returns the `size` passed to the memory
constructor.

Source: `src/kanso/kits/media/Sound.cpp:165`

### GetDataAt

```cpp
virtual bool GetDataAt(off_t offset, void* intoBuffer, size_t bufferSize, size_t* outUsed);
```

Returns `false` when `intoBuffer` is `NULL`.

The memory path copies `min(bufferSize, fDataSize - offset)` bytes from
`fData + offset` and returns `true`. It does not reject an `offset`
outside `[0, fDataSize)`. The subtraction is unsigned, so an offset past
the end wraps, the copy still runs, and the method still returns `true`.
When `outUsed` is not `NULL` it receives the copy length.

The file path uses the track reader's frame size. A frame size of 0
divides by zero. A start frame past `CountFrames()` returns `false`. A
failed seek returns `false`. An offset that is not on a frame boundary
allocates a scratch buffer for the partial first frames, copies the tail
of that scratch into `intoBuffer`, and frees the scratch. A failed read
of those frames returns `false`. It then reads the following whole frames
straight into `intoBuffer`. A failure of that read returns `false` after
the earlier bytes may already have been written. `outUsed`, when not
`NULL`, is the number of bytes copied. With neither a memory buffer nor a
reader, returns `false`.

Source: `src/kanso/kits/media/Sound.cpp:178`

### Perform

```cpp
virtual status_t Perform(int32 code, ...);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. `code` and the extra
arguments are ignored.

Source: `src/kanso/kits/media/Sound.cpp:259`

### BindTo

```cpp
virtual status_t BindTo(BSoundPlayer* player, const media_raw_audio_format& format);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. `player` and `format` are
ignored. Nothing is registered with the player.

Source: `src/kanso/kits/media/Sound.cpp:243`

### UnbindFrom

```cpp
virtual status_t UnbindFrom(BSoundPlayer* player);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. `player` is ignored.

Source: `src/kanso/kits/media/Sound.cpp:251`
