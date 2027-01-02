# BPushGameSound

- Header: `<PushGameSound.h>`
- Kit: game
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A ring of pages the application fills. Playback, if it ran, would copy from
the ring in `FillBuffer()`. The page list is a `BList`. The `sem_id` `fLock`
is set to -1 and never created, locked, or deleted. `LockNextPage()`,
`UnlockPage()`, and `FillBuffer()` do not take `BStreamingGameSound::Lock()`
either. The mixer thread and the writer share the ring with no lock.

`lock_ok_frames_dropped` is never returned. `SetParameters()` and
`SetStreamHook()` return `B_UNSUPPORTED` after construction. The base
constructor has already called the base `SetParameters()`, because a virtual
call inside the base constructor does not reach this override.

As with `BStreamingGameSound`, nothing in this tree calls
`GameSoundBuffer::Play()`, so `FillBuffer()` is not on the mix.

## Methods

### Constructor

```cpp
BPushGameSound(size_t inBufferFrameCount, const gs_audio_format* format, size_t inBufferCount = 2, BGameSoundDevice* device = NULL);
BPushGameSound(BGameSoundDevice* device);
```

The public constructor chains to `BStreamingGameSound`, which ignores `device`
and uses the default device. It then dereferences `format` with no `NULL`
check. A `NULL` format crashes here even when the base constructor already
stored `B_BAD_VALUE`. The page size is `get_sample_size(format->format)` times
`format->channel_count` times `inBufferFrameCount`. An unknown format code
uses 2 bytes per sample. The ring is `inBufferCount` pages, allocated with
`new char[]` and filled with zeros. The page list is `new BList`. Neither
allocation is `new(std::nothrow)`, and neither pointer is checked. A zero
frame count or a zero channel count makes a zero page size. Later
`BytesReady()` divides by that size once a page is locked.

The protected constructor leaves the ring `NULL`, the page size 0, and the
page count 0, and still allocates the page list. `device` is ignored.
`SetParameters()` on this class does not fill that ring in later.

Source: `src/kanso/kits/game/PushGameSound.cpp:16`, `src/kanso/kits/game/PushGameSound.cpp:38`

### Destructor

```cpp
virtual ~BPushGameSound();
```

Deletes the ring and the page list. Does not unlock pages and does not release
the unused semaphore, because that semaphore was never allocated.

Source: `src/kanso/kits/game/PushGameSound.cpp:53`

### LockNextPage

```cpp
virtual lock_status LockNextPage(void** _pagePtr, size_t* _pageSize);
```

Returns `lock_failed` when the number of locked pages is already greater than
`page count - 1`, which means every page is locked. Also returns `lock_failed`
when the next page starts before the play position and extends past it. That
test does not wrap. It does not fail just because the play head is inside a
later page.

Otherwise appends the next page address to the locked list, advances the lock
position by one page, and wraps to 0 at the end of the ring. Writes that
address to `_pagePtr` and the page size to `_pageSize`. Neither pointer is
checked. A `NULL` ring, which the protected constructor leaves, is indexed
anyway. Returns `lock_ok`. Does not return `lock_ok_frames_dropped`. The
caller writes the page and then `UnlockPage()`. The bytes are not copied
anywhere else by this method.

Source: `src/kanso/kits/game/PushGameSound.cpp:61`

### UnlockPage

```cpp
virtual status_t UnlockPage(void* pagePtr);
```

Removes `pagePtr` from the locked list. Returns `B_OK` when it was there and
`B_ERROR` when it was not. Does not have to be the oldest page. Does not move
the lock position back. A `NULL` page is removed only if `NULL` was stored,
which this class does not do.

Source: `src/kanso/kits/game/PushGameSound.cpp:84`

### LockForCyclic

```cpp
virtual lock_status LockForCyclic(void** _basePtr, size_t* _size);
```

Writes the whole ring pointer and the whole ring size and returns `lock_ok`.
Does not record the lock, does not fail when pages are already locked, and
does not check the output pointers. A `NULL` ring still returns `lock_ok`
with a `NULL` base and a 0 size. `UnlockCyclic()` does not pair with a count.

Source: `src/kanso/kits/game/PushGameSound.cpp:91`

### UnlockCyclic

```cpp
virtual status_t UnlockCyclic();
```

Returns `B_OK`. Does not change the ring, the page list, or the positions.

Source: `src/kanso/kits/game/PushGameSound.cpp:100`

### CurrentPosition

```cpp
virtual size_t CurrentPosition();
```

Returns the play offset in bytes, with no lock. It starts at 0 and advances
in `FillBuffer()`. It is not a frame index.

Source: `src/kanso/kits/game/PushGameSound.cpp:107`

### Clone

```cpp
virtual BGameSound* Clone() const;
```

Builds another `BPushGameSound` from `Format()`, the current page size, and
the page count. The frame count is the page size divided by the sample size
times the channel count. A zero sample size is not what `get_sample_size()`
returns (unknown formats are 2 bytes), but a zero channel count divides by
zero. The new object does not copy the ring contents or the locked pages.
The allocation is `new`, not `new(std::nothrow)`. Returns that pointer. The
caller owns it.

Source: `src/kanso/kits/game/PushGameSound.cpp:114`

### Perform

```cpp
virtual status_t Perform(int32 selector, void* data);
```

Calls `BStreamingGameSound::Perform()`, which returns `B_ERROR`. `selector`
and `data` are ignored.

Source: `src/kanso/kits/game/PushGameSound.cpp:125`

### SetParameters

```cpp
virtual status_t SetParameters(size_t bufferFrameCount, const gs_audio_format* format, size_t bufferCount);
```

Protected. Returns `B_UNSUPPORTED`. Does not replace the ring. The names are
unused. The base constructor's call does not land here.

Source: `src/kanso/kits/game/PushGameSound.cpp:132`

### SetStreamHook

```cpp
virtual status_t SetStreamHook(void (*)(void*, void*, size_t, BStreamingGameSound*) hook, void* cookie);
```

Protected. Returns `B_UNSUPPORTED`. Does not store `hook` or `cookie`. The
method is virtual, so a call on a `BPushGameSound` does not reach
`BStreamingGameSound::SetStreamHook()`. The hook stays `NULL`.

Source: `src/kanso/kits/game/PushGameSound.cpp:139`

### FillBuffer

```cpp
virtual void FillBuffer(void* buffer, size_t byteCount);
```

Asks whether `byteCount` bytes are ready. When the current page is locked,
that check returns false and this method returns without writing `buffer` and
without moving the play position. When no page is locked, the check returns
true and the whole request is copied out of the ring, which is still zeros
until the application has written a page and unlocked it. A request larger than the
ring is not cut down: the copy then reads past the end of the ring.

A request that crosses the end of the ring copies the tail, sets the play
position to 0, and copies the head only when that second stretch is also
ready. If the second check fails, the tail has already been copied and the
position is already 0. Whenever the first check passed, it then calls
`BStreamingGameSound::FillBuffer()` with the original `byteCount`, not the
possibly shorter ready count. With no hook stored, that call does nothing.
The unfilled tail of `buffer` is left as it was. There is no lock around the
copy.

Source: `src/kanso/kits/game/PushGameSound.cpp:147`
