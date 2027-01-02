# BMidiProducer

- Header: `<MidiProducer.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A MIDI endpoint that sends. The constructor is private. Remote producers come
from `BMidiRoster` for sequencer ports that can be subscribed to. Local ones
are `BMidiLocalProducer`, which is where the spray methods live. This class
only connects and lists consumers.

A connection is an entry in this producer's list plus, when either side is
remote, an ALSA port subscription. Two local endpoints connect in this process
only. The consumer is `Acquire()`d for the life of the connection and
`Release()`d when it is broken.

## Methods

### Connect

```cpp
status_t Connect(BMidiConsumer* cons);
```

Returns `B_BAD_VALUE` when `cons` is `NULL`. Returns `B_ERROR` when either
endpoint is not valid, or the roster lock cannot be taken. Returns `B_OK`
when `IsConnected(cons)` is already true, and does not subscribe again.

Otherwise subscribes. Two local endpoints skip ALSA and that step returns
`B_OK`. A mix of local and remote needs both ALSA addresses. A local endpoint
that has not been `Register()`d has no port and the subscribe returns
`B_ERROR`. The sequencer failing to open returns `B_DEVICE_NOT_FOUND`. ALSA
`-EEXIST` and `-ENOENT` are treated as `B_OK`. Any other negative ALSA code is
returned as-is. On failure the list is not changed and `cons` is not acquired.

On success the consumer is added to the list if it is not already there, and
a local producer gets `Connected(cons)` on this thread. `cons` is then
`Acquire()`d even when the list lock could not be taken and the add did not
happen. A watcher, if the lock can be taken again, gets `B_MIDI_EVENT` with
`be:op` `B_MIDI_CONNECTED`, `be:producer`, and `be:consumer`. There is no
`be:id` on this message. `SendMessage()` is not checked. Returns `B_OK`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1302`

### Disconnect

```cpp
status_t Disconnect(BMidiConsumer* cons);
```

Returns `B_BAD_VALUE` when `cons` is `NULL`, `B_ERROR` when either side is not
valid or the roster lock cannot be taken, and `B_OK` when they are not
connected. That last path does not touch ALSA.

Otherwise unsubscribes with the same ALSA rules as `Connect()`. On failure the
list still holds `cons` and this returns the error. On success, if the list
actually contained `cons`, it is removed, a local producer gets
`Disconnected(cons)`, and `cons` is `Release()`d. If the list no longer had
it, there is no `Release()`. The watcher then gets `B_MIDI_DISCONNECTED` with
`be:producer` and `be:consumer`, when a watcher exists and the lock can be
taken. Returns `B_OK`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1335`

### IsConnected

```cpp
bool IsConnected(BMidiConsumer* cons) const;
```

Returns false when `cons` is `NULL` or this producer's own lock cannot be
taken. Otherwise returns whether `cons` is in the connection list. That lock
is not the roster lock.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1368`

### Connections

```cpp
BList* Connections() const;
```

Allocates a new `BList` and returns it. The caller deletes the list. Each
consumer in the connection list is `Acquire()`d and added. `Release()` each
one when you drop it. When the producer lock cannot be taken, the list is
empty and nothing is acquired. The allocation is `new`, not
`new(std::nothrow)`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1380`
