# BAdapterIO

- Header: `<AdapterIO.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BMediaIO` that reads and writes through an inner `BPositionIO`. The
constructor wraps a `BMallocIO`. `SetBuffer()` can replace that buffer
before `Open()`. Bytes appended with `BackWrite()`, including through
`BInputAdapter`, land at a back position. Reads wait until that back
position covers the request, in steps of 100000 microseconds, until
`timeout`.

`B_MEDIA_MUTABLE_SIZE` makes the size follow the back position and makes
a read past the known end wait. Without it, `SetSize()` only stores a
total, and a read past that total fails. `B_MEDIA_STREAMING` together
with `B_MEDIA_SEEKABLE` is what makes `Seek()` ask the subclass to
reposition the stream.

## Methods

### Constructor

```cpp
BAdapterIO(int32 flags, bigtime_t timeout);
```

Stores `flags`. Wraps a new `BMallocIO` in an internal buffer object that
keeps `timeout`, a back position of 0, and a start offset of 0. The total
size is 0, the object is not open, the seek semaphore is -1, and there is
no input adapter. `timeout` of `B_INFINITE_TIMEOUT` makes a short read
wait until the bytes arrive or the object is not running. `timeout` of 0
makes a short read return `B_TIMED_OUT` on the first check.

Source: `src/kanso/kits/media/AdapterIO.cpp:236`

### Destructor

```cpp
virtual ~BAdapterIO();
```

Deletes the input adapter, if `BuildInputAdapter()` created one, and
deletes the internal buffer, which deletes the inner `BPositionIO`.

Source: `src/kanso/kits/media/AdapterIO.cpp:257`

### GetFlags

```cpp
virtual void GetFlags(int32* flags) const;
```

Writes `fFlags` through `flags`. `flags` is not checked for `NULL`.

Source: `src/kanso/kits/media/AdapterIO.cpp:266`

### ReadAt

```cpp
virtual ssize_t ReadAt(off_t position, void* buffer, size_t size);
```

Waits until the back position covers `position + size`, then reads from
the inner buffer at `position` minus the start offset. A negative
position returns `B_ERROR`. A position before the start offset returns
`B_RESOURCE_UNAVAILABLE`. Past a known total, a mutable stream waits and
any other stream returns `B_ERROR`. While the object is not running, a
read that still needs bytes returns `B_NOT_SUPPORTED`. A wait that
reaches `timeout` returns `B_TIMED_OUT`. The inner read's count or error
is returned when the wait returns `B_OK`.

Source: `src/kanso/kits/media/AdapterIO.cpp:275`

### WriteAt

```cpp
virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size);
```

Does not wait. Writes to the inner buffer at `position` minus the start
offset and returns that write's count or error. This does not move the
back position. Append new stream bytes with `BackWrite()`.

Source: `src/kanso/kits/media/AdapterIO.cpp:288`

### Seek

```cpp
virtual off_t Seek(off_t position, uint32 seekMode);
```

`SEEK_CUR` waits at the current position plus `position`. `SEEK_END`
waits at the size minus `position`, and a failed `GetSize()` returns
`B_NOT_SUPPORTED`. `SEEK_SET` leaves the wait position at 0, so the wait
is evaluated at 0, and the inner seek still receives the original
`position` and `SEEK_SET`.

A wait result of `B_RESOURCE_UNAVAILABLE` on a streaming seekable buffer
creates a semaphore and calls `SeekRequested()` with that absolute
position. The base `SeekRequested()` returns `B_ERROR`. Any result other
than `B_OK` returns `B_NOT_SUPPORTED` and does not delete the semaphore.
`B_OK` blocks on the semaphore until `SeekCompleted()`, then sets the
start offset to that absolute position and clears the inner buffer. Any
other wait error returns `B_NOT_SUPPORTED`. The final return is the inner
seek.

Source: `src/kanso/kits/media/AdapterIO.cpp:297`

### Position

```cpp
virtual off_t Position() const;
```

Returns the inner buffer's position plus the start offset.

Source: `src/kanso/kits/media/AdapterIO.cpp:335`

### SetSize

```cpp
virtual status_t SetSize(off_t size);
```

When the flags do not include `B_MEDIA_MUTABLE_SIZE`, stores `size` as
the total and returns `B_OK` without resizing the inner buffer. When they
do, forwards to the inner buffer as `size` minus the start offset.

Source: `src/kanso/kits/media/AdapterIO.cpp:344`

### GetSize

```cpp
virtual status_t GetSize(off_t* size) const;
```

When the flags do not include `B_MEDIA_MUTABLE_SIZE`, writes the total
stored by `SetSize()` and returns `B_OK`. Otherwise writes the back
position plus the start offset, which is how far `BackWrite()` has
appended, and returns `B_OK`. `size` is not checked for `NULL`. This is
not the inner `BPositionIO` size.

Source: `src/kanso/kits/media/AdapterIO.cpp:358`

### Open

```cpp
virtual status_t Open();
```

Sets the running flag and returns `B_OK`. There is no close. The flag
stays set until the object is destroyed.

Source: `src/kanso/kits/media/AdapterIO.cpp:372`

### IsRunning

```cpp
virtual bool IsRunning() const;
```

Returns the flag `Open()` sets. It stays true after `Open()` until
destruction. It does not mean that bytes are arriving. Before `Open()`,
a `ReadAt()` that still needs bytes returns `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/AdapterIO.cpp:382`

### SeekCompleted

```cpp
void SeekCompleted();
```

Releases the seek semaphore, deletes it, and sets the id to -1. It does
not check the id. Called when the semaphore is still -1, `release_sem()`
and `delete_sem()` fail and the id is still set to -1.

Source: `src/kanso/kits/media/AdapterIO.cpp:389`

### SetBuffer

```cpp
status_t SetBuffer(BPositionIO* buffer);
```

Returns `B_ERROR` when `Open()` has already been called. Otherwise the
internal buffer deletes the previous inner `BPositionIO` and stores
`buffer`. `NULL` is stored, and a later read uses that pointer. Returns
`B_OK`. The adapter owns the new buffer and deletes it.

Source: `src/kanso/kits/media/AdapterIO.cpp:399`

### FlushBefore

```cpp
status_t FlushBefore(off_t position);
```

Allocates a new `BMallocIO` and casts the current inner buffer to
`BMallocIO*`. It then asks the internal buffer to keep only the bytes at
and after `position`, in that new object. The status of that work is
ignored, and this method always returns `B_OK`.

A position before the start offset, a position past the old buffer, or a
failed write or seek returns before the new object is adopted, so the
new `BMallocIO` is leaked and the old buffer stays. After `SetBuffer()`
of a type that is not `BMallocIO`, the cast calls `BMallocIO` methods on
the wrong object.

Source: `src/kanso/kits/media/AdapterIO.cpp:412`

### BuildInputAdapter

```cpp
BInputAdapter* BuildInputAdapter();
```

Returns the adapter already built, or a new `BInputAdapter` for this
object. `BAdapterIO` owns that pointer and deletes it. The new object's
`Write()` calls `BackWrite()`.

Source: `src/kanso/kits/media/AdapterIO.cpp:422`

### SeekRequested

```cpp
virtual status_t SeekRequested(off_t position);
```

Returns `B_ERROR`. `position` is ignored. A subclass that can reposition
a stream overrides this, performs the reposition, and calls
`SeekCompleted()` so `Seek()` can continue. The base result makes the
streaming seek path in `Seek()` return `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/AdapterIO.cpp:434`

### BackWrite

```cpp
ssize_t BackWrite(const void* buffer, size_t size);
```

Appends `buffer` at the back position of the inner buffer and advances
that position by the inner write's return value. Returns that value.
`BInputAdapter::Write()` is a call to this method.

Source: `src/kanso/kits/media/AdapterIO.cpp:442`
