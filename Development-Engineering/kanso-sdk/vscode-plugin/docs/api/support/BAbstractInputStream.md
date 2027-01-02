# BAbstractInputStream

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

`BCompressionAlgorithm::BAbstractInputStream` reads a source `BDataIO` and
returns transformed bytes from `Read()`. zlib's compressing and
decompressing input streams derive from it. Call `BAbstractStream::Init()`
before the first `Read()`. The stream does not own `input` and the
destructor does not delete it or flush. `Write()` stays the base
`BDataIO::Write()`, which returns `B_NOT_SUPPORTED`.

`Read()` feeds `ProcessData()` from an internal buffer. The subclass has to
consume or produce at least one byte on `B_OK`, or return an error. This
class does not enforce that.

## Methods

### Constructor

```cpp
BAbstractInputStream(BDataIO* input);
```

Stores `input` and clears the end-of-input flags. `input` is not checked
for `NULL`. A `NULL` source crashes on the first read that needs bytes.
The destructor does nothing beyond `BAbstractStream`, which frees the
internal buffer.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:135`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Returns 0 when `size` is 0. Otherwise it fills `buffer` until `size` bytes
are produced, the source ends, or something fails.

While the internal buffer still holds bytes, it calls `ProcessData()` and
keeps those bytes at `fBuffer + fBufferOffset`. It does not compact them to
the front. When the internal buffer is empty it reads from `input` into
that buffer. A negative read is returned as-is. A 0 read marks end of
input. At end of input, if the caller still has room and a flush has not
already produced a short count, it calls `FlushPendingData()` once. A flush
that fills the whole remaining space leaves the flush pending for the next
`Read()`.

The return is the number of bytes produced, or a negative status. A status
from `ProcessData()`, `FlushPendingData()`, or the source replaces any
count already produced in this call. The caller cannot tell how much of
`buffer` was written.

The block that would return `B_ERROR` when the internal buffer is full and
nothing was consumed is unreachable. `ProcessData()` is only called while
`fBufferSize > 0`, and that branch always `continue`s. A full buffer that
`ProcessData()` will not consume, with both counts left at 0 and status
`B_OK`, loops in `Read()` and never hits that `B_ERROR`.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:152`
