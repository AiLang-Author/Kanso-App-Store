# BMediaEncoder

- Header: `<MediaEncoder.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Picks an encoder add-on and pushes encoded chunks out through
`WriteChunk()`. A subclass receives those chunks. `Encode()` feeds raw
frames to the add-on. The add-on calls back into `WriteChunk()` for each
encoded piece. `BMediaBufferEncoder` is a different class and is not
covered here.

The encoder plug-in owns the chunk writer created by a successful attach.
`ReleaseEncoder()`, used by `SetTo()` and the destructor, deletes the
plug-in and that writer.

## Methods

### Constructor

```cpp
BMediaEncoder();
BMediaEncoder(const media_format* outputFormat);
BMediaEncoder(const media_codec_info* info);
```

The default constructor stores no plug-in and sets `InitCheck()` to
`B_NO_INIT`. The other two do the same and then call the matching
`SetTo()`. See `SetTo()` for what a `NULL` argument does, and for the
format constructor leaving `InitCheck()` at `B_NO_INIT` after success.

Source: `src/kanso/kits/media/MediaEncoder.cpp:23`, `src/kanso/kits/media/MediaEncoder.cpp:32`, `src/kanso/kits/media/MediaEncoder.cpp:42`

### Destructor

```cpp
virtual ~BMediaEncoder();
```

Releases the plug-in. A `NULL` plug-in is ignored. `InitCheck()` is left
at `B_NO_INIT` because release always stores that status.

Source: `src/kanso/kits/media/MediaEncoder.cpp:53`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the stored status. The codec `SetTo()` stores `B_OK` on success.
The format `SetTo()` returns `B_OK` on success and does not store it, so
this method stays `B_NO_INIT` after that call. `Encode()` looks at the
plug-in pointer, not at this status.

Source: `src/kanso/kits/media/MediaEncoder.cpp:61`

### SetTo

```cpp
status_t SetTo(const media_format* outputFormat);
status_t SetTo(const media_codec_info* info);
```

Both overloads release any plug-in first, which stores `B_NO_INIT`.

The format overload returns that `B_NO_INIT` when `outputFormat` is
`NULL`. Otherwise it copies `*outputFormat` and asks the plug-in manager
for an encoder for that format. When the plug-in exists and the create
status is `B_OK`, it attaches a chunk writer that calls this object's
`WriteChunk()`. If attach returns `B_OK`, this overload returns `B_OK`
and leaves `InitCheck()` at `B_NO_INIT`. Any other outcome releases the
plug-in again, stores the error, and returns it.

The codec overload passes `info` to the plug-in manager, which reads
`info->id` and `info->pretty_name`. A `NULL` `info` crashes there. On
success it stores `B_OK` and returns `B_OK`. On failure it releases the
plug-in, stores the error, and returns it. The `flags` argument of that
manager call is `0` and the manager does not read it.

Source: `src/kanso/kits/media/MediaEncoder.cpp:68`, `src/kanso/kits/media/MediaEncoder.cpp:92`

### SetFormat

```cpp
status_t SetFormat(media_format* inputFormat, media_format* outputFormat, media_file_format* fileFormat = NULL);
```

With no plug-in, returns `B_NO_INIT`. When `outputFormat` is not `NULL`
it calls `SetTo(outputFormat)` and ignores that status. It then calls
the plug-in's `SetUp(inputFormat)`. `fileFormat` is not read.

If that `SetTo()` fails, the plug-in pointer is `NULL` and `SetUp()` is
still called, which crashes. A successful format `SetTo()` leaves
`InitCheck()` at `B_NO_INIT` even though `SetUp()` then runs. `SetUp()`
is pure virtual on the encoder base, so a `NULL` `inputFormat` is the
add-on's problem.

Source: `src/kanso/kits/media/MediaEncoder.cpp:113`

### Encode

```cpp
status_t Encode(const void* buffer, int64 frameCount, media_encode_info* info);
```

With no plug-in, returns `B_NO_INIT`. Otherwise forwards the three
arguments to the plug-in's `Encode()`. Encoded output comes back through
`WriteChunk()`. The pointers are not checked here. This method does not
look at `InitCheck()`, so it can run after a successful format `SetTo()`
whose stored status is still `B_NO_INIT`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:132`

### GetEncodeParameters

```cpp
status_t GetEncodeParameters(encode_parameters* parameters) const;
```

With no plug-in, returns `B_NO_INIT`. Otherwise forwards to the plug-in.
The encoder base returns `B_NOT_SUPPORTED` and does not write
`parameters`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:145`

### SetEncodeParameters

```cpp
status_t SetEncodeParameters(encode_parameters* parameters);
```

With no plug-in, returns `B_NO_INIT`. Otherwise forwards to the plug-in.
The encoder base returns `B_NOT_SUPPORTED` and does not read
`parameters`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:157`

### WriteChunk

```cpp
virtual status_t WriteChunk(const void* buffer, size_t size, media_encode_info* info);
```

Pure virtual. There is no body in this class. A successful `SetTo()`
installs a writer that calls this method when the plug-in emits an
encoded chunk. The subclass consumes `buffer` for this call only. The
private `write_chunk` function is the same callback with a `NULL` class
pointer rejected as `B_BAD_VALUE`.

Source: `src/kanso/libs/include/kanso/media/MediaEncoder.h:46`

### AddTrackInfo

```cpp
virtual status_t AddTrackInfo(uint32 code, const char* data, size_t size);
```

Not pure. With no plug-in, returns `B_NO_INIT`. Otherwise forwards
`code`, `data`, and `size` to the plug-in. The plug-in's fourth argument,
`flags`, stays `0`. The encoder base returns `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:173`
