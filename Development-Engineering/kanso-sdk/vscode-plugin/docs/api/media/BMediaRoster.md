# BMediaRoster

- Header: `<MediaRoster.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The one roster in the application is a `BLooper` named `_BMediaRoster_`.
`Roster()` creates it and starts its thread. Callers do not lock it. A call
either writes a command to a node control port, or sends a request and waits
up to 15 seconds for the reply (`DataExchange.cpp`). The team stored on a
`media_node`, `media_source`, or `media_destination` picks the process. `0`
means this team. Another team goes through `kanso::ipc::SendToPort`.

The media server keeps at most 64 node records. Node ids start at 2. Id 1 is
not a record: it is the synthetic system time source. `SERVER_SET_NODE`,
dormant-node queries, `SERVER_GET_INSTANCES_FOR`, and publishing inputs or
outputs are answered `B_NOT_SUPPORTED`. `SERVER_GET_NODE` only resolves the
mixer, the audio output, the audio input, the video input, and the clock.

## Methods

### Roster

```cpp
static BMediaRoster* Roster(status_t* _error = …);
```

Returns the roster, creating a `BMediaRosterEx` on the first call. The call is
serialized with the roster init mutex. `*_error` is set to `B_OK` when the
roster exists. It is set to the construction error when creation fails, and
the failed object is told to quit. If the mutex cannot be locked, the return
is `NULL` and `*_error` is left unchanged. A `NULL` `be_app` is only traced.
The looper is registered with `be_app` when that pointer is not `NULL`.

Source: `src/kanso/kits/media/MediaRoster.cpp:2347`

### CurrentRoster

```cpp
static BMediaRoster* CurrentRoster();
```

Returns the roster pointer, or `NULL` when `Roster()` has not succeeded. It
does not create one and it does not take the init mutex.

Source: `src/kanso/kits/media/MediaRoster.cpp:2383`

### IsRunning

```cpp
static bool IsRunning();
```

Returns whether `application/x-vnd.Be.media-server` is running. The add-on
server is that same process. This does not mean a particular node exists.

Source: `src/kanso/kits/media/MediaRoster.cpp:3414`

### GetVideoInput

```cpp
status_t GetVideoInput(media_node* _node);
```

Asks the server for `VIDEO_INPUT`. That is the last node registered with
`B_PHYSICAL_INPUT` whose first output format type is `B_MEDIA_RAW_VIDEO`.
The server adds a reference. `B_NAME_NOT_FOUND` when no such node is
registered. `B_BAD_VALUE` when `_node` is `NULL`.

Source: `src/kanso/kits/media/MediaRoster.cpp:734`

### GetAudioInput

```cpp
status_t GetAudioInput(media_node* _node);
```

Asks the server for `AUDIO_INPUT`: the last `B_PHYSICAL_INPUT` that was not
classified as the video input. Same reference and error rules as
`GetVideoInput()`.

Source: `src/kanso/kits/media/MediaRoster.cpp:742`

### GetVideoOutput

```cpp
status_t GetVideoOutput(media_node* _node);
```

Asks the server for `VIDEO_OUTPUT`. The server does not map that type, so
this returns `B_NAME_NOT_FOUND` when the request is well formed. `B_BAD_VALUE`
when `_node` is `NULL`.

Source: `src/kanso/kits/media/MediaRoster.cpp:750`

### GetAudioMixer

```cpp
status_t GetAudioMixer(media_node* _node);
```

Asks the server for `AUDIO_MIXER`, the last node registered with
`B_SYSTEM_MIXER`. The server adds a reference. `B_NAME_NOT_FOUND` when none
has registered. `B_BAD_VALUE` when `_node` is `NULL`.

Source: `src/kanso/kits/media/MediaRoster.cpp:758`

### GetAudioOutput

```cpp
status_t GetAudioOutput(media_node* _node);
status_t GetAudioOutput(media_node* _node, int32* _inputId, BString* _inputName);
```

The one-argument form asks for `AUDIO_OUTPUT`. The server returns `gOutput`
when that id is set, otherwise the mixer. Registering a mixer assigns
`gOutput` to the mixer id, so after a mixer exists this is the mixer, not a
separate physical output. The three-argument form asks for `AUDIO_OUTPUT_EX`,
which uses that same id. The server leaves the input id at `-1` and the input
name empty, and those are what `_inputId` and `_inputName` receive. A `NULL`
`_node` is `B_BAD_VALUE`. The server adds a reference on success.

Source: `src/kanso/kits/media/MediaRoster.cpp:766`, `src/kanso/kits/media/MediaRoster.cpp:774`

### GetTimeSource

```cpp
status_t GetTimeSource(media_node* _node);
```

Asks for `TIME_SOURCE`, the last node registered with `B_TIME_SOURCE`. On
success it immediately `ReleaseNode()`s that clone and sets
`NODE_KIND_NO_REFCOUNTING` on the copy in `_node`. A later `ReleaseNode()` of
that copy returns `B_OK` without talking to the server. This is not node id 1.
`B_BAD_VALUE` when `_node` is `NULL`. `B_NAME_NOT_FOUND` when no clock has
registered.

Source: `src/kanso/kits/media/MediaRoster.cpp:784`

### SetVideoInput

```cpp
status_t SetVideoInput(const media_node& producer);
status_t SetVideoInput(const dormant_node_info& producer);
```

Sends `SERVER_SET_NODE` for `VIDEO_INPUT`, with either a live node or a
dormant info. The server answers `B_NOT_SUPPORTED`. The default nodes are
chosen only by what registers, not by these calls.

Source: `src/kanso/kits/media/MediaRoster.cpp:806`, `src/kanso/kits/media/MediaRoster.cpp:814`

### SetAudioInput

```cpp
status_t SetAudioInput(const media_node& producer);
status_t SetAudioInput(const dormant_node_info& producer);
```

Sends `SERVER_SET_NODE` for `AUDIO_INPUT`. The server answers
`B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/MediaRoster.cpp:822`, `src/kanso/kits/media/MediaRoster.cpp:830`

### SetVideoOutput

```cpp
status_t SetVideoOutput(const media_node& consumer);
status_t SetVideoOutput(const dormant_node_info& consumer);
```

Sends `SERVER_SET_NODE` for `VIDEO_OUTPUT`. The server answers
`B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/MediaRoster.cpp:838`, `src/kanso/kits/media/MediaRoster.cpp:846`

### SetAudioOutput

```cpp
status_t SetAudioOutput(const media_node& consumer);
status_t SetAudioOutput(const media_input& inputToOutput);
status_t SetAudioOutput(const dormant_node_info& consumer);
```

Sends `SERVER_SET_NODE` for `AUDIO_OUTPUT`, with a live node, an input, or a
dormant info. The server answers `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/media/MediaRoster.cpp:854`, `src/kanso/kits/media/MediaRoster.cpp:862`, `src/kanso/kits/media/MediaRoster.cpp:870`

### GetNodeFor

```cpp
status_t GetNodeFor(media_node_id node, media_node* clone);
```

Asks the server for a copy of a registered node and adds a server reference.
`clone` receives id, port, kind, and team. `B_BAD_VALUE` when `clone` is
`NULL`. `B_MEDIA_BAD_NODE` when `node` is less than or equal to 0. A missing
id is `B_NAME_NOT_FOUND`. Node id 1 is not registered, so this does not return
the synthetic system time source.

Source: `src/kanso/kits/media/MediaRoster.cpp:878`

### GetSystemTimeSource

```cpp
status_t GetSystemTimeSource(media_node* clone);
```

Same server request as `GetTimeSource()` (`SYSTEM_TIME_SOURCE` is handled on
that same branch), then the same immediate release and
`NODE_KIND_NO_REFCOUNTING` bit. It does not return node id 1.

Source: `src/kanso/kits/media/MediaRoster.cpp:904`

### ReleaseNode

```cpp
status_t ReleaseNode(const media_node& node);
```

Drops one server reference. A node with `NODE_KIND_NO_REFCOUNTING` returns
`B_OK` and is not sent. An id or port less than or equal to 0 is
`B_MEDIA_BAD_NODE`. The server decrements the count when it is above 1, and
also when it is above 0 for a node that is not a mixer, time source, physical
input, or physical output. The record stays until `UnregisterNode()`. A
missing id still gets `B_OK` from the server. This does not delete the
`BMediaNode` object.

Source: `src/kanso/kits/media/MediaRoster.cpp:928`

### MakeTimeSourceFor

```cpp
BTimeSource* MakeTimeSourceFor(const media_node& for_node);
```

Returns a reference-counted shadow `BTimeSource` for the time source that node
is using. `Release()` that object when finished. A second call for the same
id returns the same object with an extra reference. Node id 1 skips the
server and uses a local realtime shadow. Any other node is asked, on its
control port, for its time-source id. `NULL` when the node is invalid, the
port does not answer, or the shadow cannot be made. The server reference
taken to build a non-1 shadow is released before the return. The caller does
not own a server reference.

Source: `src/kanso/kits/media/MediaRoster.cpp:965`

### Connect

```cpp
status_t Connect(const media_source& from, const media_destination& to, media_format* _inOutFormat, media_output* _output, media_input* _input);
status_t Connect(const media_source& from, const media_destination& to, media_format* _inOutFormat, media_output* _output, media_input* _input, uint32 flags, void* _reserved = …);
```

Negotiates one connection by querying the two nodes, in order:
`FormatProposal`, `AcceptFormat`, `PrepareToConnect`, `Connected`, then
`Connect`. The five-argument form passes flags 0. A `NULL` format, output, or
input pointer is `B_BAD_VALUE`. A source or destination whose port is less
than or equal to 0 is `B_MEDIA_BAD_SOURCE` or `B_MEDIA_BAD_DESTINATION`. Each
end must be a node the server knows, and must have kind `B_BUFFER_PRODUCER`
or `B_BUFFER_CONSUMER`.

On success, `_inOutFormat` and both ends are filled from the consumer's
`Connected` reply and the producer's connection name. The producer is given
the name `"XXX some default name"` at `PrepareToConnect`. `B_CONNECT_MUTED`
is tested and then ignored. `_reserved` is ignored. The server is not told
about the connection. Republishing the ends is attempted and the server
answers `B_NOT_SUPPORTED`. That failure is not returned.

If `Connected` returns an error, `Connect` is still invoked on the producer
with that error, and the consumer's status is what this method returns. If
the consumer port could not be queried, the consumer reply was never filled
and its fields are still copied into the producer request.

Source: `src/kanso/kits/media/MediaRoster.cpp:1013`, `src/kanso/kits/media/MediaRoster.cpp:1021`

### Disconnect

```cpp
status_t Disconnect(media_node_id sourceNode, const media_source& source, media_node_id destinationNode, const media_destination& destination);
status_t Disconnect(const media_output& output, const media_input& input);
```

The id form checks that both ids are positive and both ports are positive,
then writes `PRODUCER_DISCONNECT` to the source port and
`CONSUMER_DISCONNECTED` to the destination port. It returns `B_OK` only when
both queries succeed. Any failure becomes `B_ERROR`, not the node's status.
It does not ask the server whether the connection exists. Republishing is
attempted and fails at the server as with `Connect()`.

The output/input form checks kinds and that the source and destination fields
match, then calls the id form. The header marks that overload as a Kanso
extension. A consumer kind that is missing is rejected as
`B_MEDIA_BAD_DESTINATION`. The log text for that check names the producer
kind by mistake.

Source: `src/kanso/kits/media/MediaRoster.cpp:1217`, `src/kanso/kits/media/MediaRoster.cpp:1297`

### StartNode

```cpp
status_t StartNode(const media_node& node, bigtime_t atPerformanceTime);
```

Writes `NODE_START` to the node port and returns the write status. It does
not wait for `Start()` to finish. An id less than or equal to 0 is
`B_MEDIA_BAD_NODE`. A bad port is not rejected here. The write gives up after
15 seconds.

Source: `src/kanso/kits/media/MediaRoster.cpp:1350`

### StopNode

```cpp
status_t StopNode(const media_node& node, bigtime_t atPerformanceTime, bool immediate = …);
```

Writes `NODE_STOP`, including `immediate`, and returns the write status. It
does not wait for the node to stop. An invalid id or port is
`B_MEDIA_BAD_NODE`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1367`

### SeekNode

```cpp
status_t SeekNode(const media_node& node, bigtime_t toMediaTime, bigtime_t atPerformanceTime = …);
```

Writes `NODE_SEEK` and returns the write status. It does not check that the
node is running. The default performance time is 0. An invalid node is
`B_MEDIA_BAD_NODE`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1386`

### StartTimeSource

```cpp
status_t StartTimeSource(const media_node& node, bigtime_t atRealTime);
```

Node id 1 returns `B_OK` and sends nothing. Any other node must have a valid
id and port and kind `B_TIME_SOURCE`, or this returns `B_MEDIA_BAD_NODE`.
Otherwise it writes `TIMESOURCE_OP` with `B_TIMESOURCE_START` and returns the
write status.

Source: `src/kanso/kits/media/MediaRoster.cpp:1405`

### StopTimeSource

```cpp
status_t StopTimeSource(const media_node& node, bigtime_t atRealTime, bool immediate = …);
```

Node id 1 returns `B_OK` and sends nothing. The same kind checks as
`StartTimeSource()`. `immediate` selects `B_TIMESOURCE_STOP_IMMEDIATELY`
instead of `B_TIMESOURCE_STOP`. The return is the write status.

Source: `src/kanso/kits/media/MediaRoster.cpp:1441`

### SeekTimeSource

```cpp
status_t SeekTimeSource(const media_node& node, bigtime_t toPerformanceTime, bigtime_t atRealTime);
```

Node id 1 returns `B_OK` and sends nothing. The same kind checks as
`StartTimeSource()`. Otherwise it writes `B_TIMESOURCE_SEEK`. The return is
the write status.

Source: `src/kanso/kits/media/MediaRoster.cpp:1479`

### SyncToNode

```cpp
status_t SyncToNode(const media_node& node, bigtime_t atTime, bigtime_t timeout = …);
```

Creates a one-message port, sends `NODE_SYNC_TO` with that port as the
cookie, and waits for the reply. If the node accepts, this then reads the
wait port until `timeout` (the default is `B_INFINITE_TIMEOUT`). The value
written by `BMediaNode::TimerExpired()` becomes the status. The default
`AddTimer()` returns `B_ERROR`, so a node that does not override it makes
this return that error without waiting. An invalid node is
`B_MEDIA_BAD_NODE`. If the wait port cannot be created, that error is
returned.

Source: `src/kanso/kits/media/MediaRoster.cpp:1519`

### SetRunModeNode

```cpp
status_t SetRunModeNode(const media_node& node, BMediaNode::run_mode mode);
```

Writes `NODE_SET_RUN_MODE` and returns the write status. An invalid node is
`B_MEDIA_BAD_NODE`. The mode is not checked.

Source: `src/kanso/kits/media/MediaRoster.cpp:1552`

### PrerollNode

```cpp
status_t PrerollNode(const media_node& node);
```

Writes `NODE_PREROLL` and returns the write status. It does not wait for
`Preroll()` to return. An invalid node is `B_MEDIA_BAD_NODE`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1567`

### RollNode

```cpp
status_t RollNode(const media_node& node, bigtime_t startPerformance, bigtime_t stopPerformance, bigtime_t atMediaTime = …);
```

Writes `NODE_ROLL` and returns the write status. The default `atMediaTime`
is `-B_INFINITE_TIMEOUT`. The node's handler seeks unless the value is
`B_INFINITE_TIMEOUT`, so the default does seek. An invalid node is
`B_MEDIA_BAD_NODE`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1579`

### SetProducerRunModeDelay

```cpp
status_t SetProducerRunModeDelay(const media_node& node, bigtime_t delay, BMediaNode::run_mode mode = …);
```

Writes `PRODUCER_SET_RUN_MODE_DELAY`. The node must be valid and a
`B_BUFFER_PRODUCER`, or this returns `B_MEDIA_BAD_NODE`. The default mode is
`B_RECORDING`. The return is the write status. `SendBuffer()` adds `delay`
to the buffer's start time.

Source: `src/kanso/kits/media/MediaRoster.cpp:1601`

### SetProducerRate

```cpp
status_t SetProducerRate(const media_node& producer, int32 numer, int32 denom);
```

Requires a valid `B_BUFFER_PRODUCER`. It then `write_port()`s
`PRODUCER_SET_PLAY_RATE` to `producer.node`, which is the node id, not the
control port, and not through the team-aware send. The producer's handler
would call `SetPlayRate()`, but this write does not reach that port. The
usual result is `B_BAD_PORT_ID`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1621`

### GetLiveNodeInfo

```cpp
status_t GetLiveNodeInfo(const media_node& node, live_node_info* _liveInfo);
```

Asks the server for one record. On success `_liveInfo->node` and
`_liveInfo->name` are filled. The hint point and the reserved bytes stay
zero. `B_BAD_VALUE` when `_liveInfo` is `NULL`. An invalid node is
`B_MEDIA_BAD_NODE`. An id the server does not have is `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1651`

### GetLiveNodes

```cpp
status_t GetLiveNodes(live_node_info* _liveNodes, int32* inOutTotalCount, const media_format* hasInput = …, const media_format* hasOutput = …, const char* name = …, uint64 nodeKinds = …);
```

Asks the server for live nodes. A `NULL` buffer, a `NULL` count, or a count
less than or equal to 0 is `B_BAD_VALUE`, and on that path the count is not
cleared. The server copies every used record, at most 16 and at most the
requested count. It does not look at the formats, the name, or the kinds.
Those fields are still sent. On success `*inOutTotalCount` becomes the
number copied. On failure it is set to 0. Each entry has the node and the
name. The hint point stays zero.

Source: `src/kanso/kits/media/MediaRoster.cpp:1677`

### GetFreeInputsFor

```cpp
status_t GetFreeInputsFor(const media_node& node, media_input* _freeInputsBuffer, int32 bufferCapacity, int32* _foundCount, media_type filterType = …);
```

Walks the consumer's inputs and copies those whose source is
`media_source::null`. A filter other than `B_MEDIA_UNKNOWN_TYPE` also
requires that format type. `*_foundCount` is how many were copied, not how
many exist. An invalid node, or a node that is not a `B_BUFFER_CONSUMER`, is
`B_MEDIA_BAD_NODE`. A `NULL` buffer or count is `B_BAD_VALUE`.

A port error while listing is reported as an empty list and `B_OK`, because
the list loop treats every failed query as the end. A capacity of 0 or less
still writes the matches and does not stop. After the copy, the full list is
published. The server answers `B_NOT_SUPPORTED`, and that status is ignored.

Source: `src/kanso/kits/media/MediaRoster.cpp:1747`

### GetConnectedInputsFor

```cpp
status_t GetConnectedInputsFor(const media_node& node, media_input* _activeInputsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Like `GetFreeInputsFor()`, but copies inputs whose source is not
`media_source::null`. The same empty-list, capacity, and publish behavior.

Source: `src/kanso/kits/media/MediaRoster.cpp:1808`

### GetAllInputsFor

```cpp
status_t GetAllInputsFor(const media_node& node, media_input* _inputsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Copies every input the consumer returns, with the same errors, capacity bug,
and ignored publish as `GetFreeInputsFor()`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1852`

### GetFreeOutputsFor

```cpp
status_t GetFreeOutputsFor(const media_node& node, media_output* _freeOutputsBuffer, int32 bufferCapacity, int32* _foundCount, media_type filterType = …);
```

The producer form of `GetFreeInputsFor()`. A free output has destination
`media_destination::null`. The node must be a `B_BUFFER_PRODUCER`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1892`

### GetConnectedOutputsFor

```cpp
status_t GetConnectedOutputsFor(const media_node& node, media_output* _activeOutputsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Copies producer outputs whose destination is not `media_destination::null`.
Same capacity and error behavior as `GetFreeOutputsFor()`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1945`

### GetAllOutputsFor

```cpp
status_t GetAllOutputsFor(const media_node& node, media_output* _outputsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Copies every output the producer returns. Same capacity and error behavior
as `GetFreeOutputsFor()`.

Source: `src/kanso/kits/media/MediaRoster.cpp:1991`

### StartWatching

```cpp
status_t StartWatching(const BMessenger& target);
status_t StartWatching(const BMessenger& target, int32 notificationType);
status_t StartWatching(const BMessenger& target, const media_node& node, int32 notificationType);
```

An invalid messenger is `B_BAD_VALUE`. The one-argument form registers
`B_MEDIA_WILDCARD` for `media_node::null`. The node form rejects an invalid
node with `B_MEDIA_BAD_NODE`. A type the notification table rejects is
`B_BAD_VALUE`. Server-start and server-quit are legal only without a node.
Parameter, format, web, new-value, and node-stopped notices are legal only
with a node.

`B_MEDIA_SERVER_STARTED` and `B_MEDIA_SERVER_QUIT` are stored on this
roster. Every other type, including the wildcard form, is sent to the media
server. The server answers `B_NOT_SUPPORTED` and does not keep the messenger.
The return value is whether that message was delivered, not the server's
error, so a delivered request still returns `B_OK`.

Source: `src/kanso/kits/media/MediaRoster.cpp:2031`, `src/kanso/kits/media/MediaRoster.cpp:2044`, `src/kanso/kits/media/MediaRoster.cpp:2066`

### StopWatching

```cpp
status_t StopWatching(const BMessenger& target);
status_t StopWatching(const BMessenger& target, int32 notificationType);
status_t StopWatching(const BMessenger& target, const media_node& node, int32 notificationType);
```

The mirror of `StartWatching()`. The messenger is not checked, so a dead
target can still be removed. The same split applies: server start and quit
are removed from this roster, and every other type is sent to the media
server, which does not keep a list. The node form still rejects an invalid
node and a type the table rejects.

Source: `src/kanso/kits/media/MediaRoster.cpp:2089`, `src/kanso/kits/media/MediaRoster.cpp:2099`, `src/kanso/kits/media/MediaRoster.cpp:2114`

### RegisterNode

```cpp
status_t RegisterNode(BMediaNode* node);
```

Registers a local node with add-on id `-1` and flavor 0. `NULL` is
`B_BAD_VALUE`. The server stores name, kinds, control port, team, and the
node's current time-source id, and returns the new id, which is written into
the node. The first output format is included for a producer, so the server
can classify a video input. A full table (64 nodes) is `B_NO_MEMORY`.

On success the server reference count starts at 1. A `B_TIME_SOURCE` gets
`FinishCreate()`. `NodeRegistered()` runs on the caller's thread. Existing
inputs and outputs are read by direct call, not through the port, and the
publish that follows is `B_NOT_SUPPORTED`. A `B_MEDIA_NODE_CREATED` message
is sent to the server, which does not fan it out.

Source: `src/kanso/kits/media/MediaRoster.cpp:2134`

### UnregisterNode

```cpp
status_t UnregisterNode(BMediaNode* node);
```

`NULL` is `B_BAD_VALUE`. A node whose kinds include
`NODE_KIND_NO_REFCOUNTING`, or whose id is already the unregistered id,
returns `B_OK`. A non-zero local reference count is traced and the call
continues. A `B_MEDIA_NODE_DELETED` message is sent before the server
answers. The server marks the record unused, clears a default-node role that
pointed at it, and returns `B_OK` even when the id was unknown. The node's
id is then set to the unregistered id. When the reply names an add-on, that
add-on's flavor count is decremented and the add-on is scheduled to unload
later. This does not delete the object.

Source: `src/kanso/kits/media/MediaRoster.cpp:2265`

### SetTimeSourceFor

```cpp
status_t SetTimeSourceFor(media_node_id node, media_node_id timeSource);
```

An id less than or equal to 0 is `B_BAD_VALUE`. Otherwise it clones `node`,
writes `NODE_SET_TIMESOURCE` to that port, releases the clone, and then sends
`SERVER_SET_NODE_TIMESOURCE`. The server answers `B_NOT_SUPPORTED`, so a node
that accepted the command still produces that error here. If the write
fails, `ReleaseNode()` replaces that status before the server request, so
the write error is not returned when the release succeeds.

Source: `src/kanso/kits/media/MediaRoster.cpp:2390`

### GetParameterWebFor

```cpp
status_t GetParameterWebFor(const media_node& node, BParameterWeb** _web);
```

The node must be valid and a `B_CONTROLLABLE`. A `NULL` `_web` is
`B_BAD_VALUE`. It asks the node to flatten its web into an area, trying
1, 4, 16, 64, 128, then 256 pages. The area is cloneable and the memfd is
sent when the node is in another team. A reply size of 0 returns a new empty
web and `B_OK`. The caller deletes it. A positive size is unflattened into a
new web. A failed query is returned as `B_ERROR`, not the port status. A web
larger than 256 pages is `B_ERROR`.

Source: `src/kanso/kits/media/MediaRoster.cpp:2447`

### StartControlPanel

```cpp
status_t StartControlPanel(const media_node& node, BMessenger* _messenger = …);
```

Sends `CONTROLLABLE_START_CONTROL_PANEL` to the node port and returns that
query's status. There is no kind check and no `NULL` check on the node. When
the reply's team is not `-1` and `_messenger` is not `NULL`, `_messenger`
becomes a messenger for that team with a `NULL` handler. A team of `-1`
leaves `_messenger` unchanged and still returns `B_OK` if the query did.

Source: `src/kanso/kits/media/MediaRoster.cpp:2526`

### GetDormantNodes

```cpp
status_t GetDormantNodes(dormant_node_info* _info, int32* _inOutCount, const media_format* _hasInput = …, const media_format* _hasOutput = …, const char* name = …, uint64 requireKinds = …, uint64 denyKinds = …);
```

Sends `SERVER_GET_DORMANT_NODES`. The server answers `B_NOT_SUPPORTED`. A
`NULL` buffer, a `NULL` count, or a count less than or equal to 0 is
`B_BAD_VALUE`. On the server error the count is left as the caller passed it.

Source: `src/kanso/kits/media/MediaRoster.cpp:2549`

### InstantiateDormantNode

```cpp
status_t InstantiateDormantNode(const dormant_node_info& info, media_node* _node, uint32 flags);
status_t InstantiateDormantNode(const dormant_node_info& info, media_node* _node);
```

The two-argument form passes flags 0. `NULL` `_node` or an add-on id less
than or equal to 0 is `B_BAD_VALUE`. Flavor info comes from
`SERVER_GET_DORMANT_FLAVOR_INFO`, which the server rejects, so this returns
`B_NAME_NOT_FOUND` before a node is created. A global flavor would be sent
to the add-on port, and that port answers `B_NOT_SUPPORTED` as well. On
failure `*_node` is set to `media_node::null` only after the flavor lookup
has succeeded. The flavor-lookup failure leaves `*_node` untouched.

Source: `src/kanso/kits/media/MediaRoster.cpp:2740`, `src/kanso/kits/media/MediaRoster.cpp:2846`

### GetDormantNodeFor

```cpp
status_t GetDormantNodeFor(const media_node& node, dormant_node_info* _info);
```

Sends `SERVER_GET_DORMANT_NODE_FOR`. The server answers `B_NOT_SUPPORTED`.
`NULL` `_info` is `B_BAD_VALUE`. An invalid node is `B_MEDIA_BAD_NODE`.

Source: `src/kanso/kits/media/MediaRoster.cpp:2854`

### GetDormantFlavorInfoFor

```cpp
status_t GetDormantFlavorInfoFor(const dormant_node_info& info, dormant_flavor_info* _flavor);
```

Sends `SERVER_GET_DORMANT_FLAVOR_INFO` for `info.addon` and `info.flavor_id`.
The server answers `B_NOT_SUPPORTED`. A `NULL` `_flavor` is `B_BAD_VALUE`.
The reply buffer is 16300 bytes, freed before the return.

Source: `src/kanso/kits/media/MediaRoster.cpp:2917`

### GetLatencyFor

```cpp
status_t GetLatencyFor(const media_node& producer, bigtime_t* _latency);
```

Queries `PRODUCER_GET_LATENCY` on the node port. The node must be a valid
`B_BUFFER_PRODUCER`. `NULL` `_latency` is `B_BAD_VALUE`. On success
`*_latency` is the producer's reply. The default producer implementation
walks its outputs and returns the largest downstream latency.

Source: `src/kanso/kits/media/MediaRoster.cpp:2928`

### GetInitialLatencyFor

```cpp
status_t GetInitialLatencyFor(const media_node& producer, bigtime_t* _latency, uint32* _flags = …);
```

Queries `PRODUCER_GET_INITIAL_LATENCY`. Same node checks as
`GetLatencyFor()`. On success `*_latency` is the value stored by
`SetInitialLatency()`, and `*_flags` is written when the pointer is not
`NULL`. The default is 0 latency and flags 0.

Source: `src/kanso/kits/media/MediaRoster.cpp:2954`

### GetStartLatencyFor

```cpp
status_t GetStartLatencyFor(const media_node& timeSource, bigtime_t* _latency);
```

Queries `TIMESOURCE_GET_START_LATENCY`. The node must be a valid
`B_TIME_SOURCE`. `NULL` `_latency` is `B_BAD_VALUE`. On success `*_latency`
is the reply.

Source: `src/kanso/kits/media/MediaRoster.cpp:2984`

### GetFileFormatsFor

```cpp
status_t GetFileFormatsFor(const media_node& fileInterface, media_file_format* _formatsBuffer, int32* _inOutNumInfos);
```

The node must be a valid `B_FILE_INTERFACE`. A `NULL` count or a count below
1 is `B_BAD_VALUE`. It creates an area of the requested size, rounded up to
a page, without `B_CLONEABLE_AREA`, and queries `FILEINTERFACE_GET_FORMATS`.
On success it copies `filled_slots` formats and sets the count to that. It
does not check that `filled_slots` fits the buffer, and it does not check
that `_formatsBuffer` is not `NULL`.

Source: `src/kanso/kits/media/MediaRoster.cpp:3012`

### SetRefFor

```cpp
status_t SetRefFor(const media_node& fileInterface, const entry_ref& file, bool createAndTruncate, bigtime_t* _length);
```

The node must be a valid `B_FILE_INTERFACE`. It sends `FILEINTERFACE_SET_REF`
with the device, directory, name, the create flag, and `*_length` when that
pointer is not `NULL`. When `createAndTruncate` is false and `_length` is
not `NULL`, `*_length` is replaced with the reply duration. The name is
copied with `strcpy` into a `B_FILE_NAME_LENGTH` buffer.

Source: `src/kanso/kits/media/MediaRoster.cpp:3055`

### GetRefFor

```cpp
status_t GetRefFor(const media_node& node, entry_ref* _ref, BMimeType* mimeType = …);
```

The node must be a valid `B_FILE_INTERFACE`. `NULL` `_ref` is `B_BAD_VALUE`.
It queries `FILEINTERFACE_GET_REF` and writes the entry ref. When `mimeType`
is not `NULL` it is set from the reply's mime string.

Source: `src/kanso/kits/media/MediaRoster.cpp:3088`

### SniffRefFor

```cpp
status_t SniffRefFor(const media_node& fileInterface, const entry_ref& ref, BMimeType* _mimeType, float* _capability);
```

The node must be a valid `B_FILE_INTERFACE`. A `NULL` mime type or capability
pointer is `B_BAD_VALUE`. It queries `FILEINTERFACE_SNIFF_REF` and writes the
mime type and capability from the reply.

Source: `src/kanso/kits/media/MediaRoster.cpp:3119`

### SniffRef

```cpp
status_t SniffRef(const entry_ref& ref, uint64 requireNodeKinds, dormant_node_info* _node, BMimeType* _mimeType = …);
```

`NULL` `_node` is `B_BAD_VALUE`. It asks `GetDormantNodes()` for up to 30
file-interface nodes matching `requireNodeKinds`. That query is
`B_NOT_SUPPORTED`, so this returns `B_ERROR`. The loop that would
instantiate each node and keep the one whose sniff returns exactly `1.0` does
not run. In that loop the matching node is not released, a lesser capability
is discarded, and `_mimeType` is never assigned.

Source: `src/kanso/kits/media/MediaRoster.cpp:3155`

### GetDormantNodeForType

```cpp
status_t GetDormantNodeForType(const BMimeType& type, uint64 requireNodeKinds, dormant_node_info* _info);
```

Prints that it is unimplemented and returns `B_ERROR`. The arguments are
not read.

Source: `src/kanso/kits/media/MediaRoster.cpp:3215`

### GetReadFileFormatsFor

```cpp
status_t GetReadFileFormatsFor(const dormant_node_info& node, media_file_format* _readFormatsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Prints that it is unimplemented and returns `B_ERROR`. The arguments are
not read.

Source: `src/kanso/kits/media/MediaRoster.cpp:3224`

### GetWriteFileFormatsFor

```cpp
status_t GetWriteFileFormatsFor(const dormant_node_info& node, media_file_format* _writeFormatsBuffer, int32 bufferCapacity, int32* _foundCount);
```

Prints that it is unimplemented and returns `B_ERROR`. The arguments are
not read.

Source: `src/kanso/kits/media/MediaRoster.cpp:3233`

### GetFormatFor

```cpp
status_t GetFormatFor(const media_output& output, media_format* _inOutFormat, uint32 flags = …);
status_t GetFormatFor(const media_input& input, media_format* _inOutFormat, uint32 flags = …);
status_t GetFormatFor(const media_node& node, media_format* _inOutFormat, float quality = …);
```

The output form queries `PRODUCER_FORMAT_SUGGESTION_REQUESTED` with type
`B_MEDIA_UNKNOWN_TYPE` and quality 0. `flags` is ignored. The output's node
must be a producer and the source port must be positive. On success
`*_inOutFormat` is the suggestion.

The input form queries `CONSUMER_ACCEPT_FORMAT` with a cleared wildcard
format. `flags` is ignored. The input's node must be a consumer and the
destination port must be positive.

The node form checks the pointer, the node, and that it is a producer or a
consumer, then returns `B_ERROR`. `quality` is ignored.

Source: `src/kanso/kits/media/MediaRoster.cpp:3242`, `src/kanso/kits/media/MediaRoster.cpp:3271`, `src/kanso/kits/media/MediaRoster.cpp:3300`

### GetNodeAttributesFor

```cpp
ssize_t GetNodeAttributesFor(const media_node& node, media_node_attribute* outArray, size_t inMaxCount);
```

An invalid node returns `B_MEDIA_BAD_NODE`. It creates an area, queries
`NODE_GET_ATTRIBUTES_FOR`, and on success copies `reply.filled_count`
attributes into `outArray` and returns that count. The area is not
cloneable. `memset` of the mapping runs before the area is checked, so a
failed `create_area` passes a null pointer to `memset` and returns
`B_NO_MEMORY` only if that returns. A failed query returns without deleting
the area. `filled_count` is not checked against `inMaxCount`. The node's
default `GetNodeAttributes()` returns `B_ERROR` and leaves `filled_count`
uninitialized. If cloning the area in the node fails, the node does not
reply, and this waits until the 15 second port timeout.

Source: `src/kanso/kits/media/MediaRoster.cpp:3316`

### NodeIDFor

```cpp
media_node_id NodeIDFor(port_id sourceOrDestinationPort);
```

Asks the server which registered node owns `sourceOrDestinationPort`.
Returns that id, or `-1` when the query fails. An unknown port is
`B_NAME_NOT_FOUND` from the server, which this turns into `-1`.

Source: `src/kanso/kits/media/MediaRoster.cpp:3358`

### GetInstancesFor

```cpp
status_t GetInstancesFor(media_addon_id addon, int32 flavor, media_node_id* _id, int32* _inOutCount = …);
```

Sends `SERVER_GET_INSTANCES_FOR`. The server answers `B_NOT_SUPPORTED`.
`NULL` `_id` is `B_BAD_VALUE`. A count pointer whose value is less than or
equal to 0 is `B_BAD_VALUE`. A `NULL` count asks for one id.

Source: `src/kanso/kits/media/MediaRoster.cpp:3380`

### AudioBufferSizeFor

```cpp
ssize_t AudioBufferSizeFor(int32 channelCount, uint32 sampleFormat, float frameRate, bus_type busType = …);
```

Returns `(sampleFormat & 0xf) * channelCount * frames`. `frames` is
`frameRate` times the duration in seconds, truncated toward zero. ISA and
PCMCIA use a duration of 25000 microseconds. Every other bus type, including
the default, uses 10000. The low four bits of `B_AUDIO_CHAR`,
`B_AUDIO_SHORT`, `B_AUDIO_INT`, and `B_AUDIO_FLOAT` are 1, 2, 4, and 4.
The arguments are not checked. The function also prints the suggestion.

Source: `src/kanso/kits/media/MediaRoster.cpp:3423`

### MediaFlags

```cpp
static ssize_t MediaFlags(media_flags cap, void* buffer, size_t maxSize);
```

Prints that it is unimplemented and returns 0. `cap`, `buffer`, and
`maxSize` are not read. The comment above the function says 0 means the
capability is present but has no data. That is what every cap gets.

Source: `src/kanso/kits/media/MediaRoster.cpp:3449`

### MessageReceived

```cpp
virtual void MessageReceived(BMessage* message);
```

Handles roster traffic on the looper thread. Notification requests and
cancellations for server start and quit are inserted into or removed from
the local list. `B_SOME_APP_LAUNCHED` for the media server or the add-on
signature reconnects when `IsRunning()` is true. `B_SOME_APP_QUIT` for those
signatures sends `B_MEDIA_SERVER_QUIT` to local watchers when the server is
no longer running. `MEDIA_SERVER_ALIVE` sends `B_MEDIA_SERVER_STARTED` to
those watchers. `NODE_FINAL_RELEASE` calls `Release()` on the node pointer
in the message. Anything else goes to `BLooper`.

Source: `src/kanso/kits/media/MediaRoster.cpp:3460`

### QuitRequested

```cpp
virtual bool QuitRequested();
```

Returns true, so the looper exits. The destructor clears the global roster
pointer. A caller that locks this looper and quits it drops the instance
`Roster()` would have returned.

Source: `src/kanso/kits/media/MediaRoster.cpp:3619`

### Overrides

- `ResolveSpecifier`: forwards to `BLooper`.
- `GetSupportedSuites`: forwards to `BLooper`.

Source: `src/kanso/kits/media/MediaRoster.cpp:3627`, `src/kanso/kits/media/MediaRoster.cpp:3635`
