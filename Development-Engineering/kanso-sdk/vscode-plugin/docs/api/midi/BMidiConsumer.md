# BMidiConsumer

- Header: `<MidiConsumer.h>`
- Kit: midi
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A MIDI endpoint that receives. The constructor is private. Remote consumers
are created by `BMidiRoster` for sequencer ports that can take a subscription.
Local ones are `BMidiLocalConsumer`. This class adds latency on top of
`BMidiEndpoint`. Nothing in the roster reads an ALSA port's latency, so a
remote consumer stays at 0.

## Methods

### Latency

```cpp
bigtime_t Latency() const;
```

Returns the stored latency in microseconds, or 0 when the roster lock cannot
be taken. Those two cases look the same. The value is 0 until
`BMidiLocalConsumer::SetLatency()` writes it. `SetLatency()` is not on this
class, so a remote consumer never changes.

Source: `src/kanso/kits/midi/linux/MidiRoster.cpp:1080`
