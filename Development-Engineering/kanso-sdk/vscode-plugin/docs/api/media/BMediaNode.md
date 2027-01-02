# BMediaNode

- Header: `<MediaNode.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base of every media node. The constructor makes a control port of 64
messages and sets the reference count to 1. It does not register with the
roster and it does not pick a time-source object. The time-source id starts
as 1, the synthetic system clock, and the run mode starts as
`B_INCREASE_LATENCY`. Destroy a node with `Release()`, not `delete`.
`Release()` is what unregisters it.

`BMediaNode` is a virtual base of producers and consumers. The most derived
class is what actually runs this constructor.

`WaitForMessage()` is the control-port loop. It calls the base
`HandleMessage()` for a range before any override. A subclass that needs
start, stop, or seek behavior overrides those hooks. Overriding
`HandleMessage()` does not see the messages the base already accepted.

## Methods

### Constructor

```cpp
BMediaNode(const char* name);
```

Copies `name` into a `B_MEDIA_NAME_LENGTH` buffer, or leaves it empty when
`name` is `NULL`. Creates the control port named with that buffer. The port
is not checked. The node id is the "just created" id, `-1`, until
`BMediaRoster::RegisterNode()`. Kinds start at 0. `AddNodeKind()` is how a
derived constructor adds `B_BUFFER_PRODUCER` and the other kind bits.

Source: `src/kanso/kits/media/MediaNode.cpp:368`

### Acquire

```cpp
BMediaNode* Acquire();
```

Adds one to the reference count and returns `this`. When the count was 0,
it also records the node on the roster's local list. A missing roster does
not change that return. The constructor already sets the count to 1, so the
first `Acquire()` does not take that path.

Source: `src/kanso/kits/media/MediaNode.cpp:174`

### Release

```cpp
BMediaNode* Release();
```

Subtracts one from the reference count. When the count was 1, so this call
makes it 0, it drops the local roster entry, asks the roster to save the
configuration when `AddOn()` is not `NULL`, and calls `DeleteHook()`. The
default hook unregisters the node and deletes it. This then returns `NULL`.
If `DeleteHook()` does not return `B_OK`, the count is raised again with
`Acquire()` and `this` is returned. If the roster itself cannot be created,
the count stays 0 and `this` is returned, so a later `Release()` does not
see a count of 1. Any other count returns `this` and does not delete.

Source: `src/kanso/kits/media/MediaNode.cpp:188`

### Name

```cpp
const char* Name() const;
```

Returns the name stored by the constructor. The pointer stays valid for the
life of the node. It is not a copy for the caller to free.

Source: `src/kanso/kits/media/MediaNode.cpp:218`

### ID

```cpp
media_node_id ID() const;
```

Returns the node id. Before registration that is `-1`. After
`UnregisterNode()` it is `-2`.

Source: `src/kanso/kits/media/MediaNode.cpp:226`

### Kinds

```cpp
uint64 Kinds() const;
```

Returns the kind bits masked with `NODE_KIND_USER_MASK`, the low 32 bits.
`NODE_KIND_NO_REFCOUNTING` and `NODE_KIND_SHADOW_TIMESOURCE` are above that
mask and are not visible here.

Source: `src/kanso/kits/media/MediaNode.cpp:234`

### Node

```cpp
media_node Node() const;
```

Fills a `media_node` from `ID()`, `ControlPort()`, and `Kinds()`, and sets
the team to this process. `ControlPort()` is virtual, so a derived class
can start its port thread as a side effect of this call.

Source: `src/kanso/kits/media/MediaNode.cpp:242`

### RunMode

```cpp
run_mode RunMode() const;
```

Returns the stored run mode. The constructor sets `B_INCREASE_LATENCY`.
`SetRunMode()` and the `NODE_SET_RUN_MODE` message change it.

Source: `src/kanso/kits/media/MediaNode.cpp:257`

### TimeSource

```cpp
BTimeSource* TimeSource() const;
```

Returns the cached time-source object. The first call builds one for
`fTimeSourceID` through the roster's time-source manager and registers this
node with `AddMe()`. The node holds that reference. The destructor releases
it. A caller must not `Release()` the pointer this returns. A later call
returns the same pointer and does not add a reference. `NULL` when the
shadow cannot be created.

Source: `src/kanso/kits/media/MediaNode.cpp:265`

### ControlPort

```cpp
virtual port_id ControlPort() const;
```

Returns the control port created in the constructor. A failed `create_port`
leaves a negative id, and this still returns it.

Source: `src/kanso/kits/media/MediaNode.cpp:300`

### AddOn

```cpp
virtual BMediaAddOn* AddOn(int32* internalID) const;
```

Pure virtual. There is no base body. A node built inside an application
returns `NULL`. A node built from an add-on returns that add-on and writes
the flavor's internal id to `internalID` when the pointer is not `NULL`.
`Release()` uses a non-`NULL` result as the signal to save configuration.

Source: `src/kanso/libs/include/kanso/media/MediaNode.h:168`

### ReportError

```cpp
status_t ReportError(node_error what, const BMessage* info = …);
```

Accepts only the eight `B_NODE_FAILED_*` and `B_NODE_IN_DISTRESS` codes.
Anything else returns `B_BAD_VALUE` and sends nothing. A legal code is sent
to the media server as `B_MEDIA` error notification, with `be:node_id` set
to this node's id. `info` is copied as the message body when it is not
`NULL`. The server does not keep watchers, so delivery to the server is
still success. The return is that delivery status.

Source: `src/kanso/kits/media/MediaNode.cpp:308`

### NodeStopped

```cpp
status_t NodeStopped(bigtime_t performanceTime);
```

Prints that it is unimplemented, sends `B_MEDIA_NODE_STOPPED` and `when`
to the media server, and returns `B_OK`. It does not call
`ProducerDataStatus()` on downstream consumers. The server does not fan the
message out.

Source: `src/kanso/kits/media/MediaNode.cpp:335`

### TimerExpired

```cpp
void TimerExpired(bigtime_t notifyPerformanceTime, int32 cookie, status_t error = …);
```

Writes `error` to the port in `cookie`. `BMediaRoster::SyncToNode()` passes
its wait port as that cookie. `notifyPerformanceTime` is only traced. A
failed write is traced and ignored. The default `error` is `B_OK`.

Source: `src/kanso/kits/media/MediaNode.cpp:358`

### WaitForMessage

```cpp
status_t WaitForMessage(bigtime_t waitUntil, uint32 flags = …, void* _reserved_ = …);
```

Reads one control-port message. `flags` and `_reserved_` are not read. The
wait is an absolute timeout of `waitUntil` on a peek. `B_INTERRUPTED` retries.
Any other peek error, including `B_TIMED_OUT`, is returned. The following
read allows one second. A message larger than `B_MEDIA_MESSAGE_SIZE` (16384)
does not fit the stack buffer.

`GENERAL_PURPOSE_WAKEUP` returns `B_OK` without dispatch. A node-range
message is given to `BMediaNode::HandleMessage` first, not to the override.
If that returns `B_OK`, the override is not called. Producer, consumer, file
interface, controllable, and time-source ranges then call that base class's
`HandleMessage` the same way. Only a message those base handlers reject is
passed to the virtual `HandleMessage()`. If that also rejects it,
`HandleBadMessage()` runs and this returns `B_ERROR`.

A file descriptor on the message is imported as an area for the parameter-web
and parameter-data codes, and the area is deleted before this returns. The
reply team is the sender recorded by the peek.

Source: `src/kanso/kits/media/MediaNode.cpp:423`

### Start

```cpp
virtual void Start(bigtime_t atPerformanceTime);
```

The base body does nothing. `NODE_START` from the roster calls this on the
control thread. `BMediaEventLooper` replaces it.

Source: `src/kanso/kits/media/MediaNode.cpp:573`

### Stop

```cpp
virtual void Stop(bigtime_t atPerformanceTime, bool immediate);
```

The base body does nothing. `NODE_STOP` calls this. `immediate` is forwarded
from `StopNode()`.

Source: `src/kanso/kits/media/MediaNode.cpp:587`

### Seek

```cpp
virtual void Seek(bigtime_t toMediaTime, bigtime_t atPerformanceTime);
```

The base body does nothing. `NODE_SEEK` calls this. `NODE_ROLL` also calls
it when the media time is not `B_INFINITE_TIMEOUT`.

Source: `src/kanso/kits/media/MediaNode.cpp:601`

### SetRunMode

```cpp
virtual void SetRunMode(run_mode mode);
```

Stores `mode`. `NODE_SET_RUN_MODE` stores the mode and then calls this, so
an override runs after `RunMode()` already returns the new value.

Source: `src/kanso/kits/media/MediaNode.cpp:616`

### TimeWarp

```cpp
virtual void TimeWarp(bigtime_t atRealTime, bigtime_t toPerformanceTime);
```

The base body does nothing. `NODE_TIME_WARP` calls this. The roster has no
public wrapper that sends that command.

Source: `src/kanso/kits/media/MediaNode.cpp:631`

### Preroll

```cpp
virtual void Preroll();
```

The base body does nothing. `NODE_PREROLL` calls this and does not wait for
a reply. `PrerollNode()` has already returned once the command was written.

Source: `src/kanso/kits/media/MediaNode.cpp:639`

### SetTimeSource

```cpp
virtual void SetTimeSource(BTimeSource* timeSource);
```

Returns immediately when `timeSource` is `NULL` or is already the cached
object. Any other pointer calls `debugger()` and does not change the
assignment. `NODE_SET_TIMESOURCE` updates the id, drops the old object, and
calls `TimeSource()` before this hook, so the hook sees the object that is
already current and does not hit the debugger. Call
`BMediaRoster::SetTimeSourceFor()` to change a node's clock.

Source: `src/kanso/kits/media/MediaNode.cpp:647`

### HandleMessage

```cpp
virtual status_t HandleMessage(int32 message, const void* data, size_t size);
```

Handles the node-range commands. Returns `B_OK` when the code is one of the
following, and `B_ERROR` otherwise. `WaitForMessage()` uses that `B_OK` to
skip the override.

`NODE_FINAL_RELEASE` posts the same code to the roster, which calls
`Release()` on the looper thread. `NODE_START`, `NODE_STOP`, `NODE_SEEK`,
`NODE_TIME_WARP`, and `NODE_PREROLL` call the matching hooks.
`NODE_SET_RUN_MODE` stores the mode and calls `SetRunMode()`. `NODE_ROLL`
seeks when `seek_media_time` is not `B_INFINITE_TIMEOUT`, then calls
`Start()` and `Stop(..., false)`. The roster's default roll time is the
negative of that constant, so the default does seek.

`NODE_SYNC_TO` calls `AddTimer()` with the caller's wait port as the cookie
and replies with that status. The default `AddTimer()` is `B_ERROR`, so
`SyncToNode()` fails at once. `NODE_SET_TIMESOURCE` is described under
`SetTimeSource()`. An unchanged id returns `B_OK` without building an
object. `NODE_GET_TIMESOURCE` replies with the stored id.

`NODE_GET_ATTRIBUTES_FOR` clones the caller's area and calls
`GetNodeAttributes()`. The default of that hook is `B_ERROR`, and
`filled_count` is left uninitialized in that case. A failed `clone_area`
returns `B_NO_MEMORY` without a reply, so the roster waits out the 15 second
port timeout. `NODE_REQUEST_COMPLETED` calls `RequestCompleted()`.

There is no size check before the casts.

Source: `src/kanso/kits/media/MediaNode.cpp:663`

### HandleBadMessage

```cpp
void HandleBadMessage(int32 code, const void* buffer, size_t size);
```

Called when every handler has rejected the message. A code outside the span
from the first node message through the last time-source message is logged
and not answered. A code inside that span is answered with `B_ERROR`, so the
roster's query does not sit until timeout. `size` is only traced.

Source: `src/kanso/kits/media/MediaNode.cpp:888`

### AddNodeKind

```cpp
void AddNodeKind(uint64 kind);
```

ORs `kind` into the stored kinds. Derived constructors call this. It does
not tell the server. The server sees the kinds later, at `RegisterNode()`.

Source: `src/kanso/kits/media/MediaNode.cpp:908`

### RequestCompleted

```cpp
virtual status_t RequestCompleted(const media_request_info& info);
```

The base body ignores `info` and returns `B_OK`. `NODE_REQUEST_COMPLETED`
calls this. Producers send that command after a clipping, format, enable,
or buffer-group request when the destination port is positive.

Source: `src/kanso/kits/media/MediaNode.cpp:949`

### DeleteHook

```cpp
virtual status_t DeleteHook(BMediaNode* node);
```

`Release()` calls this with `this` when the count hits zero. Unless the
kinds include `NODE_KIND_SHADOW_TIMESOURCE`, this unregisters the node.
It then `delete`s `this` and returns `B_OK`. `node` and `this` are the same
object. An override that returns an error makes `Release()` keep the node.
An override that returns `B_OK` without deleting leaks the object, and
`Release()` still returns `NULL`.

Source: `src/kanso/kits/media/MediaNode.cpp:966`

### NodeRegistered

```cpp
virtual void NodeRegistered();
```

The base body does nothing. `BMediaRoster::RegisterNode()` calls it on the
caller's thread after the server has assigned the id, and before inputs and
outputs are published.

Source: `src/kanso/kits/media/MediaNode.cpp:979`

### GetNodeAttributes

```cpp
virtual status_t GetNodeAttributes(media_node_attribute* _attributes, size_t inMaxCount);
```

The base body ignores the buffer and the count and returns `B_ERROR`. A
derived class fills at most `inMaxCount` attributes. The roster's reply
counts a prefix of entries whose `what` is greater than 0, and only when
this returns `B_OK`.

Source: `src/kanso/kits/media/MediaNode.cpp:989`

### AddTimer

```cpp
virtual status_t AddTimer(bigtime_t atPerformanceTime, int32 cookie);
```

The base body ignores both arguments and returns `B_ERROR`. `NODE_SYNC_TO`
uses that status as the reply. A node that supports `SyncToNode()` overrides
this, and later calls `TimerExpired()` with `cookie` equal to the wait port.

Source: `src/kanso/kits/media/MediaNode.cpp:1000`

### NewChangeTag

```cpp
static int32 NewChangeTag();
```

Returns the previous value of a process-wide counter and adds one. The
counter starts at 0, so the first tag is 0. Consumer requests that notify
the producer call this and pass the tag back to the caller when a tag
pointer was provided. The tag is what `RequestCompleted()` is supposed to
match. The counter is not per node.

Source: `src/kanso/kits/media/MediaNode.cpp:1072`
