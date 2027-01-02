# BDecompressionParameters

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Empty base for decompressor settings. `BZlibDecompressionParameters` and
`BZstdDecompressionParameters` derive from it. A decompress method takes a
pointer to this type. `NULL`, or a pointer that is not the algorithm's own
subclass, means the defaults. zlib's `DecompressBuffer()` does not read the
pointer at all.

## Methods

### Constructor

```cpp
BDecompressionParameters();
```

Does nothing. The destructor is virtual and does nothing.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:31`
