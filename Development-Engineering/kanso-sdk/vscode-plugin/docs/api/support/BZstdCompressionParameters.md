# BZstdCompressionParameters

- Header: `<ZstdCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Level and buffer size stored for a zstd compress. `BZstdCompressionAlgorithm`
in this tree never reads them: every method on that class returns
`B_NOT_SUPPORTED` because `ZSTD_ENABLED` is not defined. The values sit in
this object until a build turns that code on.

The level constants are `B_ZSTD_COMPRESSION_NONE` (0),
`B_ZSTD_COMPRESSION_FASTEST` (1), `B_ZSTD_COMPRESSION_BEST` (22), and
`B_ZSTD_COMPRESSION_DEFAULT` (4). `SetCompressionLevel()` does not clamp to
that range.

## Methods

### Constructor

```cpp
BZstdCompressionParameters(int compressionLevel = B_ZSTD_COMPRESSION_DEFAULT);
```

Stores `compressionLevel` and a buffer size of 4096. The destructor does
nothing. 4096 is inside the range `SetBufferSize()` keeps.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:48`

### CompressionLevel

```cpp
int32 CompressionLevel() const;
```

Returns the stored level, including a value outside 0..22.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:64`

### SetCompressionLevel

```cpp
void SetCompressionLevel(int32 level);
```

Stores `level` with no clamp and no error.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:70`

### BufferSize

```cpp
size_t BufferSize() const;
```

Returns the stored buffer size. The default is 4096. The algorithm class
does not read it in this build.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:77`

### SetBufferSize

```cpp
void SetBufferSize(size_t size);
```

Stores `size` clamped to 1024 through 1 MiB. A smaller value becomes 1024
and a larger value becomes 1 MiB. `BufferSize()` returns the clamped value.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:84`
