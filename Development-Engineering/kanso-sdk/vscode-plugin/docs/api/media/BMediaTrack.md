# BMediaTrack

- Header: `<MediaTrack.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One stream of a `BMediaFile`. Read objects come from `TrackAt()`. Write
objects come from `CreateTrack()`. There is no public constructor. The
file owns the track; `ReleaseTrack()` deletes it.

A read track tries to build a decoder. If that fails, `InitCheck()` stays
`B_OK` and `ReadChunk()` still returns the encoded bytes. `ReadFrames()`
then returns `B_NO_INIT`. A write track with a NULL codec has no encoder:
`WriteChunk()` stores bytes the caller already encoded, and `WriteFrames()`
returns `B_NO_INIT`.

The running application's signature changes decode negotiation.
`application/x-vnd.marcone-soundplay` forces raw host-endian 16-bit audio.
`application/x-vnd.Be.MediaPlayer` rewrites an encoded audio or video
request into a raw wildcard. Both paths print a line when they apply.

## Methods

### Destructor

```cpp
virtual ~BMediaTrack();
```

Protected. Destroys the decoder, the raw translation decoder, and the
encoder. `BMediaFile::ReleaseTrack()` is what deletes the object. Deleting
it any other way still runs this, and the file's list keeps the pointer.

Source: `src/kanso/kits/media/MediaTrack.cpp:83`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the status stored at construction. A missing decoder or a missing
encoder does not change it: those failures leave `B_OK` so that
`ReadChunk()` or `WriteChunk()` can still be used. Encoder `SetUp()`
failure is stored and returned here. `ReadFrames()` does not consult this
value.

Source: `src/kanso/kits/media/MediaTrack.cpp:97`

### GetCodecInfo

```cpp
status_t GetCodecInfo(media_codec_info* _codecInfo) const;
```

Copies the decoder's codec info. Returns `B_NO_INIT` when this track has
no decoder, which includes every write track. `_codecInfo` is not checked.
A NULL pointer is written through. The copy includes a fresh `strlcpy` of
`pretty_name` into the same struct.

Source: `src/kanso/kits/media/MediaTrack.cpp:106`

### EncodedFormat

```cpp
status_t EncodedFormat(media_format* _format) const;
```

Copies the extractor's encoded format for this stream. Returns
`B_BAD_VALUE` when `_format` is NULL and `B_NO_INIT` when there is no
extractor. A write track has no extractor, so it takes the `B_NO_INIT`
path even after a successful `CreateTrack()`.

Source: `src/kanso/kits/media/MediaTrack.cpp:122`

### DecodedFormat

```cpp
status_t DecodedFormat(media_format* _format, uint32 flags = 0);
```

Negotiates the decoder output. Pass the format you want; the decoder
writes the format it will produce back into `_format`. Returns
`B_BAD_VALUE` when `_format` is NULL, `B_NO_INIT` when there is no
extractor or no decoder, otherwise the decoder's status.

The SoundPlay and MediaPlayer rewrites above are applied to `_format`
before negotiation. When bit `0x4000` is clear (the default) and both the
request and the decoder result are raw audio with different sample
formats, a second decoder is inserted to translate, and `_format` is set
back to the requested format if that second setup works. The returned
status is still the first decoder's status. The result is stored and is
what `ReadFrames()` decodes into. Call this before `ReadFrames()`.

Source: `src/kanso/kits/media/MediaTrack.cpp:156`

### CountFrames

```cpp
int64 CountFrames() const;
```

Returns the extractor's frame count for this stream, or 0 when there is
no extractor or the stream's own status is not `B_OK`. A write track
returns 0.

Source: `src/kanso/kits/media/MediaTrack.cpp:309`

### Duration

```cpp
bigtime_t Duration() const;
```

Returns the extractor's duration in microseconds, or 0 in the same cases
as `CountFrames()`.

Source: `src/kanso/kits/media/MediaTrack.cpp:320`

### GetMetaData

```cpp
status_t GetMetaData(BMessage* _data) const;
```

Empties `_data` and fills it from the extractor stream. Returns
`B_NO_INIT` when there is no extractor, `B_BAD_VALUE` when `_data` is
NULL, and otherwise the reader's status.

Source: `src/kanso/kits/media/MediaTrack.cpp:292`

### CurrentFrame

```cpp
int64 CurrentFrame() const;
```

Returns the frame index stored by the last successful `ReadFrames()`,
`ReadChunk()`, or seek. It starts at 0. A failed read does not move it.

Source: `src/kanso/kits/media/MediaTrack.cpp:331`

### CurrentTime

```cpp
bigtime_t CurrentTime() const;
```

Returns the time in microseconds stored alongside `CurrentFrame()`. After
a successful `ReadFrames()` it is the buffer's `start_time` plus
`frameCount * 1000000 / rate`, where `rate` is the frame rate or field
rate in the format from `DecodedFormat()`. A rate of 0 is a division by
zero. The read constructor does not set that format.

Source: `src/kanso/kits/media/MediaTrack.cpp:338`

### ReadFrames

```cpp
status_t ReadFrames(void* buffer, int64* _frameCount, media_header* header = NULL);
status_t ReadFrames(void* buffer, int64* _frameCount, media_header* header, media_decode_info* info);
```

Decodes the next frames into `buffer`. The first form calls the second
with a NULL `info`. Returns `B_NO_INIT` when there is no decoder and
`B_BAD_VALUE` when `buffer` or `_frameCount` is NULL. A NULL `header` is
replaced with a local one, which is then discarded.

The header is zeroed first. The raw translation decoder is used when
`DecodedFormat()` installed one, otherwise the track decoder. On `B_OK`,
`CurrentFrame()` advances by `*_frameCount` and `CurrentTime()` is updated
as above. On any other status, `*_frameCount` is set to 0, the position
is left alone, and the error is printed to stderr. The buffer's required
size is the one negotiated by `DecodedFormat()`. This method does not
check it.

Source: `src/kanso/kits/media/MediaTrack.cpp:357`, `src/kanso/kits/media/MediaTrack.cpp:364`

### ReplaceFrames

```cpp
status_t ReplaceFrames(const void* buffer, int64* _frameCount, const media_header* header);
```

Prints `UNIMPLEMENTED` and returns `B_NOT_SUPPORTED`. The arguments are
not used.

Source: `src/kanso/kits/media/MediaTrack.cpp:419`

### SeekToTime

```cpp
status_t SeekToTime(bigtime_t* _time, int32 flags = 0);
```

Seeks the extractor to `*_time`, then tells the decoder. Only
`B_MEDIA_SEEK_CLOSEST_FORWARD` and `B_MEDIA_SEEK_CLOSEST_BACKWARD` are
kept from `flags`; the call always adds `B_MEDIA_SEEK_TO_TIME`. On
success, `*_time` is the position the extractor reached, and
`CurrentFrame()` and `CurrentTime()` match it.

Returns `B_NO_INIT` when the decoder or the extractor is missing, and
`B_BAD_VALUE` when `_time` is NULL. If the extractor seek fails, that
status is returned and the position is unchanged. If the extractor seek
works and the decoder then fails, the decoder status is returned and
`CurrentTime()` is not updated, while the extractor has already moved.

Source: `src/kanso/kits/media/MediaTrack.cpp:433`

### SeekToFrame

```cpp
status_t SeekToFrame(int64* _frame, int32 flags = 0);
```

Same as `SeekToTime()`, with `B_MEDIA_SEEK_TO_FRAME` and the frame index
in `*_frame`. The same split applies: a decoder failure leaves
`CurrentFrame()` behind the extractor.

Source: `src/kanso/kits/media/MediaTrack.cpp:482`

### FindKeyFrameForTime

```cpp
status_t FindKeyFrameForTime(bigtime_t* _time, int32 flags = 0) const;
```

Asks the extractor which keyframe time it would seek to. Does not move
the track. `flags` is masked the same way as `SeekToTime()`. Returns
`B_NO_INIT` or `B_BAD_VALUE` for a missing extractor or a NULL `_time`.
On success `*_time` is the keyframe time. The current position is not
changed.

Source: `src/kanso/kits/media/MediaTrack.cpp:531`

### FindKeyFrameForFrame

```cpp
status_t FindKeyFrameForFrame(int64* _frame, int32 flags = 0) const;
```

Same as `FindKeyFrameForTime()` for a frame index. Does not seek.

Source: `src/kanso/kits/media/MediaTrack.cpp:557`

### ReadChunk

```cpp
status_t ReadChunk(char** _buffer, int32* _size, media_header* _header = NULL);
```

Returns the next encoded chunk without decoding it. Do not mix it with
`ReadFrames()` on the same track: both consume the extractor. Returns
`B_NO_INIT` when there is no extractor and `B_BAD_VALUE` when `_buffer`
or `_size` is NULL.

On success, `*_buffer` points into the extractor's chunk cache. The next
`ReadChunk()` or decoded read on this stream recycles that memory. Do not
free it and do not keep it. `*_size` is the chunk size assigned into an
`int32`. `CurrentTime()` becomes the chunk's `start_time`, and
`CurrentFrame()` is that time times the format rate over 1000000. A NULL
`_header` is ignored after a local header is filled.

The cache returns `B_NO_MEMORY` when it cannot allocate a chunk. End of
data is the reader's own status, passed through the cache. The cache
comment names `B_LAST_BUFFER_ERROR` for that case.

Source: `src/kanso/kits/media/MediaTrack.cpp:583`

### AddCopyright

```cpp
status_t AddCopyright(const char* copyright);
```

Forwards to the writer for this stream. Returns `B_NO_INIT` when the
track has no writer. A bad stream index inside the writer is
`B_BAD_INDEX`.

Source: `src/kanso/kits/media/MediaTrack.cpp:624`

### AddTrackInfo

```cpp
status_t AddTrackInfo(uint32 code, const void* data, size_t size, uint32 flags = 0);
```

Forwards `code`, `data`, `size`, and `flags` to the writer. Returns
`B_NO_INIT` with no writer and `B_BAD_INDEX` when the writer has no such
stream.

Source: `src/kanso/kits/media/MediaTrack.cpp:634`

### WriteFrames

```cpp
status_t WriteFrames(const void* data, int32 frameCount, int32 flags = 0);
status_t WriteFrames(const void* data, int64 frameCount, media_encode_info* info);
```

The first form builds a `media_encode_info` with `flags` set and the
constructor defaults (`start_time` 0, `time_to_encode` at `INT64_MAX`)
and calls the second. The second returns `B_NO_INIT` when there is no
encoder and otherwise `Encoder::Encode()`. `data` and `info` are not
checked here. `B_MEDIA_KEY_FRAME` in `flags` marks a key frame. Neither
form updates `CurrentFrame()` or `CurrentTime()`.

Source: `src/kanso/kits/media/MediaTrack.cpp:645`, `src/kanso/kits/media/MediaTrack.cpp:655`

### WriteChunk

```cpp
status_t WriteChunk(const void* data, size_t size, uint32 flags = 0);
status_t WriteChunk(const void* data, size_t size, media_encode_info* info);
```

Writes already encoded bytes. The `flags` form fills a `media_encode_info`
the same way `WriteFrames()` does. Returns `B_NO_INIT` when there is no
writer, otherwise the writer's status. `data` is not checked. This is the
call that still works when encoder setup failed and `InitCheck()` is
`B_OK`.

Source: `src/kanso/kits/media/MediaTrack.cpp:666`, `src/kanso/kits/media/MediaTrack.cpp:676`

### Flush

```cpp
status_t Flush();
```

Forwards to the writer plugin. Returns `B_NO_INIT` when there is no
writer.

Source: `src/kanso/kits/media/MediaTrack.cpp:686`

### GetParameterWeb

```cpp
status_t GetParameterWeb(BParameterWeb** _web);
```

Returns the encoder's parameter web pointer. It is not a copy. Returns
`B_BAD_VALUE` when `_web` is NULL, `B_NO_INIT` when there is no encoder,
and `B_NOT_SUPPORTED` when the encoder's web is NULL. The base encoder
returns NULL. Do not delete a non-NULL web; it belongs to the encoder.

Source: `src/kanso/kits/media/MediaTrack.cpp:708`

### GetParameterValue

```cpp
status_t GetParameterValue(int32 id, void* value, size_t* size);
```

Forwards to the encoder. Returns `B_BAD_VALUE` when `value` or `size` is
NULL, `B_NO_INIT` when there is no encoder, and `B_NOT_SUPPORTED` from
the base encoder.

Source: `src/kanso/kits/media/MediaTrack.cpp:728`

### SetParameterValue

```cpp
status_t SetParameterValue(int32 id, const void* value, size_t size);
```

Forwards to the encoder. Returns `B_BAD_VALUE` when `value` is NULL or
`size` is 0, `B_NO_INIT` when there is no encoder, and `B_NOT_SUPPORTED`
from the base encoder.

Source: `src/kanso/kits/media/MediaTrack.cpp:741`

### GetParameterView

```cpp
BView* GetParameterView();
```

Returns the encoder's view, or NULL when there is no encoder. The base
encoder returns NULL.

Source: `src/kanso/kits/media/MediaTrack.cpp:754`

### GetQuality

```cpp
status_t GetQuality(float* _quality);
```

Reads `encode_parameters::quality` through `GetEncodeParameters()`. Returns
`B_BAD_VALUE` when `_quality` is NULL. A failure from the encoder, including
`B_NOT_SUPPORTED` from the base encoder, is returned and `_quality` is left
unchanged.

Source: `src/kanso/kits/media/MediaTrack.cpp:763`

### SetQuality

```cpp
status_t SetQuality(float quality);
```

Reads the encoder parameters, clamps `quality` into 0.0 through 1.0, and
writes that value back with `SetEncodeParameters()`. Returns the get or set
status. The base encoder returns `B_NOT_SUPPORTED`, and then nothing is
written.

Source: `src/kanso/kits/media/MediaTrack.cpp:781`

### GetEncodeParameters

```cpp
status_t GetEncodeParameters(encode_parameters* parameters) const;
```

Forwards to the encoder. Returns `B_BAD_VALUE` when `parameters` is NULL,
`B_NO_INIT` when there is no encoder, and `B_NOT_SUPPORTED` from the base
encoder.

Source: `src/kanso/kits/media/MediaTrack.cpp:801`

### SetEncodeParameters

```cpp
status_t SetEncodeParameters(encode_parameters* parameters);
```

Forwards to the encoder. Returns `B_BAD_VALUE` when `parameters` is NULL,
`B_NO_INIT` when there is no encoder, and `B_NOT_SUPPORTED` from the base
encoder.

Source: `src/kanso/kits/media/MediaTrack.cpp:814`

### Perform

```cpp
virtual status_t Perform(int32 code, void* data);
```

Returns `B_OK`. `code` and `data` are ignored. Nothing is printed.

Source: `src/kanso/kits/media/MediaTrack.cpp:827`

### EncoderID

```cpp
int32 EncoderID();
```

Protected. Returns the stored id. The read constructor stores 0. The write
constructor stores -1 and never updates it, including after the encoder is
created.

Source: `src/kanso/libs/include/kanso/media/MediaTrack.h:256`
