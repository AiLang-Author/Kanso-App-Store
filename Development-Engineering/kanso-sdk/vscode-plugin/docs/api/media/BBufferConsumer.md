# BBufferConsumer

- Header: `<BufferConsumer.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A node that receives buffers. It is a virtual `BMediaNode`, and the
constructor adds `B_BUFFER_CONSUMER` and allocates a private buffer cache.
The most derived class constructs the `BMediaNode` base. The destructor
deletes the cache and any buffer group kept by `SetOutputBuffersFor()`.

`HandleMessage()` turns consumer port commands into the virtual hooks.
`WaitForMessage()` calls this base handler first. An override of
`HandleMessage()` runs only when this one returns `B_ERROR`.

`BufferReceived()` is not given the producer's object. The cache clones a
`BBuffer` from the buffer id in the message. Raw-audio bytes travel in the
producer's connection ring, not in that message.

## Methods

### ConsumerType

```cpp
media_type ConsumerType();
```

Returns the media type passed to the constructor.

Source: `src/kanso/kits/media/BufferConsumer.cpp:60`

### RegionToClipData

```cpp
static status_t RegionToClipData(const BRegion* region, int32* format, int32* size, void* data);
```

Calls `clip_region_to_shorts`, which prints that it is unimplemented and
returns `B_ERROR` without writing clip shorts. This still sets `*format` to
`B_CLIP_SHORT_RUNS` and sets `*size` from the unchanged count, which is
`*size / sizeof(int16)` rounded back to bytes. A `NULL` `format` or `size`
is not checked.

Source: `src/kanso/kits/media/BufferConsumer.cpp:68`

### Constructor

```cpp
BBufferConsumer(media_type type);
```

Stores `type`, creates the buffer cache, and adds kind `B_BUFFER_CONSUMER`.
The group pointer kept for `SetOutputBuffersFor()` starts `NULL`.

Source: `src/kanso/kits/media/BufferConsumer.cpp:87`

### NotifyLateProducer

```cpp
static void NotifyLateProducer(const media_source& whatSource, bigtime_t howMuch, bigtime_t performanceTime);
```

A source port less than or equal to 0 returns without sending. Otherwise it
writes `PRODUCER_LATE_NOTICE_RECEIVED` and ignores the write status. The
producer hook is `LateNoticeReceived()`.

Source: `src/kanso/kits/media/BufferConsumer.cpp:101`

### SetVideoClippingFor

```cpp
status_t SetVideoClippingFor(const media_source& output, const media_destination& destination, const int16* shorts, int32 shortCount, const media_video_display_info& display, void* userData, int32* changeTag, void* _reserved = …);
```

An invalid source or destination is `B_MEDIA_BAD_SOURCE` or
`B_MEDIA_BAD_DESTINATION`. A `shortCount` that would make the command larger
than `B_MEDIA_MESSAGE_SIZE` calls `debugger()` and, if that returns,
continues. The command is allocated, filled with a new change tag, and
written as `PRODUCER_VIDEO_CLIPPING_CHANGED`. `*changeTag` is set when the
pointer is not `NULL`. `_reserved` is ignored. The return is the write
status, or `B_NO_MEMORY` when the command cannot be allocated. A `NULL`
`shorts` with a positive count is not checked before `memcpy`.

Source: `src/kanso/kits/media/BufferConsumer.cpp:119`

### SetOutputEnabled

```cpp
status_t SetOutputEnabled(const media_source& source, const media_destination& destination, bool enabled, void* userData, int32* changeTag, void* _reserved = …);
```

An invalid source or destination is rejected as in `SetVideoClippingFor()`.
It writes `PRODUCER_ENABLE_OUTPUT` with a new change tag and returns the
write status. `*changeTag` is set when the pointer is not `NULL`.
`_reserved` is ignored. The producer's completion message always reports
`B_OK`.

Source: `src/kanso/kits/media/BufferConsumer.cpp:162`

### RequestFormatChange

```cpp
status_t RequestFormatChange(const media_source& source, const media_destination& destination, const media_format& toFormat, void* userData, int32* changeTag, void* _reserved = …);
```

An invalid source or destination is rejected as in `SetVideoClippingFor()`.
It writes `PRODUCER_FORMAT_CHANGE_REQUESTED` with `toFormat` and a new change
tag, and returns the write status. The producer's `FormatChangeRequested()`
runs later on the producer thread. `_reserved` is ignored.

Source: `src/kanso/kits/media/BufferConsumer.cpp:190`

### RequestAdditionalBuffer

```cpp
status_t RequestAdditionalBuffer(const media_source& source, BBuffer* previousBuffer, void* _reserved = …);
status_t RequestAdditionalBuffer(const media_source& source, bigtime_t startTime, void* _reserved = …);
```

An invalid source is `B_MEDIA_BAD_SOURCE`. Both write
`PRODUCER_ADDITIONAL_BUFFER_REQUESTED` with no seek tag and return the write
status. The buffer form reads `previousBuffer->ID()` and sends time 0. A
`NULL` buffer is not checked. The time form sends buffer id 0 and
`startTime`. `_reserved` is ignored. The producer hook does not reply.

Source: `src/kanso/kits/media/BufferConsumer.cpp:218`, `src/kanso/kits/media/BufferConsumer.cpp:239`

### SetOutputBuffersFor

```cpp
status_t SetOutputBuffersFor(const media_source& source, const media_destination& destination, BBufferGroup* group, void* userData, int32* changeTag, bool willReclaim = …, void* _reserved = …);
```

An invalid source or destination is rejected as in `SetVideoClippingFor()`.
A `NULL` group sends a count of 0. Otherwise `CountBuffers()` must succeed
or this returns `B_ERROR`, and `GetBufferList()` must succeed or this
returns `B_ERROR`. The command carries those buffer ids. On a successful
write, the previous group stored here is deleted. `fDeleteBufferGroup`
becomes `group` when `willReclaim` is false, and `NULL` when it is true.
The default of `willReclaim` is false, so the consumer takes the group and
deletes it in its destructor. A failed write leaves the caller's group and
the stored group alone. `_reserved` is ignored. The producer builds its own
group from the ids.

Source: `src/kanso/kits/media/BufferConsumer.cpp:259`

### SendLatencyChange

```cpp
status_t SendLatencyChange(const media_source& source, const media_destination& destination, bigtime_t newLatency, uint32 flags = …);
```

An invalid source or destination is rejected as in `SetVideoClippingFor()`.
It writes `PRODUCER_LATENCY_CHANGED` and returns the write status. The
default `flags` is 0. The producer hook does not reply.

Source: `src/kanso/kits/media/BufferConsumer.cpp:315`

### HandleMessage

```cpp
virtual status_t HandleMessage(int32 message, const void* data, size_t size);
```

Returns `B_OK` for the consumer commands below and `B_ERROR` for anything
else. There is no size check before the casts.

`CONSUMER_ACCEPT_FORMAT` calls `AcceptFormat()` and replies with the status
and the format. `CONSUMER_GET_NEXT_INPUT` and `CONSUMER_DISPOSE_INPUT_COOKIE`
call those hooks. The dispose reply is `B_OK`. `CONSUMER_BUFFER_RECEIVED`
looks the id up in the cache, replaces the header, and calls
`BufferReceived()`. An unknown id is logged and not delivered, and this
still returns `B_OK`. `CONSUMER_PRODUCER_DATA_STATUS` calls
`ProducerDataStatus()`. `CONSUMER_GET_LATENCY_FOR` replies with
`GetLatencyFor()`. `CONSUMER_CONNECTED` calls `Connected()` and replies with
the status and the `media_input` that hook filled in.
`CONSUMER_DISCONNECTED` drops cached buffers for the source port, calls
`Disconnected()`, and replies `B_OK`.

`CONSUMER_FORMAT_CHANGED` calls `FormatChanged()`, replies with that status,
then writes `NODE_REQUEST_COMPLETED` with `B_FORMAT_CHANGED` to
`request->consumer.port`, which is this consumer's destination port, not
the producer. `CONSUMER_SEEK_TAG_REQUESTED` replies with
`SeekTagRequested()`.

Source: `src/kanso/kits/media/BufferConsumer.cpp:341`

### AcceptFormat

```cpp
virtual status_t AcceptFormat(const media_destination& destination, media_format* format);
```

Pure virtual. The roster's `Connect()` calls it after the producer's
`FormatProposal()`. Specialize `*format` and return `B_OK`, or return an
error. The reply carries whatever was written to `*format`.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:78`

### GetNextInput

```cpp
virtual status_t GetNextInput(int32* cookie, media_input* _input);
```

Pure virtual. Start `*cookie` at 0. The roster treats any error as the end
of the list. A free input is one whose `source` is `media_source::null`.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:81`

### DisposeInputCookie

```cpp
virtual void DisposeInputCookie(int32 cookie);
```

Pure virtual. The port command calls it after a walk and replies `B_OK`.
The return type is `void`, unlike the producer's `DisposeOutputCookie()`.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:83`

### BufferReceived

```cpp
virtual void BufferReceived(BBuffer* buffer);
```

Pure virtual. Called on the control thread when the cache can clone the
buffer id. The header is the one from the producer's command, including the
run-mode delay added to `start_time`. The cache sets `BUFFER_TO_RECLAIM` on
the clone. A `NULL` clone is not passed here. The samples for raw audio are
in the producer's ring. This message does not carry them.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:84`

### ProducerDataStatus

```cpp
virtual void ProducerDataStatus(const media_destination& forWhom, int32 status, bigtime_t atPerformanceTime);
```

Pure virtual. `SendDataStatus()` delivers `status` and the performance time
for the destination `forWhom`. There is no reply.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:85`

### GetLatencyFor

```cpp
virtual status_t GetLatencyFor(const media_destination& forWhom, bigtime_t* _latency, media_node_id* _timesource);
```

Pure virtual. The port reply copies both out pointers. The producer's
`GetLatency()` and `FindLatencyFor()` are the usual callers. Write the
downstream latency and the time-source id this input is slaved to.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:89`

### Connected

```cpp
virtual status_t Connected(const media_source& producer, const media_destination& where, const media_format& withFormat, media_input* _input);
```

Pure virtual. The port command starts `_input` from the request and replies
with whatever this writes, plus the status. The roster keeps that
`media_input` as the connection record. An error is still followed by the
producer's `Connect()` hook.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:92`

### Disconnected

```cpp
virtual void Disconnected(const media_source& producer, const media_destination& where);
```

Pure virtual. The port command flushes the buffer cache for `producer.port`
before calling this, then replies `B_OK`. A clone still marked for reclaim
is not deleted. It is flagged `BUFFER_MARKED_FOR_DELETION`.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:96`

### FormatChanged

```cpp
virtual status_t FormatChanged(const media_source& producer, const media_destination& consumer, int32 changeTag, const media_format& format);
```

Pure virtual. `BBufferProducer::ChangeFormat()` is the query that calls
this. The change tag in that request is not set by `ChangeFormat()`. After
the reply, the base handler notifies this consumer's own port, not the
producer. `changeTag` here is the one from the request.

Source: `src/kanso/libs/include/kanso/media/BufferConsumer.h:98`

### SeekTagRequested

```cpp
virtual status_t SeekTagRequested(const media_destination& destination, bigtime_t targetTime, uint32 flags, media_seek_tag* _seekTag, bigtime_t* _taggedTime, uint32* _flags);
```

The base body ignores the arguments and returns `B_ERROR`. A derived class
that returns `B_OK` must fill the three out pointers. The producer's
`FindSeekTag()` writes those reply fields straight through, including a
default `NULL` flags pointer on the producer side.

Source: `src/kanso/kits/media/BufferConsumer.cpp:473`
