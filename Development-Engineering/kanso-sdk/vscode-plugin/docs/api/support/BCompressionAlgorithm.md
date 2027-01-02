# BCompressionAlgorithm

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base for a compressor. `BZlibCompressionAlgorithm` and
`BZstdCompressionAlgorithm` are the subclasses in this kit. The base has no
fields and does not lock. Every method returns `B_NOT_SUPPORTED` and does
not touch its arguments. A stream out-parameter is left as the caller
passed it.

The nested classes `BAbstractStream`, `BAbstractInputStream`, and
`BAbstractOutputStream` are the buffer loop a subclass stream can sit on.
They are separate pages.

## Methods

### Constructor

```cpp
BCompressionAlgorithm();
```

Does nothing. The destructor is virtual and does nothing, so a subclass can
be deleted through this type.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:44`

### CreateCompressingInputStream

```cpp
virtual status_t CreateCompressingInputStream(BDataIO* input,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. `input` and `parameters` are ignored. `_stream`
is not set.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:55`

### CreateCompressingOutputStream

```cpp
virtual status_t CreateCompressingOutputStream(BDataIO* output,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. `output` and `parameters` are ignored. `_stream`
is not set.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:63`

### CreateDecompressingInputStream

```cpp
virtual status_t CreateDecompressingInputStream(BDataIO* input,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. `input` and `parameters` are ignored. `_stream`
is not set.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:71`

### CreateDecompressingOutputStream

```cpp
virtual status_t CreateDecompressingOutputStream(BDataIO* output,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns `B_NOT_SUPPORTED`. `output` and `parameters` are ignored. `_stream`
is not set.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:79`

### CompressBuffer

```cpp
virtual status_t CompressBuffer(const iovec& input, iovec& output,
	const BCompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Returns `B_NOT_SUPPORTED`. The buffers, `parameters`, and `scratch` are
ignored. `output.iov_len` is not changed.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:87`

### DecompressBuffer

```cpp
virtual status_t DecompressBuffer(const iovec& input, iovec& output,
	const BDecompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Returns `B_NOT_SUPPORTED`. The buffers, `parameters`, and `scratch` are
ignored. `output.iov_len` is not changed.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:95`
