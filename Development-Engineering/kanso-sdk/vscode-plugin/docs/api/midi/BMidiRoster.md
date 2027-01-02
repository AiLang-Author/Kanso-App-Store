# BMidiRoster

- Header: `<MidiRoster.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The list of MIDI endpoints for this process. There is no `midi_server`. The
static methods open the ALSA sequencer and keep one background reader. PipeWire
is only a name passed to that open: when `RuntimeFile("pipewire-0")` exists and
`KANSO_AUDIO_BACKEND` is not `"alsa"`, the open is tried on `"pipewire"` and a
failure falls through to `"default"`. `KANSO_AUDIO_BACKEND=pipewire` forces the
`"pipewire"` attempt even when that socket is missing. `=alsa` skips it. After a
failed `"default"` open there are no endpoints of other clients. Local ones still work
inside this process.

`MidiRoster()` returns a process-wide object whose looper and server messenger
stay `NULL`. The other methods do not use that object. They share one
`BLocker` and a vector of endpoints. Every `Next*` and `Find*` call holds that
lock and queries every sequencer client again.

A returned endpoint has been `Acquire()`d. Call `Release()` once when you are
done with it. `Next*` returns only remote endpoints that are still registered.
A `BMidiLocalProducer` or `BMidiLocalConsumer` in this process is not in that
walk. `Find*` can still return it by id.

## Methods

### NextEndpoint

```cpp
static BMidiEndpoint* NextEndpoint(int32* id);
```

Returns `NULL` when `id` is `NULL` or the roster lock cannot be taken. `*id`
is left as it was.

Otherwise scans the sequencer, then returns the registered remote endpoint
whose id is the smallest one strictly greater than `*id`, and sets `*id` to
that id. The endpoint is `Acquire()`d. Returns `NULL` when none is greater,
and does not change `*id`. Local endpoints are skipped, registered or not.

Pass `0` in `*id` to start from the lowest id. Remote ids are
`((client + 1) << 16) | (port + 1)`. When that value is already used, the
other half of the same port gets the same value with bit `0x40000000` set.
The bit is not "this one is a consumer": the scan creates the read side
(producer) first and the write side (consumer) second, and the second object
is the one that takes the bit. A port with only one direction keeps the value
without the bit. This process's own sequencer client, and the system client,
are not turned into remote endpoints. A port that can both read and write
becomes two endpoints. The name is the port name, or `"MIDI"` when the
sequencer gives none, cut to 127 bytes.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1700`

### NextProducer

```cpp
static BMidiProducer* NextProducer(int32* id);
```

Walks `NextEndpoint()` until the endpoint is a producer, and `Release()`s each
one that is not. The producer is still acquired. Returns `NULL` when the walk
ends. Same `id` rules, including the skip of local endpoints.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1728`

### NextConsumer

```cpp
static BMidiConsumer* NextConsumer(int32* id);
```

Same as `NextProducer()`, for consumers.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1741`

### FindEndpoint

```cpp
static BMidiEndpoint* FindEndpoint(int32 id, bool localOnly = false);
```

Returns `NULL` when the lock cannot be taken, the id is not in the vector, or
the endpoint is remote and either `localOnly` is true or it is not registered.
A local endpoint is returned in both cases, registered or not. `localOnly`
false does not mean "remote only": locals are still returned.

The result is `Acquire()`d. One `Release()` drops that hold. A live remote is
not deleted by that `Release()`; a local whose count hits zero is.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1754`

### FindProducer

```cpp
static BMidiProducer* FindProducer(int32 id, bool localOnly = false);
```

`FindEndpoint()`. When the endpoint exists and is not a producer, it is
`Release()`d and this returns `NULL`. A producer is returned still acquired.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1770`

### FindConsumer

```cpp
static BMidiConsumer* FindConsumer(int32 id, bool localOnly = false);
```

Same as `FindProducer()`, for consumers.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1782`

### StartWatching

```cpp
static void StartWatching(const BMessenger* msngr);
```

Returns immediately when `msngr` is `NULL` or the lock cannot be taken. The
previous watcher, if any, is left in place in both of those cases.

Otherwise deletes the previous watcher, keeps a copy of `msngr`, and scans the
sequencer. One watcher exists. A second call replaces the first and does not
tell the first messenger.

After the scan it sends one `B_MIDI_EVENT` (`'MIDI'`) per registered remote
endpoint, with `be:op` set to `B_MIDI_REGISTERED`, `be:id` the endpoint id,
and `be:type` `"consumer"` or `"producer"`. It does not check
`SendMessage()`. The sends happen after the lock is dropped. Local endpoints
are not in this list.

The scan itself also notifies the watcher it just installed. A port that
appears during this scan therefore gets `B_MIDI_REGISTERED` twice: once from
the scan and once from the list. A port that disappeared during the scan gets
`B_MIDI_UNREGISTERED` from the scan and is not in the list. Later connects and
disconnects are sent from the reader thread with the same `what`, `be:op`,
`be:id`, and `be:type`. `SendMessage()` is not checked there either.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1794`

### StopWatching

```cpp
static void StopWatching();
```

Deletes the watcher and sets it to `NULL`. Does nothing when the lock cannot
be taken, and then the old watcher keeps receiving. Sends no message.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1826`

### Register

```cpp
static status_t Register(BMidiEndpoint* endp);
```

Returns `B_BAD_VALUE` when `endp` is `NULL`. Otherwise returns whatever
`endp->Register()` returns. This function does not look at the endpoint itself.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1837`

### Unregister

```cpp
static status_t Unregister(BMidiEndpoint* endp);
```

Returns `B_BAD_VALUE` when `endp` is `NULL`. Otherwise returns
`endp->Unregister()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1846`

### MidiRoster

```cpp
static BMidiRoster* MidiRoster();
```

Returns the address of a function-local static `BMidiRoster`. The constructor
sets the private looper and server messenger to `NULL` and nothing writes them
again. The destructor is empty. Do not delete the pointer. Calling this is
not required before `NextEndpoint()` or `StartWatching()`: those do not touch
this object. Creating a local endpoint does call it, and then stores the
endpoint in the shared vector, not in the object.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1854`
