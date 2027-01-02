# BMediaDecoder

- Header: `<MediaDecoder.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Picks a decoder add-on and pulls encoded chunks through `GetNextChunk()`.
A subclass supplies those chunks. `Decode()` asks the add-on to fill one
output buffer. The add-on calls back into `GetNextChunk()` for the next
encoded piece. `BMediaBufferDecoder` is a different class and is not
covered here.

The decoder plug-in owns the chunk provider created by a successful
`SetTo()`. Destroying the decoder deletes that provider.

## Methods

### Constructor

```cpp
BMediaDecoder();
BMediaDecoder(const media_format* in_format, const void* info = NULL, size_t info_size = 0);
BMediaDecoder(const media_codec_info* mci);
```

The default constructor stores no plug-in and sets `InitCheck()` to
`B_NO_INIT`. The other two do the same and then call the matching
`SetTo()`. `in_format` and `mci` are dereferenced. A `NULL` pointer on
either of those constructors crashes before a plug-in is chosen.

Source: `src/kanso/kits/media/MediaDecoder.cpp:16`, `src/kanso/kits/media/MediaDecoder.cpp:23`, `src/kanso/kits/media/MediaDecoder.cpp:33`

### Destructor

```cpp
virtual ~BMediaDecoder();
```

Destroys the current decoder plug-in. A `NULL` plug-in is ignored, so a
default object is safe to destroy. The plug-in's destructor deletes the
chunk provider.

Source: `src/kanso/kits/media/MediaDecoder.cpp:42`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the stored status. That is `B_NO_INIT` until a `SetTo()` succeeds,
and `B_NO_INIT` again after a `SetTo()` fails. The error from the plug-in
manager is the return value of `SetTo()`, not the value stored here.

Source: `src/kanso/kits/media/MediaDecoder.cpp:49`

### SetTo

```cpp
status_t SetTo(const media_format* in_format, const void* info = NULL, size_t info_size = 0);
status_t SetTo(const media_codec_info* mci);
```

Destroys any plug-in already held, then asks the plug-in manager for a new
one. The format overload passes `*in_format`. The codec overload passes
`*mci`. Either pointer being `NULL` crashes.

On a created plug-in it attaches a chunk provider that calls this object's
`GetNextChunk()`. The format overload then calls `SetInputFormat()` with
the same `info` and `info_size`. The codec overload does not set an input
format.

Success stores `B_OK` and returns `B_OK`. Failure destroys the plug-in,
stores `B_NO_INIT`, and returns the error from create, attach, or
`SetInputFormat()`. Attach fails with `B_NO_MEMORY` when the provider
cannot be allocated.

Source: `src/kanso/kits/media/MediaDecoder.cpp:56`, `src/kanso/kits/media/MediaDecoder.cpp:87`

### SetInputFormat

```cpp
status_t SetInputFormat(const media_format* in_format, const void* in_info = NULL, size_t in_size = 0);
```

Does not select a new plug-in. With no plug-in, returns `B_NO_INIT`.
Otherwise copies `*in_format` and calls the plug-in's `Setup()` with that
copy, `in_info`, and `in_size`. `in_format` is not checked for `NULL`.
`InitCheck()` is left unchanged.

Source: `src/kanso/kits/media/MediaDecoder.cpp:120`

### SetOutputFormat

```cpp
status_t SetOutputFormat(media_format* output_format);
```

With no plug-in, returns `B_NO_INIT`. Otherwise forwards to the plug-in's
`NegotiateOutputFormat()`. `output_format` is not checked here. The plug-in
is expected to rewrite wildcards in that struct to the format it will
produce. `InitCheck()` is left unchanged.

Source: `src/kanso/kits/media/MediaDecoder.cpp:139`

### Decode

```cpp
status_t Decode(void* out_buffer, int64* out_frameCount, media_header* out_mh, media_decode_info* info);
```

With no plug-in, returns `B_NO_INIT`. Otherwise forwards every argument to
the plug-in's `Decode()`. That call is what pulls chunks through
`GetNextChunk()`. This method does not check the output pointers.

Source: `src/kanso/kits/media/MediaDecoder.cpp:162`

### GetDecoderInfo

```cpp
status_t GetDecoderInfo(media_codec_info* out_info) const;
```

With no plug-in, returns `B_NO_INIT`. Otherwise asks the plug-in manager,
which calls the decoder's `GetCodecInfo()` and returns `B_OK`. `out_info`
is not checked for `NULL`. The manager does not write `id` or `sub_id`
after `GetCodecInfo()` returns.

Source: `src/kanso/kits/media/MediaDecoder.cpp:175`

### GetNextChunk

```cpp
virtual status_t GetNextChunk(const void** chunkData, size_t* chunkLen, media_header* mh);
```

Pure virtual. There is no body in this class. A successful `SetTo()`
installs a provider that calls this method when the plug-in wants the next
encoded chunk. The subclass fills `chunkData`, `chunkLen`, and `mh`, and
returns a status. `B_LAST_BUFFER_ERROR` is the end-of-input status used by
`BMediaBufferDecoder`, which is a different class.

Source: `src/kanso/libs/include/kanso/media/MediaDecoder.h:39`
