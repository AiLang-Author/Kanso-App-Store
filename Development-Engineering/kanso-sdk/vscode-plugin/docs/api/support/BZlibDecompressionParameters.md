# BZlibDecompressionParameters

- Header: `<ZlibCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Buffer size for a zlib decompressing stream. That is the only setting.
`BZlibCompressionAlgorithm::DecompressBuffer()` does not read this object.
The stream format is not selected here: decompressing streams ask zlib to
accept either a zlib header or a gzip header.

## Methods

### Constructor

```cpp
BZlibDecompressionParameters();
```

Stores a buffer size of 4096. The destructor does nothing.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:103`

### BufferSize

```cpp
size_t BufferSize() const;
```

Returns the size a decompressing stream passes to
`BAbstractStream::Init()`. The default is 4096.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:117`

### SetBufferSize

```cpp
void SetBufferSize(size_t size);
```

Stores `size` clamped to 1024 through 1 MiB. A smaller value becomes 1024
and a larger value becomes 1 MiB. `BufferSize()` returns the clamped value.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:124`
