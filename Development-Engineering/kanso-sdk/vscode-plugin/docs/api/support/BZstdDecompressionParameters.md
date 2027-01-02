# BZstdDecompressionParameters

- Header: `<ZstdCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Buffer size stored for a zstd decompress. There is no level and no format
flag. `BZstdCompressionAlgorithm` does not read this object in this tree.
Its decompress methods return `B_NOT_SUPPORTED` because `ZSTD_ENABLED` is
not defined for the support kit.

## Methods

### Constructor

```cpp
BZstdDecompressionParameters();
```

Stores a buffer size of 4096. The destructor does nothing.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:94`

### BufferSize

```cpp
size_t BufferSize() const;
```

Returns the stored size. The default is 4096.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:108`

### SetBufferSize

```cpp
void SetBufferSize(size_t size);
```

Stores `size` clamped to 1024 through 1 MiB. A smaller value becomes 1024
and a larger value becomes 1 MiB. `BufferSize()` returns the clamped value.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:115`
