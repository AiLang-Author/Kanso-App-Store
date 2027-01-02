# BSmallBuffer

- Header: `<Buffer.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BBuffer` subclass whose only constructor stops in the debugger. The base `BBuffer` constructor treats area 0 and buffer id 0 as the small-buffer case and returns before registering anything, so this object has no data pointer and no buffer id.

## Methods

### Constructor

```cpp
BSmallBuffer();
```

Passes a zeroed `buffer_clone_info` to `BBuffer`. That base constructor returns immediately because both the area and the buffer id are 0. This constructor then prints `UNIMPLEMENTED` and calls `debugger("BSmallBuffer::BSmallBuffer called")`. `debugger()` raises `SIGTRAP` unless the debugger is disabled.

Source: `src/kanso/kits/media/Buffer.cpp:327`

### SmallBufferSizeLimit

```cpp
static size_t SmallBufferSizeLimit();
```

Returns 64. Nothing in the constructor reads this value.

Source: `src/kanso/kits/media/Buffer.cpp:337`
