# BMidiLocalConsumer

- Header: `<MidiConsumer.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A consumer in this process. Construct one, `Register()` it to publish an ALSA
port, and override the hooks. The hooks in this class do nothing. Incoming
ALSA events are parsed on the roster's reader thread and passed to `Data()`.
A local producer sprays on the caller's thread, also through `Data()`. There
is no per-consumer thread: `fThread` stays -1.

The constructor holds one reference. `Release()` from `BMidiEndpoint` deletes
the object when that count hits zero. The destructor is protected.

## Methods

### Constructor

```cpp
BMidiLocalConsumer(const char* name = NULL);
```

Passes `name` to the consumer, which passes it to the endpoint. `NULL` leaves
the name empty until `SetName()`. Marks the endpoint local, sets the reference
count to 1, the timeout to -1, and the current producer to 0, then asks the
roster to assign an id and store the object. If that lock cannot be taken, the
id stays 0 and `IsValid()` is false. Does not open the sequencer and does not
`Register()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1116`

### Destructor

```cpp
~BMidiLocalConsumer();
```

Protected. Removes this consumer from every producer's connection list, drops
the ALSA port if `Register()` created one, and takes the object out of the
roster vector. `Release()` is what runs this when the last reference goes.
Calling it while another thread is inside a hook is a use after free. The
body does not wait for the roster thread.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1130`

### SetLatency

```cpp
void SetLatency(bigtime_t latency);
```

Does nothing when `latency` is negative or `IsValid()` is false. Zero is
stored. Otherwise stores `latency` and, when a watcher exists and this
consumer is registered, sends `B_MIDI_EVENT` with `be:op`
`B_MIDI_CHANGED_LATENCY`, `be:latency` (the same microseconds), `be:id`, and
`be:type` `"consumer"`. No message when it is not registered or nobody is
watching. Does not change ALSA.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1137`

### GetProducerID

```cpp
int32 GetProducerID();
```

Returns the producer id written by the last `Data()` on this object, or 0
before any `Data()`. `Data()` writes it even when it then ignores the bytes.
The field is not locked. Two threads in `Data()` overwrite it. It is not
limited to the hook: it stays until the next `Data()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1162`

### SetTimeout

```cpp
void SetTimeout(bigtime_t when, void* data);
```

Stores `when` and `data` and returns. Does nothing when the roster lock cannot
be taken. `when` is an absolute `system_time()` value, not a delay. The roster
reader, once the sequencer has been opened, calls `Timeout(data)` when
`system_time()` is at least `when`, then sets the timeout back to -1 so it
fires once. A negative `when` is stored and never fires, because the reader
requires the stored time to be >= 0. The reader thread is not started by this
method. Until something opens the sequencer, `Timeout()` is not called. `data`
is not owned or freed.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1169`

### Timeout

```cpp
virtual void Timeout(void* data);
```

Does nothing. The roster reader calls it on its own thread with the pointer
from `SetTimeout()`. Override it. The timeout has already been cleared, so
this is not called again unless `SetTimeout()` is used again. Do not expect
the caller's thread.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1180`

### Data

```cpp
virtual void Data(uchar* data, size_t length, bool atomic, bigtime_t time);
```

Sets `GetProducerID()` from the spraying thread's producer id, then returns
without a hook when `atomic` is false, `data` is `NULL`, or `length` is 0.
`BMidiLocalProducer::SprayData()` defaults `atomic` to false, so that call
does not reach the hooks below. The other spray methods pass true.

When it does dispatch, the high nibble of `data[0]` selects the hook and the
low nibble is the channel. Note off, note on, key pressure, control change,
and pitch bend require length 3. Program change and channel pressure require
length 2. A wrong length is ignored. Channel voice bytes are not checked
against 127.

A status in `0xF0..0xFF` is handled apart from the channel. SysEx
(`B_SYS_EX_START`) calls `SystemExclusive` on the bytes after the start byte.
When the last byte is `B_SYS_EX_END` and length is at least 2, that end byte
is removed too. Tune request and a bare sys-ex end, each of length 1, call
`SystemCommon` with both data bytes 0. Cable, MIDI time code, and song select
need length 2 and pass the second byte. Song position needs length 3 and
passes both data bytes. Timing clock, start, continue, stop, and active
sensing, each of length 1, call `SystemRealTime`. A one-byte system reset does
too. Six bytes `0xFF 0x51 0x03` plus a 24-bit tempo call `TempoChange` with
`60000000 / tempo` when tempo is positive, and do not call `SystemRealTime`.
Anything else is ignored. `AllNotesOff()` is not called from here. A control
change is only `ControlChange()`.

`time` is the stamp the sprayer passed, or `system_time()` for events the
reader just pulled. This method does not take the roster lock. The hook runs
on the thread that called `Data()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1186`

### NoteOff

```cpp
virtual void NoteOff(uchar channel, uchar note, uchar velocity, bigtime_t time);
```

Does nothing. `Data()` calls it for a three-byte note-off. `channel` is the
low nibble. Override it to hear the note.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1271`

### NoteOn

```cpp
virtual void NoteOn(uchar channel, uchar note, uchar velocity, bigtime_t time);
```

Does nothing. `Data()` calls it for a three-byte note-on. A velocity of 0 is
not rewritten as note-off.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1272`

### KeyPressure

```cpp
virtual void KeyPressure(uchar channel, uchar note, uchar pressure, bigtime_t time);
```

Does nothing. `Data()` calls it for a three-byte polyphonic key pressure.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1273`

### ControlChange

```cpp
virtual void ControlChange(uchar channel, uchar controlNumber, uchar controlValue, bigtime_t time);
```

Does nothing. `Data()` calls it for a three-byte control change, including
controller numbers that mean "all notes off". That does not call
`AllNotesOff()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1274`

### ProgramChange

```cpp
virtual void ProgramChange(uchar channel, uchar programNumber, bigtime_t time);
```

Does nothing. `Data()` calls it for a two-byte program change.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1275`

### ChannelPressure

```cpp
virtual void ChannelPressure(uchar channel, uchar pressure, bigtime_t time);
```

Does nothing. `Data()` calls it for a two-byte channel pressure.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1276`

### PitchBend

```cpp
virtual void PitchBend(uchar channel, uchar lsb, uchar msb, bigtime_t time);
```

Does nothing. `Data()` calls it for a three-byte pitch bend. `lsb` is the next
byte, `msb` the one after. The reader rebuilds those two bytes from ALSA's
signed bend. This method does not combine them.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1277`

### SystemExclusive

```cpp
virtual void SystemExclusive(void* data, size_t length, bigtime_t time);
```

Does nothing. `Data()` calls it with the payload after the sys-ex start byte,
and without the end byte when that end byte was present. `data` points into
the caller's buffer. It is not copied and not freed here. `length` can be 0.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1278`

### SystemCommon

```cpp
virtual void SystemCommon(uchar status, uchar data1, uchar data2, bigtime_t time);
```

Does nothing. `Data()` calls it for tune request, a bare sys-ex end, cable,
MIDI time code, song select, and song position. Unused data bytes are 0.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1279`

### SystemRealTime

```cpp
virtual void SystemRealTime(uchar status, bigtime_t time);
```

Does nothing. `Data()` calls it for timing clock, start, continue, stop,
active sensing, and a one-byte system reset.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1280`

### TempoChange

```cpp
virtual void TempoChange(int32 beatsPerMinute, bigtime_t time);
```

Does nothing. `Data()` calls it only for the six-byte `0xFF 0x51 0x03` tempo
meta described under `Data()`, with beats per minute computed as
`60000000 / tempo`. A tempo of 0 does not call this. ALSA tempo events are
turned into that six-byte form before `Data()`.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1281`

### AllNotesOff

```cpp
virtual void AllNotesOff(bool justChannel, bigtime_t time);
```

Does nothing. Nothing in the roster calls it. A spray has no all-notes-off
method, and `Data()` does not map a control change onto this hook. `justChannel`
is unused here.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1282`
