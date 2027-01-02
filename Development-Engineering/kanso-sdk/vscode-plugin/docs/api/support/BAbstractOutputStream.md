# BAbstractOutputStream

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

`BCompressionAlgorithm::BAbstractOutputStream` takes bytes in `Write()`,
runs them through `ProcessData()`, and pushes the result to a target
`BDataIO`. zlib's compressing and decompressing output streams derive from
it. Call `Init()` before the first `Write()`. The stream does not own the
target. The destructor does not flush and does not delete the target, so
bytes still in `fBuffer` are dropped unless a subclass destructor calls
`Flush()` first. zlib's compressing stream does that. Its decompressing
stream does not.

`Read()` stays `BDataIO::Read()`, which returns `B_NOT_SUPPORTED`.

## Methods

### Constructor

```cpp
BAbstractOutputStream(BDataIO* output);
```

Stores `output`. It is not checked for `NULL`. A `NULL` target crashes on
the first write that has to push the internal buffer. The destructor does
nothing beyond freeing that buffer.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:231`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Returns 0 when `size` is 0. Otherwise it calls `ProcessData()` while the
internal buffer has room, then writes that buffer to the target when it is
full. A full buffer that is also empty (`fBufferSize == 0`, which is the
same thing when the capacity is 0) returns `B_ERROR`.

The return is how many input bytes were consumed, which can be less than
`size`. A target `Write()` of 0 stops the loop and returns that short
count. A negative target write, or an error from `ProcessData()`, is
returned instead of the count, so bytes already consumed in this call are
not reported. A `ProcessData()` that returns `B_OK` and consumes and
produces nothing, while the internal buffer still has room, does not
return.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:246`

### Flush

```cpp
virtual status_t Flush();
```

Pulls `FlushPendingData()` into the free part of the internal buffer, then
writes that buffer with `WriteExactly` and sets the size back to 0. It
stops asking for more when a flush produces fewer bytes than the free
space, or when the buffer is empty. It then calls `Flush()` on the target
and returns that status. An error from `FlushPendingData()` or from
`WriteExactly` is returned immediately.

A flush that always fills every free byte does not end. That is the signal
the subclass uses for "more output is waiting".

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:296`
