# BMediaBufferEncoder

- Header: `<MediaEncoder.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BMediaEncoder` that writes one encoded chunk into a caller buffer. `EncodeToBuffer` points `WriteChunk` at that buffer for the duration of `Encode`. The base `InitCheck` starts at `B_NO_INIT` and becomes `B_OK` only after a constructor's `SetTo` attaches a plugin. The chunk capacity is stored in an `int32`.

## Methods

### Constructor

```cpp
BMediaBufferEncoder();
BMediaBufferEncoder(const media_format* outputFormat);
BMediaBufferEncoder(const media_codec_info* info);
```

The empty constructor leaves the plugin unset and the chunk pointer `NULL`. The format constructor calls `BMediaEncoder::SetTo`. A `NULL` format returns `B_NO_INIT`. Raw audio, raw video, no type, and unknown type fail with `B_MEDIA_BAD_FORMAT`. Otherwise the add-on manager searches `media/plugins` and, on a match, attaches a chunk writer that calls `WriteChunk`. No directory or no match returns `B_ENTRY_NOT_FOUND`.

The codec constructor passes `info` to `CreateEncoder`, which reads `info->id`. A `NULL` info pointer is not rejected here. No matching encoder id returns `B_ENTRY_NOT_FOUND`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:273`

### EncodeToBuffer

```cpp
status_t EncodeToBuffer(void* outputBuffer, size_t* _size, const void* inputBuffer, int64 frameCount, media_encode_info* info);
```

Stores `outputBuffer` and `*_size`, then calls `BMediaEncoder::Encode`. No plugin returns `B_NO_INIT`. After `Encode` returns, a chunk pointer that is still set means `WriteChunk` did not run: the pointer is cleared and `*_size` is set to 0. A pointer that `WriteChunk` already cleared leaves `*_size` at the value `WriteChunk` stored. `_size` is not checked for `NULL`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:301`

### WriteChunk

```cpp
virtual status_t WriteChunk(const void* buffer, size_t size, media_encode_info* info);
```

No output buffer returns `B_ENTRY_NOT_FOUND`. A `size` larger than the stored capacity copies that many capacity bytes, clears the buffer pointer, and returns `B_DEVICE_FULL`. The capacity is left unchanged, so `EncodeToBuffer` reports that capacity. A size that fits is copied, the stored size becomes `size`, the pointer is cleared, and the return is `B_NO_ERROR` (0). `info` is not read. `buffer` is not checked for `NULL`.

Source: `src/kanso/kits/media/MediaEncoder.cpp:326`
