# BZstdCompressionAlgorithm

- Header: `<ZstdCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The zstd entry point next to `BZlibCompressionAlgorithm`. In this tree none
of the methods compress or decompress. Every one returns `B_NOT_SUPPORTED`.

`ZstdCompressionAlgorithm.cpp` calls libzstd only inside `#ifdef
ZSTD_ENABLED`. `src/kanso/kits/support/CMakeLists.txt` does not define that
macro, and no other CMake file in this commit does. The support-kit
`flags.make` in the local `build/` tree has an empty `CXX_DEFINES`. The
object files there and under `build-guest/` implement each method as
`return B_NOT_SUPPORTED` (`0xffffffa1`, which is `-EOPNOTSUPP`). They do not
reference a `ZSTD_*` symbol. 

`BZstdCompressionParameters` and `BZstdDecompressionParameters` still store
a level and a buffer size. Nothing in this algorithm reads them while the
macro is off. `_stream` is not written. The arguments are ignored.

## Methods

### Constructor

```cpp
BZstdCompressionAlgorithm();
```

Does nothing. The destructor does nothing.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:306`

### CreateCompressingInputStream

```cpp
virtual status_t CreateCompressingInputStream(BDataIO* input,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. Does not read `input` or `parameters` and does
not set `_stream`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:319`

### CreateCompressingOutputStream

```cpp
virtual status_t CreateCompressingOutputStream(BDataIO* output,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. Does not read `output` or `parameters` and does
not set `_stream`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:332`

### CreateDecompressingInputStream

```cpp
virtual status_t CreateDecompressingInputStream(BDataIO* input,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. Does not read `input` or `parameters` and does
not set `_stream`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:346`

### CreateDecompressingOutputStream

```cpp
virtual status_t CreateDecompressingOutputStream(BDataIO* output,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. Does not read `output` or `parameters` and does
not set `_stream`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:359`

### CompressBuffer

```cpp
virtual status_t CompressBuffer(const iovec& input, iovec& output,
	const BCompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Returns `B_NOT_SUPPORTED`. Does not read the buffers, the level, or
`scratch`, and does not change `output.iov_len`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:371`

### DecompressBuffer

```cpp
virtual status_t DecompressBuffer(const iovec& input, iovec& output,
	const BDecompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Returns `B_NOT_SUPPORTED`. Does not read the buffers, `parameters`, or
`scratch`, and does not change `output.iov_len`.

Source: `src/kanso/kits/support/ZstdCompressionAlgorithm.cpp:396`
