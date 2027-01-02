# BCompressionParameters

- Header: `<CompressionAlgorithm.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Empty base for compressor settings. `BZlibCompressionParameters` and
`BZstdCompressionParameters` derive from it. An algorithm takes a pointer to
this type and casts it to its own subclass. For
`BZlibCompressionAlgorithm` a `NULL` pointer and a pointer to this base both mean
its defaults, and that is not an error. `BZstdCompressionAlgorithm` returns
`B_NOT_SUPPORTED` on Kanso and does not look at the pointer.

## Methods

### Constructor

```cpp
BCompressionParameters();
```

Does nothing. The destructor is virtual and does nothing.

Source: `src/kanso/kits/support/CompressionAlgorithm.cpp:18`
