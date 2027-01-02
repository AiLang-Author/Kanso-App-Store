# BAbstractStream

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

`BCompressionAlgorithm::BAbstractStream` is the buffer under a compressing
or decompressing `BDataIO`. It is not used on its own. Subclasses are
`BAbstractInputStream` and `BAbstractOutputStream`, and those are what zlib
and zstd derive from. Call `Init()` before any read or write. Until then
`fBuffer` is `NULL` and the capacity is 0.

`ProcessData()` and `FlushPendingData()` are pure virtual. The header's
comment on `ProcessData()` requires it to consume at least one input byte,
or produce at least one output byte, or return an error. The base class
does not check that. A `B_OK` return that leaves both counts at 0 makes
`Read()` or `Write()` loop without returning.

The protected fields are `fBuffer`, `fBufferCapacity`, `fBufferOffset`, and
`fBufferSize`. `Init()` allocates the buffer. The input and output streams
move the offset and the size. A subclass normally only implements the two
virtuals.

## Methods

### Constructor

```cpp
BAbstractStream();
```

Sets the buffer pointer to `NULL` and the capacity, offset, and size to 0.
The destructor frees `fBuffer` with `free()` and does not flush. It does
not delete a `BDataIO`. The input and output subclasses hold that pointer.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:105`

### Init

```cpp
status_t Init(size_t bufferSize);
```

`malloc`s `bufferSize` bytes into `fBuffer` and sets `fBufferCapacity` to
`bufferSize`, including when `malloc` returns `NULL`. Returns `B_OK` when
the pointer is not `NULL`, and `B_NO_MEMORY` when it is. A second call leaks
the previous block. A size of 0 is passed through to `malloc` as given.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:123`

### ProcessData

```cpp
virtual status_t ProcessData(const void* input, size_t inputSize,
	void* output, size_t outputSize, size_t& bytesConsumed,
	size_t& bytesProduced);
```

Pure virtual. There is no library body. On `B_OK` it has to
set both counts. The input and output streams use those counts only after
`B_OK`. They do not initialize the counts before the call. On an error they
return that status and ignore the counts, so bytes already produced in the
same `Read()` or `Write()` are not reported to the caller.

Source: `src/kanso/libs/include/kanso/support/CompressionAlgorithm.h:67`

### FlushPendingData

```cpp
virtual status_t FlushPendingData(void* output, size_t outputSize,
	size_t& bytesProduced);
```

Pure virtual. There is no library body. The input stream
calls it once it has seen the end of the source and the caller's buffer
still has room. The output stream's `Flush()` calls it to pull a trailer
into `fBuffer`. On `B_OK` the count has to be set. Producing fewer bytes
than the space that was offered is how the output `Flush()` decides it is
done.

Source: `src/kanso/libs/include/kanso/support/CompressionAlgorithm.h:73`
