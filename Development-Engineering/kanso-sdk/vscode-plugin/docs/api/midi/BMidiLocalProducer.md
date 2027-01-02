# BMidiLocalProducer

- Header: `<MidiProducer.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A producer in this process. Construct it, `Connect()` consumers, `Register()`
it to publish an ALSA port, and call the spray methods. Each spray builds a
short MIDI byte string and hands it to every connected local consumer's
`Data()`, then to ALSA when any connected consumer is remote. The spray
methods return void and drop the event when they refuse it. `time` of 0 is
replaced with `system_time()` before `Data()`. Any other stamp, including a
negative one, is passed through.

The constructor holds one reference. `Release()` deletes the object at zero.
The destructor is protected.

## Methods

### Constructor

```cpp
BMidiLocalProducer(const char* name = NULL);
```

Passes `name` through to the producer and the endpoint. Marks the endpoint
local, sets the reference count to 1, and asks the roster for an id. A `NULL`
name stays empty until `SetName()`. Does not register and does not open the
sequencer. If the roster lock cannot be taken, the id stays 0 and `IsValid()`
is false.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1487`

### Destructor

```cpp
~BMidiLocalProducer();
```

Protected. Disconnects every consumer still in the list (which `Release()`s
each one), deletes the ALSA port when one exists, and removes the object from
the roster. `Release()` runs this when the last reference goes. Do not spray
from another thread while that happens.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1497`

### Connected

```cpp
virtual void Connected(BMidiConsumer* cons);
```

Does nothing. `Connect()` calls it on this thread after the consumer is added
to the list, and only when this producer is local. `cons` is the consumer just
connected. It has been, or is about to be, `Acquire()`d by `Connect()`.
Override to notice the link. A remote producer does not call this.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1503`

### Disconnected

```cpp
virtual void Disconnected(BMidiConsumer* cons);
```

Does nothing. Called on this thread when `Disconnect()` actually removes
`cons` from the list. `cons` is `Release()`d after this returns. Override to
notice the break.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1504`

### SprayData

```cpp
void SprayData(void* data, size_t length, bool atomic = false, bigtime_t time = 0) const;
```

Sends `length` bytes from `data` as one event. Does not wrap them as sys-ex.
`atomic` is passed to each local consumer's `Data()`. The default false makes
`Data()` return before any note, control, or system hook. Pass true to have
those hooks run. A `NULL` `data` or a `length` of 0 sends nothing. Remote
delivery still goes through ALSA when some connected consumer is remote and
the bytes are non-empty, including when `atomic` is false. See the channel
sprays for the shared "lock failed, event dropped" path.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1508`

### SprayNoteOff

```cpp
void SprayNoteOff(uchar channel, uchar note, uchar velocity, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a three-byte
note-off, `atomic` true. `note` and `velocity` are not range-checked.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1516`

### SprayNoteOn

```cpp
void SprayNoteOn(uchar channel, uchar note, uchar velocity, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a three-byte
note-on, `atomic` true. Velocity 0 is still a note-on.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1527`

### SprayKeyPressure

```cpp
void SprayKeyPressure(uchar channel, uchar note, uchar pressure, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a three-byte key
pressure, `atomic` true.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1538`

### SprayControlChange

```cpp
void SprayControlChange(uchar channel, uchar controlNumber, uchar controlValue, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a three-byte
control change, `atomic` true. This is not turned into `AllNotesOff()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1549`

### SprayProgramChange

```cpp
void SprayProgramChange(uchar channel, uchar programNumber, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a two-byte program
change, `atomic` true.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1562`

### SprayChannelPressure

```cpp
void SprayChannelPressure(uchar channel, uchar pressure, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a two-byte channel
pressure, `atomic` true.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1573`

### SprayPitchBend

```cpp
void SprayPitchBend(uchar channel, uchar lsb, uchar msb, bigtime_t time = 0) const;
```

Does nothing when `channel` is 16 or more. Otherwise sends a three-byte pitch
bend with `lsb` then `msb`, `atomic` true. The two bytes are not combined or
clamped here.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1584`

### SpraySystemExclusive

```cpp
void SpraySystemExclusive(void* data, size_t length, bigtime_t time = 0) const;
```

Sends `B_SYS_EX_START`, then `length` bytes from `data` when `data` is not
`NULL` and `length` is not 0, then `B_SYS_EX_END`. `atomic` is true. A `NULL`
`data` still sends the start and end bytes. The buffer is copied. The caller
keeps `data`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1595`

### SpraySystemCommon

```cpp
void SpraySystemCommon(uchar status, uchar data1, uchar data2, bigtime_t time = 0) const;
```

Sends one byte for tune request and sys-ex end, two bytes for cable, MIDI time
code, and song select, and three bytes for song position. Any other `status`
returns without sending. `atomic` is true. Extra data bytes for the short
forms are not sent.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1603`

### SpraySystemRealTime

```cpp
void SpraySystemRealTime(uchar status, bigtime_t time = 0) const;
```

Does nothing when `status` is below `B_TIMING_CLOCK`. Otherwise sends that one
byte, `atomic` true. System reset (`0xFF`) is at or above that threshold, so
it is sent. A one-byte reset is what `Data()` turns into `SystemRealTime`,
not into a tempo change.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1620`

### SprayTempoChange

```cpp
void SprayTempoChange(int32 beatsPerMinute, bigtime_t time = 0) const;
```

Does nothing when `beatsPerMinute` is 0 or negative. Otherwise sends six bytes
`0xFF 0x51 0x03` and the 24-bit value `60000000 / beatsPerMinute`, `atomic`
true. Integer division truncates. `Data()` turns those six bytes back into
`TempoChange`. The ALSA helper sends a tempo event only when the encoder
returns no bytes or an empty event for those six bytes. Microseconds per
quarter note are that quotient, or 500000 when the quotient is not positive.
When the encoder returns some other event, that event is sent instead.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1629`
