# BBufferGroup

- Header: `<BufferGroup.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A set of `BBuffer` objects checked out with a semaphore. The group owns the
objects. `RequestBuffer()` lends one. Recycling it returns the lend. The
destructor deletes every buffer in the group, checked out or not.

The media server answers `SERVER_REGISTER_BUFFER` and
`SERVER_GET_SHARED_BUFFER_AREA` with `B_NOT_SUPPORTED`. `BBuffer`'s
constructor returns before it has data when registration fails, and
`AddBuffer()` then fails. A group built from a size or from buffer ids
therefore fails `InitCheck()`. The empty constructor can still succeed. The
buffer list is private to this process.

## Methods

### Constructor

```cpp
BBufferGroup(size_t size, int32 count = …, uint32 placement = …, uint32 lock = …);
BBufferGroup();
BBufferGroup(int32 count, const media_buffer_id* buffers);
```

All three call `_Init()`. That creates a semaphore at count 0 and gets the
process-private buffer list. If either fails, `InitCheck()` is that error
and the rest of the constructor returns. The default count is 3, the default
placement is `B_ANY_ADDRESS`, and the default lock is `B_FULL_LOCK`.

The size constructor rounds each buffer up to 64 bytes, allocates one
cloneable area, and calls `AddBuffer()` once per buffer with the caller's
`size` as the logical size. A placement other than `B_ANY_ADDRESS` or
`B_ANY_KERNEL_ADDRESS` is replaced with `B_ANY_ADDRESS`. The area is deleted
before the constructor returns. The buffers are supposed to have cloned it.
They do not, because buffer registration is rejected, so `AddBuffer()` fails
on the first buffer, `InitCheck()` is `B_ERROR`, and no buffer is kept. A
negative `count` is multiplied as a `size_t`, so the area request is huge.

The empty constructor leaves a group with no buffers and `InitCheck()`
`B_OK` when `_Init()` worked.

The id constructor does not clear the `buffer_clone_info` before writing
`buffers[i]`. It then `AddBuffer()`s that info. Registration fails the same
way, so `InitCheck()` is `B_ERROR`. A `NULL` `buffers` pointer is not
checked.

Source: `src/kanso/kits/media/BufferGroup.cpp:40`, `src/kanso/kits/media/BufferGroup.cpp:95`, `src/kanso/kits/media/BufferGroup.cpp:106`

### InitCheck

```cpp
status_t InitCheck();
```

Returns the status stored by the constructor or by the last failed step
inside it. `B_OK` means the semaphore and the buffer list exist. It does
not mean any buffer was added. The size and id constructors store the
`AddBuffer()` error here.

Source: `src/kanso/kits/media/BufferGroup.cpp:139`

### AddBuffer

```cpp
status_t AddBuffer(const buffer_clone_info& info, BBuffer** _buffer = …);
```

`B_NO_INIT` when `InitCheck()` is not `B_OK`. Otherwise the list creates a
`BBuffer`. Today that object's `Data()` stays `NULL` because
`SERVER_REGISTER_BUFFER` is `B_NOT_SUPPORTED`, and this returns `B_ERROR`.
The group count is not increased.

When registration does produce data, the buffer is appended, the reclaim
semaphore is released once, and `*_buffer` is set when the pointer is not
`NULL`. The list holds at most 2047 buffers and then returns
`B_MEDIA_TOO_MANY_BUFFERS`. An id already present in this group is
`B_ERROR`. Id 0 skips that check. A negative id is `B_BAD_VALUE`.

Source: `src/kanso/kits/media/BufferGroup.cpp:147`

### RequestBuffer

```cpp
BBuffer* RequestBuffer(size_t size, bigtime_t timeout = …);
status_t RequestBuffer(BBuffer* buffer, bigtime_t timeout = …);
```

Both return `NULL` or `B_NO_INIT` when `InitCheck()` is not `B_OK`. The
size form also returns `NULL` when `size` is 0 or less. The pointer form
returns `B_BAD_VALUE` when `buffer` is `NULL`.

The list waits on this group's reclaim semaphore for a reclaimed buffer.
The size form needs `SizeAvailable()` of at least `size`. The pointer form
needs that exact object. The default timeout is `B_INFINITE_TIMEOUT`, passed
as a relative timeout, which this kernel treats as no deadline. A timeout
less than or equal to 0 does not wait.

The search takes one semaphore credit, then two, and so on, up to the group
count, skipping buffers that do not match. If none match, the credits are
put back and the status is `B_ERROR`. A request larger than every buffer
still waits until it has taken as many credits as the group has buffers,
then returns `B_ERROR`. On success the buffer is marked not reclaimed and
the same id is marked requested in every other group. The size form returns
the pointer or `NULL`, and stores the status for `RequestError()`. The
pointer form returns that status.

Source: `src/kanso/kits/media/BufferGroup.cpp:164`, `src/kanso/kits/media/BufferGroup.cpp:182`

### RequestError

```cpp
status_t RequestError();
```

Returns the status from the last `RequestBuffer()` on this object.
`B_NO_INIT` when the group did not initialize. The constructor sets it to
`B_ERROR` before any request.

Source: `src/kanso/kits/media/BufferGroup.cpp:200`

### CountBuffers

```cpp
status_t CountBuffers(int32* _count);
```

Writes the number of successful `AddBuffer()` calls and returns `B_OK`.
`B_NO_INIT` when the group did not initialize. `_count` is not checked for
`NULL`. The count is not decreased when the group is destroyed.

Source: `src/kanso/kits/media/BufferGroup.cpp:210`

### GetBufferList

```cpp
status_t GetBufferList(int32 bufferCount, BBuffer** _buffers);
```

`B_NO_INIT` when the group did not initialize. `B_BAD_VALUE` when
`bufferCount` is less than or equal to 0 or greater than the group count.
Otherwise it copies that many `BBuffer*` from this group into `_buffers` and
returns `B_OK`, or `B_ERROR` when the list lock fails or fewer entries
exist. `_buffers` is not checked for `NULL`. Checked-out buffers are
included. The order is the list order, not a guaranteed creation order.

Source: `src/kanso/kits/media/BufferGroup.cpp:222`

### WaitForBuffers

```cpp
status_t WaitForBuffers();
```

`B_NO_INIT` when the group did not initialize. A negative count is
`B_BAD_VALUE`. A count of 0 returns `B_OK`. Otherwise it acquires the
reclaim semaphore once, with no timeout, and releases that credit again.
`B_INTERRUPTED` retries the acquire. The call returns when at least one
buffer of the group is already reclaimed, or as soon as one becomes
reclaimed. It does not take the buffer. It does not wait for every buffer.

Source: `src/kanso/kits/media/BufferGroup.cpp:236`

### ReclaimAllBuffers

```cpp
status_t ReclaimAllBuffers();
```

`B_NO_INIT` when the group did not initialize. A negative count is
`B_BAD_VALUE`. A count of 0 returns `B_OK`. Otherwise it tries to acquire
`fBufferCount` credits with a relative timeout of 0, so it does not wait.
If that many credits are already present, it releases them and returns
`B_OK`. If not, it returns the acquire error and changes nothing. It does
not take buffers back from whoever checked them out.

Source: `src/kanso/kits/media/BufferGroup.cpp:268`
