# BMidiEndpoint

- Header: `<MidiEndpoint.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One MIDI port, either a producer or a consumer. The constructor is private.
Local objects are `BMidiLocalProducer` and `BMidiLocalConsumer`. Remote objects
are made by `BMidiRoster` when it scans the ALSA sequencer. There is no
`midi_server`. `IsPersistent()` is always false. A producer is not a consumer:
`IsProducer()` is the opposite of `IsConsumer()`.

The local constructor holds one reference (`fRefCount` starts at 1).
`Find*` and `Next*` add another with `Acquire()`. `Release()` drops one. When
a local object's count goes from 1 to 0, `Release()` deletes it. A live remote
is not deleted that way; the roster deletes it when the port is gone and the
count is already 0. The destructor is private, so `delete` from outside the
kit does not compile. Do not use the object after the `Release()` that
destroys it.

## Methods

### Name

```cpp
const char* Name() const;
```

Returns the endpoint's name, or `NULL` when the roster lock cannot be taken.
The pointer is `fName`'s buffer. The lock is released before the return, so a
concurrent `SetName()` or a `Release()` that deletes the object can free it
before the caller reads it. Do not free the pointer. An unnamed endpoint keeps
an empty string, which is not `NULL`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:797`

### SetName

```cpp
void SetName(const char* name);
```

Does nothing when `name` is `NULL`, the endpoint is remote, or `IsValid()` is
false. Otherwise, when the text differs, stores it, and if this process
already has an ALSA port for the endpoint, renames that port. Notifies the
roster watcher with `B_MIDI_CHANGED_NAME` when a watcher exists. The
notification is `B_MIDI_EVENT` with `be:op`, `be:id`, and `be:type`, sent
after this method drops the roster lock inside the notify helper. A failed
port rename is ignored. There is no return value.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:809`

### ID

```cpp
int32 ID() const;
```

Returns the id with no lock. A local endpoint gets `gNextLocalId`, starting at
1, when it is constructed. A remote id is `((client + 1) << 16) | (port + 1)`,
or that value with bit `0x40000000` set when the other half of the same port
already took the first value. `0` means the local id was never assigned
(`CreateLocal()` could not take the lock).

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:833`

### IsProducer

```cpp
bool IsProducer() const;
```

Returns true when this endpoint is not a consumer. Set from the concrete type
and not changed later.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:840`

### IsConsumer

```cpp
bool IsConsumer() const;
```

Returns true for a `BMidiConsumer` and false for a `BMidiProducer`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:847`

### IsRemote

```cpp
bool IsRemote() const;
```

Returns true when the endpoint is not local. Roster-made endpoints are remote.
`BMidiLocalProducer` and `BMidiLocalConsumer` clear that after the base
constructor.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:854`

### IsLocal

```cpp
bool IsLocal() const;
```

Returns true for a `BMidiLocalProducer` or `BMidiLocalConsumer`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:861`

### IsPersistent

```cpp
bool IsPersistent() const;
```

Returns false. Nothing stores a persistent flag.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:868`

### IsValid

```cpp
bool IsValid() const;
```

Returns false when the roster lock cannot be taken. A local endpoint is valid
when its id is greater than 0. A remote endpoint is valid when it is still
registered. A remote port that the roster has dropped is not valid. A local
endpoint stays valid after `Unregister()`, because unregister does not clear
the id.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:875`

### Release

```cpp
status_t Release();
```

Returns `B_ERROR` when the roster lock cannot be taken, and does not change
the count. Otherwise subtracts one. When the old count was 1, the endpoint is
local or already marked dead, and the roster is not inside its own reap, the
object is deleted and this still returns `B_OK`. A live remote whose count
hits zero is left allocated. `Acquire()` does not take the same lock, so a
`Release()` that deletes can run beside an `Acquire()` on another thread.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:886`

### Acquire

```cpp
status_t Acquire();
```

Adds one to the reference count and returns `B_OK`. Does not check `IsValid()`
and does not take the roster lock. Pair it with `Release()`. The count is not
checked for overflow.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:900`

### SetProperties

```cpp
status_t SetProperties(const BMessage* properties);
```

Returns `B_BAD_VALUE` when `properties` is `NULL`, `B_ERROR` when the endpoint
is remote, not valid, or the lock cannot be taken. Otherwise replaces the
stored `BMessage` with a copy and notifies the watcher with
`B_MIDI_CHANGED_PROPERTIES`. The caller's message stays the caller's. Returns
`B_OK`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:908`

### GetProperties

```cpp
status_t GetProperties(BMessage* properties) const;
```

Returns `B_BAD_VALUE` when `properties` is `NULL`, and `B_ERROR` when the lock
cannot be taken. Otherwise assigns the stored message over `properties`,
replacing whatever was in it, and returns `B_OK`. The stored message starts
empty. Remote endpoints have no other writer: `SetProperties()` rejects them.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:924`

### Register

```cpp
status_t Register();
```

Returns `B_ERROR` for a remote endpoint, and `B_OK` when it is already
registered. Returns `B_ERROR` when `IsValid()` is false. Otherwise opens the
sequencer if needed and creates an ALSA port when this endpoint does not have
one yet. A consumer port is write plus subscribe-write. A producer port is
read plus subscribe-read. An empty name is published as `"Kanso"`. Returns
`B_DEVICE_NOT_FOUND` when the sequencer will not open, `B_ERROR` when the
roster lock cannot be taken, and the negative ALSA code when
`snd_seq_create_simple_port` fails. That code is not turned into a `B_`
status. On success the endpoint is registered, the watcher gets
`B_MIDI_REGISTERED`, and a producer re-subscribes the consumers it already
had. Returns `B_OK`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:937`

### Unregister

```cpp
status_t Unregister();
```

Returns `B_ERROR` for a remote endpoint, `B_OK` when it is not registered, and
`B_ERROR` when it is not valid. Otherwise deletes this process's ALSA port,
clears that port number, marks the endpoint unregistered, and notifies the
watcher with `B_MIDI_UNREGISTERED`. The object stays in the roster vector, so
`Find*` can still return it. Does not `Release()`. Same lock and
device-not-found results as `Register()` for the request it sends.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:950`
