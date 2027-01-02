# BZlibCompressionParameters

- Header: `<ZlibCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Settings for a zlib compress. `BZlibCompressionAlgorithm` reads them when it
creates a compressing stream or calls `CompressBuffer()`. A stream copies
the values at creation. Changing this object later does not change that
stream. `CompressBuffer()` reads the level only. The gzip flag and the
buffer size are ignored there.

The level constants in the header are `B_ZLIB_COMPRESSION_NONE` (0),
`B_ZLIB_COMPRESSION_FASTEST` (1), `B_ZLIB_COMPRESSION_BEST` (9), and
`B_ZLIB_COMPRESSION_DEFAULT` (-1). This class stores any `int32`. zlib
rejects a level outside 0..9 and -1 when the algorithm initializes a stream
or compresses a buffer, and that comes back as `B_BAD_VALUE`.

## Methods

### Constructor

```cpp
BZlibCompressionParameters(int compressionLevel = B_ZLIB_COMPRESSION_DEFAULT);
```

Stores `compressionLevel`, a buffer size of 4096, and gzip off. The
destructor does nothing. The buffer size is not run through the clamp, but
4096 is inside the range `SetBufferSize()` allows.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:43`

### CompressionLevel

```cpp
int32 CompressionLevel() const;
```

Returns the stored level. It is not checked against zlib's range.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:60`

### SetCompressionLevel

```cpp
void SetCompressionLevel(int32 level);
```

Stores `level` with no clamp and no error. The next stream or
`CompressBuffer()` that reads this object passes it to zlib.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:67`

### BufferSize

```cpp
size_t BufferSize() const;
```

Returns the stream buffer size. Compressing streams pass it to
`BAbstractStream::Init()`. `CompressBuffer()` does not read it. The default
is 4096.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:74`

### SetBufferSize

```cpp
void SetBufferSize(size_t size);
```

Stores `size` clamped to the range 1024 through 1 MiB. A smaller value
becomes 1024. A larger value becomes 1 MiB. `BufferSize()` then returns the
clamped value, not the value that was passed.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:81`

### IsGzipFormat

```cpp
bool IsGzipFormat() const;
```

Returns whether compressing streams should write a gzip wrapper. The default
is false, which is a zlib wrapper. `CompressBuffer()` does not read this
flag.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:88`

### SetGzipFormat

```cpp
void SetGzipFormat(bool gzipFormat);
```

Stores the flag. A compressing stream passes true to `deflateInit2` as
window bits plus 16, which is gzip. It does not set a gzip file name, a
comment, or a modification time. False is a zlib wrapper. Decompressing
streams detect zlib or gzip on their own and do not read this object.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:95`
