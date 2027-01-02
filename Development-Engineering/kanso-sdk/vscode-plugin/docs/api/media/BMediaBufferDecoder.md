# BMediaBufferDecoder

- Header: `<MediaDecoder.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BMediaDecoder` that feeds one input buffer to the decoder plugin. `DecodeBuffer` stores that buffer. The plugin's call to `GetNextChunk` returns it once, and the next call returns `B_LAST_BUFFER_ERROR`. The stored size is an `int32`. `InitCheck` on the base starts as `B_NO_INIT` and becomes `B_OK` only after a constructor's `SetTo` attaches a plugin.

## Methods

### Constructor

```cpp
BMediaBufferDecoder();
BMediaBufferDecoder(const media_format* in_format, const void* info = …, size_t info_size = …);
BMediaBufferDecoder(const media_codec_info* mci);
```

The empty constructor leaves the plugin unset and the chunk size at 0. The format constructor calls `BMediaDecoder::SetTo`, which dereferences `in_format`. A type of none or unknown, or encoded audio, encoded video, or multistream with encoding 0, fails with `B_MEDIA_BAD_FORMAT`. Otherwise the add-on manager searches `media/plugins`. No directory or no match returns `B_ENTRY_NOT_FOUND`. A match calls `NewDecoder(0)`, attaches the chunk provider, and sets the input format. Failure leaves `InitCheck` at `B_NO_INIT`.

The codec constructor dereferences `mci` and looks up that id in the encoder list, not the decoder list. No match returns `B_ENTRY_NOT_FOUND`. The default `info` is `NULL` and the default `info_size` is 0.

Source: `src/kanso/kits/media/MediaDecoder.cpp:244`

### DecodeBuffer

```cpp
status_t DecodeBuffer(const void* input_buffer, size_t input_size, void* out_buffer, int64* out_frameCount, media_header* out_mh, media_decode_info* info = …);
```

Stores `input_buffer` and `input_size`, then calls `BMediaDecoder::Decode`. No plugin returns `B_NO_INIT`, and the stored chunk remains for a later `GetNextChunk`. With a plugin, `Decode` calls the plugin, which calls `GetNextChunk` for the bytes. The default of `info` is `NULL`. None of the pointers is checked here.

Source: `src/kanso/kits/media/MediaDecoder.cpp:268`

### GetNextChunk

```cpp
virtual status_t GetNextChunk(const void** chunkData, size_t* chunkLen, media_header* mh);
```

A stored size of 0 returns `B_LAST_BUFFER_ERROR` and writes nothing. Otherwise it writes the stored pointer and size, sets the size to 0, and returns `B_OK`. `mh` is not written. The pointer and length arguments are not checked for `NULL`. The following call returns `B_LAST_BUFFER_ERROR` until `DecodeBuffer` stores another chunk.

Source: `src/kanso/kits/media/MediaDecoder.cpp:287`
