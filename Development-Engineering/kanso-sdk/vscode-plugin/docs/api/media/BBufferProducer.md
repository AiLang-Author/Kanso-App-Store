# BBufferProducer

- Header: `<BufferProducer.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A node that sends buffers downstream. It is a virtual `BMediaNode`, and the
constructor adds `B_BUFFER_PRODUCER`. The most derived class constructs the
`BMediaNode` base. The placeholder name in this constructor is used only
when this class is the one that initializes that base.

Several hooks are pure virtual. The base `HandleMessage()` answers the
producer port commands by calling those hooks. `WaitForMessage()` calls this
base handler, not an override, and stops when it returns `B_OK`.

`SendBuffer()` of raw audio also copies samples into a local connection ring
before the buffer-id message. The ring is what the media transport mixes.
The message still carries only the buffer id and the header.

## Methods

### ClipDataToRegion

```cpp
static status_t ClipDataToRegion(int32 format, int32 size, const void* data, BRegion* region);
```

Returns `B_MEDIA_BAD_CLIP_FORMAT` unless `format` is `B_CLIP_SHORT_RUNS`.
For that format it calls `clip_shorts_to_region`, which prints that it is
unimplemented and returns `B_ERROR`. `region` is not filled.

Source: `src/kanso/kits/media/BufferProducer.cpp:44`

### ProducerType

```cpp
media_type ProducerType();
```

Returns the media type passed to the constructor.

Source: `src/kanso/kits/media/BufferProducer.cpp:58`

### Constructor

```cpp
BBufferProducer(media_type producer_type);
```

Stores `producer_type`, sets the initial latency and the run-mode delay to
0, and adds kind `B_BUFFER_PRODUCER`. The header's commented default is
`B_MEDIA_UNKNOWN_TYPE`. There is no default in the signature the compiler
sees.

Source: `src/kanso/kits/media/BufferProducer.cpp:68`

### FormatSuggestionRequested

```cpp
virtual status_t FormatSuggestionRequested(media_type type, int32 quality, media_format* format);
```

Pure virtual. The port command `PRODUCER_FORMAT_SUGGESTION_REQUESTED` calls
it and replies with the status and the format it wrote. Quality constants
on this class are `B_ANY_QUALITY` (0), `B_LOW_QUALITY` (10),
`B_MEDIUM_QUALITY` (50), and `B_HIGH_QUALITY` (100).
`BMediaRoster::GetFormatFor()` asks with type `B_MEDIA_UNKNOWN_TYPE` and
quality 0.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:54`

### FormatProposal

```cpp
virtual status_t FormatProposal(const media_source& output, media_format* ioFormat);
```

Pure virtual. `PRODUCER_FORMAT_PROPOSAL` starts from the caller's format,
lets this specialize `ioFormat`, and replies with the status and that
format. `BMediaRoster::Connect()` does this first.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:56`

### FormatChangeRequested

```cpp
virtual status_t FormatChangeRequested(const media_source& source, const media_destination& destination, media_format* ioFormat, int32* _deprecated_);
```

Pure virtual. The port command passes `NULL` for `_deprecated_`. On return
the base handler sends `NODE_REQUEST_COMPLETED` with
`B_REQUEST_FORMAT_CHANGE` to `destination`, unless that destination is
`media_destination::null`, in which case the completion is skipped and the
handler still returns `B_OK`.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:65`

### GetNextOutput

```cpp
virtual status_t GetNextOutput(int32* ioCookie, media_output* _output);
```

Pure virtual. Start `*ioCookie` at 0. The port reply carries the updated
cookie and the output. The roster treats any error, including "no more", as
the end of the list and then returns `B_OK` for an empty list when the first
call fails.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:70`

### DisposeOutputCookie

```cpp
virtual status_t DisposeOutputCookie(int32 cookie);
```

Pure virtual. The port command calls it and replies `B_OK` without looking
at the status. The roster calls it after walking outputs.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:73`

### SetBufferGroup

```cpp
virtual status_t SetBufferGroup(const media_source& forSource, BBufferGroup* group);
```

Pure virtual. The port command builds a `BBufferGroup` from the buffer ids
in the message, or passes `NULL` when the count is 0. A group that fails
`InitCheck()` is deleted and `NULL` is passed instead. The completion
message uses `B_SET_OUTPUT_BUFFERS_FOR` and puts the group pointer in
`cookie`. A null destination skips that completion. The header says the
override must delete a previous group it still owns, or pass it upstream.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:80`

### VideoClippingChanged

```cpp
virtual status_t VideoClippingChanged(const media_source& forSource, int16 numShorts, int16* clipData, const media_video_display_info& display, int32* _deprecated_);
```

The base body ignores the arguments and returns `B_ERROR`. The port command
passes `NULL` for `_deprecated_`. A destination that is not null is sent
`NODE_REQUEST_COMPLETED` with `B_SET_VIDEO_CLIPPING_FOR` and this status.
A null destination skips that send.

Source: `src/kanso/kits/media/BufferProducer.cpp:83`

### GetLatency

```cpp
virtual status_t GetLatency(bigtime_t* _lantency);
```

Writes 0, then walks `GetNextOutput()`. Connected outputs (destination not
null) contribute their downstream latency from `FindLatencyFor()`, or from
`GetLatencyFor()` when the output's node id is this node, so a loopback does
not write the control port. The largest value is stored. Returns `B_OK`.
`_lantency` is the header's spelling. A `NULL` pointer is not checked.
Every call prints the result.

Source: `src/kanso/kits/media/BufferProducer.cpp:94`

### PrepareToConnect

```cpp
virtual status_t PrepareToConnect(const media_source& what, const media_destination& where, media_format* format, media_source* _source, char* _name);
```

Pure virtual. The port command copies the request's format, source, and
name into the reply, then lets this replace them. `Connect()` from the
roster passes the name `"XXX some default name"`. `_source` is the source
that will actually be connected, which may differ from `what`.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:102`

### Connect

```cpp
virtual void Connect(status_t error, const media_source& source, const media_destination& destination, const media_format& format, char* ioName);
```

Pure virtual. The port command copies the request name into the reply, calls
this, and replies `B_OK` even when `error` is not `B_OK`. `ioName` is the
reply's name buffer. The roster uses that name on the `media_output`. A
failed consumer connect is still delivered here, and the roster returns the
consumer's status afterwards.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:107`

### Disconnect

```cpp
virtual void Disconnect(const media_source& what, const media_destination& where);
```

Pure virtual. The port command calls this and replies `B_OK`. The roster's
`Disconnect()` sends it to the source port.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:112`

### LateNoticeReceived

```cpp
virtual void LateNoticeReceived(const media_source& what, bigtime_t howMuch, bigtime_t performanceTime);
```

Pure virtual. `PRODUCER_LATE_NOTICE_RECEIVED` calls this and does not reply.
`BBufferConsumer::NotifyLateProducer()` sends that command.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:115`

### EnableOutput

```cpp
virtual void EnableOutput(const media_source& what, bool enabled, int32* _deprecated_);
```

Pure virtual. The port command passes `NULL` for `_deprecated_`. A
destination that is not null gets `NODE_REQUEST_COMPLETED` with
`B_SET_OUTPUT_ENABLED` and status `B_OK`, ignoring whatever this hook did.

Source: `src/kanso/libs/include/kanso/media/BufferProducer.h:119`

### SetPlayRate

```cpp
virtual status_t SetPlayRate(int32 numer, int32 denom);
```

The base body ignores the ratio and returns `B_ERROR`. The port command
`PRODUCER_SET_PLAY_RATE` replies with that status. `BMediaRoster::SetProducerRate()`
writes the node id rather than this port, so this hook is not what that
roster call reaches.

Source: `src/kanso/kits/media/BufferProducer.cpp:136`

### HandleMessage

```cpp
virtual status_t HandleMessage(int32 message, const void* data, size_t size);
```

Returns `B_OK` for the producer commands it recognizes and `B_ERROR`
otherwise. Recognized commands call the hooks documented above.
`PRODUCER_SET_RUN_MODE_DELAY` stores the delay and the mode, then calls
`SetRunMode()`. `PRODUCER_GET_INITIAL_LATENCY` replies with the values from
`SetInitialLatency()`. `PRODUCER_GET_LATENCY` replies with `GetLatency()`.
`PRODUCER_ADDITIONAL_BUFFER_REQUESTED` and `PRODUCER_LATENCY_CHANGED` and
`PRODUCER_LATE_NOTICE_RECEIVED` call the hooks and do not reply. There is
no size check before the casts.

Source: `src/kanso/kits/media/BufferProducer.cpp:145`

### AdditionalBufferRequested

```cpp
virtual void AdditionalBufferRequested(const media_source& source, media_buffer_id previousBuffer, bigtime_t previousTime, const media_seek_tag* previousTag);
```

The base body does nothing. `previousTag` is `NULL` when the consumer did
not send a seek tag. Both `RequestAdditionalBuffer()` overloads send
`has_seek_tag` false.

Source: `src/kanso/kits/media/BufferProducer.cpp:420`

### LatencyChanged

```cpp
virtual void LatencyChanged(const media_source& source, const media_destination& destination, bigtime_t newLatency, uint32 flags);
```

The base body does nothing. `BBufferConsumer::SendLatencyChange()` is what
delivers this.

Source: `src/kanso/kits/media/BufferProducer.cpp:430`

### SendBuffer

```cpp
status_t SendBuffer(BBuffer* buffer, const media_source& source, const media_destination& destination);
```

A null destination is `B_MEDIA_BAD_DESTINATION`, a null source is
`B_MEDIA_BAD_SOURCE`, and a `NULL` buffer is `B_BAD_VALUE`.

When the buffer header type is `B_MEDIA_RAW_AUDIO`, samples are copied into
a process-local ring of 16 slots of 1024 bytes, keyed by `source.id`. Float
samples are converted to saturated int16. Any other sample format is copied
as raw bytes. The hello that publishes the ring memfds says 48000 Hz and 2
channels regardless of the output format. A full ring stops the copy. That
failure is not this function's return value. At most 32 rings are kept.

The function then writes `CONSUMER_BUFFER_RECEIVED` to the destination port.
The command carries the buffer id and the header, not the bytes. The header's
start time is increased by the delay from `SetProducerRunModeDelay()`.
`source_port`, source id, and destination id are written into the header.
The buffer owner field is set to 0.

When the destination team is another team and the write succeeded, the
buffer is recycled in this team. A team of 0 or less is resolved with
`get_port_info` on the destination port, which only sees ports in this
team. The return is the write status.

Source: `src/kanso/kits/media/BufferProducer.cpp:563`

### SendDataStatus

```cpp
status_t SendDataStatus(int32 status, const media_destination& destination, bigtime_t atTime);
```

A destination port less than or equal to 0 is `B_MEDIA_BAD_DESTINATION`.
Otherwise it writes `CONSUMER_PRODUCER_DATA_STATUS` with `status` and
`atTime` and returns the write status. The consumer hook is
`ProducerDataStatus()`.

Source: `src/kanso/kits/media/BufferProducer.cpp:621`

### ProposeFormatChange

```cpp
status_t ProposeFormatChange(media_format* format, const media_destination& forDestination);
```

A destination port less than or equal to 0 is `B_MEDIA_BAD_DESTINATION`.
It queries `CONSUMER_ACCEPT_FORMAT` with `*format` and, on success, replaces
`*format` with the consumer's reply. A `NULL` `format` is not checked.

Source: `src/kanso/kits/media/BufferProducer.cpp:639`

### ChangeFormat

```cpp
status_t ChangeFormat(const media_source& forSource, const media_destination& forDestination, media_format* format);
```

An invalid source or destination returns `B_MEDIA_BAD_SOURCE` or
`B_MEDIA_BAD_DESTINATION`. It queries `CONSUMER_FORMAT_CHANGED` with the
source, the destination, change tag left as whatever the request object
contains, and `*format`. The return is that query's status. The reply
format is not copied back into `*format`. The consumer handler then sends
`NODE_REQUEST_COMPLETED` to the consumer's own port.

Source: `src/kanso/kits/media/BufferProducer.cpp:662`

### FindLatencyFor

```cpp
status_t FindLatencyFor(const media_destination& forDestination, bigtime_t* _latency, media_node_id* _timesource);
```

An invalid destination is `B_MEDIA_BAD_DESTINATION`. It queries
`CONSUMER_GET_LATENCY_FOR` and on success writes both out pointers. Neither
pointer is checked for `NULL`.

Source: `src/kanso/kits/media/BufferProducer.cpp:685`

### FindSeekTag

```cpp
status_t FindSeekTag(const media_destination& forDestination, bigtime_t inTargetTime, media_seek_tag* _tag, bigtime_t* _taggedTime, uint32* _flags = …, uint32 flags = …);
```

An invalid destination is `B_MEDIA_BAD_DESTINATION`. It queries
`CONSUMER_SEEK_TAG_REQUESTED` with `flags` and, on success, writes `_tag`,
`_taggedTime`, and `_flags`. The default `_flags` is `NULL`, and the write
through it is not guarded. The default `flags` is 0. The base consumer
`SeekTagRequested()` returns `B_ERROR`, so the writes happen only when a
derived consumer accepts the request.

Source: `src/kanso/kits/media/BufferProducer.cpp:709`

### SetInitialLatency

```cpp
void SetInitialLatency(bigtime_t inInitialLatency, uint32 flags = …);
```

Stores both values. `PRODUCER_GET_INITIAL_LATENCY` replies with them.
`BMediaRoster::GetInitialLatencyFor()` is the caller of that query. The
default flags value is 0. Nothing sends the new latency downstream.

Source: `src/kanso/kits/media/BufferProducer.cpp:737`
