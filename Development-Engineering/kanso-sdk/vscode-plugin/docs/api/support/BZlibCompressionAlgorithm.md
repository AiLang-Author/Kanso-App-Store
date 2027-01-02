# BZlibCompressionAlgorithm

- Header: `<ZlibCompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Stateless zlib compressor and decompressor. Settings live in
`BZlibCompressionParameters` or `BZlibDecompressionParameters`, passed into
each call. The object itself has no fields. It does not lock.

The support kit is not built with `_KERNEL_MODE` or `_BOOT_MODE`
(`src/kanso/kits/support/CMakeLists.txt` adds neither). Compressing streams
and `CompressBuffer()` therefore call zlib. Decompressing streams and
`DecompressBuffer()` call zlib in every build of this file. The object in
the local `build/` tree references `deflate`, `inflate`, `compress2`, and
`uncompress`.

A `NULL` parameters pointer, or a parameters object that is not the zlib
subclass, selects the defaults: level `B_ZLIB_COMPRESSION_DEFAULT` (-1),
zlib wrapper rather than gzip, and a 4096-byte stream buffer. That is not
an error. The caller owns the `BDataIO` passed in. On success the caller
also owns the new stream and must `delete` it. The stream does not delete
that `BDataIO`.

## Methods

### Constructor

```cpp
BZlibCompressionAlgorithm();
```

Does nothing. The destructor does nothing. Streams already created keep
working after the algorithm object is destroyed, because they do not point
back at it.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:312`

### CreateCompressingInputStream

```cpp
virtual status_t CreateCompressingInputStream(BDataIO* input,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns a stream whose `Read()` pulls plain bytes from `input` and produces
zlib or gzip. `input` is not checked for `NULL`. A `NULL` input fails later,
inside the first read.

`parameters` is `dynamic_cast` to `BZlibCompressionParameters`. The level,
the gzip flag, and the buffer size are copied during creation. Changing the
parameters object afterwards does not affect the stream. Gzip uses zlib's
window size plus 16 (`deflateInit2`). The stream's destructor calls
`Flush()` on the base input stream, which does not finish the zlib state.
Read until `Read()` returns 0 to get the trailer. The finish uses
`Z_FINISH`.

On success `_stream` is the new object and the return is `B_OK`. On failure
`_stream` is left unchanged and the new object is deleted. Allocation
failure is `B_NO_MEMORY`. A zlib init error is translated as in
`CompressBuffer()`.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:325`

### CreateCompressingOutputStream

```cpp
virtual status_t CreateCompressingOutputStream(BDataIO* output,
	const BCompressionParameters* parameters, BDataIO*& _stream);
```

Returns a stream whose `Write()` compresses into `output`. Same parameters,
ownership, and error rules as `CreateCompressingInputStream()`. `output` is
not checked for `NULL`.

The last bytes stay in the buffer until `Flush()`, or until the stream is
destroyed. Destruction of a compressing stream calls `Flush()`, which ends
the zlib stream with `Z_FINISH` and writes the trailer. `Flush()` on the
target is called from that. A second `Flush()` after a finished stream is
`B_OK` when zlib reports `Z_STREAM_END` with no input left.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:338`

### CreateDecompressingInputStream

```cpp
virtual status_t CreateDecompressingInputStream(BDataIO* input,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns a stream whose `Read()` pulls compressed bytes from `input` and
produces plain bytes. `parameters` is `dynamic_cast` to
`BZlibDecompressionParameters` and only the buffer size is used. The wrapper
is chosen by zlib: `inflateInit2` is called with window size 32 plus the
default, which accepts a zlib header or a gzip header. The level and the
gzip flag on a compression-parameters object are not visible here.

This method is outside the `#ifdef` that disables compression in kernel and
boot builds, so it is compiled even there. Ownership and the `NULL` input
rule match the compressing input stream. The destructor does not flush,
because decompression does not ask for a final flush. Read until 0 to drain
one zlib or gzip member. zlib's `inflate` stops at the end of that member.
If bytes are still left in the input, `Z_STREAM_END` with a non-zero
`avail_in` is returned as `B_BAD_DATA`. A second gzip member is that case.
It is not decoded.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:351`

### CreateDecompressingOutputStream

```cpp
virtual status_t CreateDecompressingOutputStream(BDataIO* output,
	const BDecompressionParameters* parameters, BDataIO*& _stream);
```

Returns a stream whose `Write()` decompresses into `output`. Same header
detection and buffer-size rule as `CreateDecompressingInputStream()`. The
destructor does not flush. Bytes still sitting in the stream buffer are
dropped unless the caller calls `Flush()` first. `Flush()` asks zlib to
finish and then writes the buffer with `WriteExactly`.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:360`

### CompressBuffer

```cpp
virtual status_t CompressBuffer(const iovec& input, iovec& output,
	const BCompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Compresses one buffer with `compress2`. Set `output.iov_len` to the capacity
of `output.iov_base` before the call. On `B_OK`, `output.iov_len` becomes
the number of compressed bytes. On any other status it is left as it was.

Only the compression level is read, and only when `parameters` is a
`BZlibCompressionParameters`. The gzip flag, the buffer size, and `scratch`
are ignored. The result is a zlib wrapper, not gzip. A level zlib rejects
comes back as `B_BAD_VALUE`. A short output buffer is `B_BUFFER_OVERFLOW`.

The translation of zlib's codes is: `Z_STREAM_ERROR` and `Z_VERSION_ERROR`
to `B_BAD_VALUE`, `Z_DATA_ERROR` to `B_BAD_DATA`, `Z_MEM_ERROR` to
`B_NO_MEMORY`, `Z_BUF_ERROR` to `B_BUFFER_OVERFLOW`, `Z_ERRNO` to `-errno`,
and `Z_STREAM_END`, `Z_NEED_DICT`, and anything else to `B_ERROR`.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:369`

### DecompressBuffer

```cpp
virtual status_t DecompressBuffer(const iovec& input, iovec& output,
	const BDecompressionParameters* parameters = NULL, iovec* scratch = NULL);
```

Decompresses one buffer with `uncompress`. Set `output.iov_len` to the
capacity first. On `B_OK` it becomes the plain size. On failure it is left
unchanged, including when zlib has already written a prefix into the buffer
because the capacity was short (`Z_BUF_ERROR`, returned as
`B_BUFFER_OVERFLOW`). `parameters` and `scratch` are not read. `uncompress`
is documented for a zlib wrapper and has no window-bits argument. The
decompressing streams pass `32 + MAX_WBITS` so they can accept gzip. This
call cannot. Its zlib status is translated the same way as
`CompressBuffer()`.

Source: `src/kanso/kits/support/ZlibCompressionAlgorithm.cpp:394`
