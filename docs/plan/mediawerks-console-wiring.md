# MediaWerks console wiring

Punch list from the session graph in `test.ardour` against the strips on screen. The engine is Ardour. The screen is MediaWerks.

The screen opens the writable working copy `/data/sandboxes/ardour/home/live` (a copy of `home/test`; the snapshot name stays `test`). The original `/data/sandboxes/ardour/home/test` is refused and is never written. Session > Save calls `save_state("")` on the live copy only. A change marks the session dirty (`test*` in the title) until that Save succeeds. Quitting without Save drops engine edits. There is no quit dialog and no autosave. `engine_keep_clean()` clears the dirty flag only when the session is not writable.

The old read-only bind `/data/sandboxes/ardour/tmp/ui-session` is no longer opened.

## Already connected

- Session load: routes Audio 1, Mr Circuit, Master. One region on Mr Circuit. 120 bpm. 48000 Hz.
- Transport: roll, stop, go to zero, go to end, locate by beats. The playhead poll moves the arrange line.
- Plugin insert and remove on a track, in memory, ahead of the fader. The Inserts power and each plug's power call `Processor::enable`. A plug is heard only when both are on. Ten DISTRHO VST3 editors: open, raise, close, knobs. glBars animates from the track. Closing an editor that is already inserted keeps it on the strip.
- Master inputs sum both tracks' `audio_out 1/2`. Master outs go to `system:playback_1/2`. HDMI playback is ALSA `default` through PipeWire. Do not open `hw:1,11`.

## Session graph the strips must match

Gains are 1.0, which is 0 dB. On the Studio One scale that is fader position 0.75, not 0.78. Pan azimuth 0.5 is center. Strip pan is `(azimuth * 2) - 1`, so 0.5 is 0. The inverse is `azimuth = (pan + 1) / 2`.

Mute, solo, phase, rec-enable, and monitor are 0. Trim is 1. There are no sends and no plugin processors in the file.

| Route | Inputs | Outputs |
| --- | --- | --- |
| Audio 1 | `audio_in 1` ← `system:capture_1` only | `audio_out 1/2` → Master `audio_in 1/2` |
| Mr Circuit | `audio_in 1` ← `system:capture_2`, `audio_in 2` ← `system:capture_1` (crossed) | both → Master |
| Master | both tracks | `audio_out 1/2` → `system:playback_1/2` |

Audio 1 is one capture and two outputs. The arrange still calls it stereo because the route has two outputs.

## Not connected, in this order

1. Read the route into the strip. Gain 1.0 sits at 0 dB. Pan azimuth 0.5 sits at center. Show the real port list, including the crossed Mr Circuit inputs and Audio 1's single capture.
2. The fader writes `gaincontrol`. The master fader also writes `mastervolume`. Trim stays at unity until there is a trim control.
3. Pan writes `pan-azimuth`, using the conversion above.
4. Mute and solo write the route. Solo must silence the other tracks in the engine, not only the picture.
5. Meters read the route meters. The playhead sine goes away.
6. Routing writes ports. Done for the rows that exist. A track output is Master or Off. The master output is HDMI (`system:playback_1/2`) or Off. Each input line connects to another route's output, or to Off. Send slots stay Off until a real aux exists. There is no connection matrix, and capture stays disabled.
7. Record-arm still only changes the picture. Input monitor writes the monitor control: In selects MonitorInput, and off selects MonitorDisk. Arming must not open the capture device. The ALSA input device stays `None`.
8. Arrange edits reach the playlist. Move, trim, split, mute, and delete of a clip that came from a region write that region. Dragging either end shortens the region and extends it back up to the source. A clip edge wins over the cut line when they sit on the same pixel, so the end can still be pulled. Edit > Cut, Copy, and Paste are the clipboard: copy keeps the region id, cut removes that region, and paste lands on the selected track at the snapped playhead (a copy when the original is still there, a re-add after a cut). A drag onto another audio track moves the region onto that track. Undo and redo write the playlist back. The toolbar Cut button still splits at the cut line. A painted clip or a dropped file has no region and stays on screen only. Region > Boost, Cut, Reset, Invert Polarity, and Normalize write that region's gain. Fade In and Fade Out write the region fades. A clip with no region id is refused. Whole-file regions are left in place.
9. Strip knobs write the first three plugin parameters, normalized 0..1. A drag uses the same setter as the plugin window. Mouse-down copies the live value onto the thumb first. Instruments, CLAP, the master bus, and a missing insert stay local. Inserts are still memory only, so Save does not put them back.

Still out of scope: new tracks and buses. Those would have to create real routes. Menu items that only post `kMsgMenuAction` stay unwired. Session > Save writes the live copy. It does not write the original. An in-memory insert is not an Ardour plugin processor, so Save does not put it back on the strip after a relaunch.

## This slice

Items 1 through 5, on the controls that already exist. Checked on 2026-12-22. The title stayed `test - MediaWerks [HDMI]`.

- Load copies `gaincontrol`, `pan-azimuth`, self-mute, self-solo, `rec-enable`, and input-monitor into the strip. The fallback fader is 0.75 (0 dB). Audio 1, Mr Circuit, and Master all came up at +0.0 dB, centered.
- Dragging a fader writes `gaincontrol`. Mr Circuit was dragged to -14.8 dB and back to +0.0 dB. The master fader also writes `mastervolume`. Ardour's gain ceiling is +6 dB (`max-gain` 2.0). A drag past that sticks at the ceiling so the dB readout matches the sound. The scale still draws +10 at the top. That ceiling was not dragged this pass.
- Dragging pan writes `pan-azimuth`. Mr Circuit went to 0.72 and back to center.
- Mute and solo on the strip, the track header, and the Track menu write the route. Mr Circuit mute and solo were turned on and off. Master solo is refused (`can_solo()` is false). `set_value` on mute and solo is queued to the process thread. Solo of Audio 1 while rolling dropped the Master meter. Mr Circuit's own meter stayed up, because the meter sits ahead of the main output. The silence is in the delivery, which is what HDMI plays.
- The meter is `PeakMeter` `MeterPeak`, the louder of the first two audio channels, drawn on the same dB scale. It is updated from the existing 40 ms pump. During a roll, Mr Circuit and Master lit around -12 dB. Audio 1 stayed dark. Its playlist is empty. The playhead sine is gone. The column is painted offscreen and blitted once. Invalidating it flashed the bar, because each FillRect is presented on its own.

Live `Port::get_connections` shows each track input as `(none)`. Capture is not enabled, so the running engine does not publish `system:capture_*`. The session file still has Audio 1 ← `system:capture_1` and the crossed Mr Circuit captures (`audio_in 1` ← `system:capture_2`, `audio_in 2` ← `system:capture_1`). Outputs are live: both tracks → Master, Master → `system:playback_1/2`.

Checked again on the writable copy, same day. The log said `engine: session writable 1 mount 0`. A fader drag on Mr Circuit went to −21.6 dB, the title became `test* - MediaWerks [HDMI]`, the fader was put back to +0.0 dB, and Session > Save logged `engine: save 0`. The title returned to `test - MediaWerks [HDMI]`.

The Routing page draws a read-only Input block above Output. One line per audio input: the local port name and the other end. A click on that block does not open a menu. Live `Port::get_connections` wins when it is non-empty. When it is empty (track inputs, because capture is off), the line shows the saved `ExtConnection` other end. Mr Circuit shows `audio_in 1` ← `system:capture_2` and `audio_in 2` ← `system:capture_1`. Audio 1 shows `audio_in 1` ← `system:capture_1`. Master shows the live track outputs. Output is still Master on a track and HDMI on the master. Send slots stay Off.

Item 6 writes those rows. A track output menu is Master or Off and calls `engine_set_output`. Off disconnects the track's audio outputs from Master; Master connects each `audio_out N` to Master `audio_in N`. The master bus menu is HDMI or Off. HDMI connects `audio_out N` to the existing `system:playback_N` ports and does not open a device. An input line opens the live sources for that channel: Off, then each other route's matching output. A choice replaces the live connections on that one port. Capture ports are not listed while the ALSA input device is None. Send 1 and Send 2 only offer Off. There is still no connection matrix. In writes the monitor control and does not enable capture. The R button is still picture only. Item 8 writes the playlist on mouse-up, on the edit commands, and on undo. On 2026-12-23 the log showed `arrange: copy Mr Circuit`, `arrange: paste Mr Circuit at 16.00 on Audio 1` with `engine: region Mr Circuit copy`, `engine: region Mr Circuit split`, `engine: region Mr Circuit trim` for a shorten and again for the extend back to the split, `arrange: cut Mr Circuit` with `engine: region Mr Circuit.2 remove`, and `arrange: paste Mr Circuit at 16.00 on Mr Circuit` with `engine: region Mr Circuit track Mr Circuit`. Five undos put the one Mr Circuit region back. The cut line no longer steals an edge that sits on it. On 2026-12-23 Boost logged `engine: region Mr Circuit gain 1.122 (+1.0 dB)`, Fade In logged `fade-in off`, and Save wrote `scale-amplitude="1.1220184564590454"` into the live copy. Undo logged `gain 1.000 (+0.0 dB)`. A relaunch read `scale 1.122`. Reset and Save put the live region back to `scale-amplitude="1"`. Item 9 writes the three knobs. On 2026-12-23, Blend on ACE Reverb on Mr Circuit logged `plugin: param Blend on Mr Circuit ACE Reverb 0.86`. The session file was not saved.

Mute, solo, monitor, and transport each allocate a `SessionEvent` on the calling thread. The window thread creates that pool before the call. Without it, Ardour logs `no per-thread pool` and `Transmitter::deliver` parks the thread in `sigsuspend`, so the window stays up after the engine is dead. A fatal now shows "The app crashed." and the process exits when that alert is dismissed.

Checked on 2026-12-23. Audio 1 output was set to Off, then back to Master. The log showed `engine: output Audio 1 -> Off (Off)` and then `-> Master (Master)`, with both `audio_out` ports on `Master/audio_in` again. `home/live/test.ardour` was not saved. `home/test` was not written.

Properties and Song Setup write one tempo and one meter at the start of the tempo map, then the arrange reloads each clip's beats from that region's samples. The samples stay put. On 2026-12-23 the log showed `engine: tempo 100.00 meter 4/4`, then a cut at beat 8 logged `engine: region Mr Circuit split at 230400` (8 × 28800 samples). Undo removed the two pieces and put Mr Circuit back on its track. Song Setup logged `engine: tempo 100.00 meter 3/4`, then `engine: tempo 120.00 meter 4/4`. Beat-division grid items write `snapBeats` as a fraction of a quarter. The halves item logged `arrange: snap 0.50`, and bar logged `arrange: snap 4.00`. Timecode, MinSec, and CD Frames stay unwired. The loop button and Region > Loop write the auto-loop range and call `request_play_loop`. A 4-beat brace logged `engine: loop on 0.00 4.00`. The engine playhead came back (`engine: loop wrap 0.05`) and Stop logged `engine: stop`. Turning the loop on starts playback at the brace when transport is stopped. The live file was not saved. It stayed 120 bpm, 4/4, `scale-amplitude="1"`, 46384 bytes. `home/test` was not written.

Snapshot (stay) writes `name.ardour` beside the current file and keeps the current name. Snapshot (switch) saves and makes that name current. Save As copies the session into the chosen folder. New creates that folder and opens it. Open closes the current session and opens the chosen snapshot on the running engine, without bouncing ALSA. Rename calls `Session::rename`. Anything under `home/test` is refused. Rename of `home/live` is refused, because the next launch opens that folder. On 2026-12-23 stay logged `engine: snapshot wave3-stay stay 0`. The title stayed `test - MediaWerks [HDMI]`. `home/live/test.ardour` stayed 46384 bytes, mtime 2026-12-23 20:07:01, sha256 `38150a947ed23de12237979e7622df909480278574390055a2628d0b577c5b7a`. Opening that snapshot logged `engine: open wave3-stay /data/sandboxes/ardour/home/live tracks 2 regions 1` and `ui: arrangement 2 tracks 1 clips`, and the title became `wave3-stay - MediaWerks [HDMI]`. Opening `test` again put the title back. Opening `home/test` logged `engine: open refused`. Rename of the live folder logged `engine: rename refused`. A new session logged `engine: new /data/sandboxes/ardour/home/wave3-new` and `ui: arrangement 0 tracks 0 clips`. Rename logged `engine: rename /data/sandboxes/ardour/home/wave3-renamed 0`. Save As stay logged `engine: save-as /data/sandboxes/ardour/home/wave3-copy stay 0` and left the title on the session that was already open. Those two extra directories were removed. `wave3-stay.ardour` remains next to the live snapshot. Transport was not rolling. `home/test` was not written.

## Do not

- Do not exclusive-open `hw:1,11`. Do not restart PipeWire or `media_server`. Do not change `/var/kanso/audio/override`.
- Do not call `save_state` on `/data/sandboxes/ardour/home/test` or on the old bind. Do not call `goto_start`, or a second roll while transport is already rolling.
- Do not leave transport rolling, and do not leave a preview tone.
- Do not rebuild `libX11.so.6`. Do not put the toy plugins back.
- Do not start record-arm, a quit dialog, or a connection matrix until asked.
- Original checksums that must stay put: `home/test/test.ardour` `2eb2c0dbe7d9d6ae334bd88e319ecf36224adbae4be709261dbc25d735c232c6` (46383 bytes), `home/test/instant.xml` `3d42e352171df9385f7778cad6b52c425f85682d41e7b3cd93dcf93e630067cf` (5268 bytes). The live copy is allowed to change. After the test Save, `home/live/test.ardour` was still 46383 bytes and hashed `67049a34c20e1cc80defd01a1cded05e774f15f5c5c056a80e3a16f2eb13b8af`. Opening the live copy also moved `LastUsedSnapshot` inside `home/live/instant.xml`.
