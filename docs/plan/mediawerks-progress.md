# MediaWerks progress

Parked 2026-12-21 before a network-card install and reboot. Resume from this note. The product name is MediaWerks, for MetroWerks CodeWarrior. The engine underneath is still Ardour.

## Where the work is

- Source: `Multimedia-Audio/mediawerks/`
- Binary: `/data/sandboxes/ardour/prefix/bin/ardour-ui`
- Build: `make -j1 -C /users/admin/Projects/Kanso-App-Store/Multimedia-Audio/mediawerks`
- Signature: `application/x-vnd.kanso-ardour-ui` was renamed to `application/x-vnd.kanso-mediawerks`
- Window title: `test* - MediaWerks [HDMI]` when the engine is up
- About starts with the word MediaWerks, then the libardour status
- The binary name, the source folder, the engine client name `ardour-ui`, and the monitor list entry `Ardour` were left alone
- Session on screen is `/data/sandboxes/ardour/home/test` (`test.ardour`), opened through the read-only bind `/data/sandboxes/ardour/tmp/ui-session`
- Playback is ALSA `default` through PipeWire to HDMI. Do not open `hw:1,11`. Do not restart PipeWire or `media_server`. Do not change `/var/kanso/audio/override`

Two older notes were not updated and were not part of the MediaWerks commit:

- `docs/plan/ardour-beapi-ui.md` has a local edit that still says the screen is fake data with no libardour. That sentence is wrong. Leave it until it is rewritten on purpose.
- `docs/plan/ardour-setup-windows.md` is an untracked plan from before the engine was connected. It says the slice does not start the engine. Leave it.

## What already works

Arrange stays up. The console docks on the bottom of the same window. Waveforms are drawn. Clips drag in time and between tracks. Faders and pan drag in the song model. Space toggles play. Home rewinds. Delete removes the selected clip, not the track.

The session loads for real: Audio 1 (empty stereo), Mr Circuit (one region), Master. Master output is HDMI. Tracks sum to Master. The title asterisk is the in-memory dirty flag. Save does not write `test.ardour`.

Plugins that run: 2 VST2 (Kanso Tone, Kanso Gain), 9 LV2, 2 LADSPA. CLAP and VST3 are scanned and listed empty. ACE Fluid Synth is listed and is not started. Editors are separate X11 windows. Closing an editor stops only the preview. It must not kill the session (that was a SIGPIPE, and it is fixed).

Plugin settings stick for this process, keyed by track name plus plugin name. They are not written into the session file. Closing Kanso Tone and opening it again on the same track restores the knobs and the preview uses them.

## Remove, as far as it got

Right-click the instrument name under a track, or a filled insert in an open mixer chain, or the selected insert's title. A menu with one item, Remove, opens and stays up after the button is released.

That menu was seen on Audio 1 over Kanso Tone. Choosing Remove was not confirmed. The menu window uses menu feel, so it does not show up in the app's scripted window list, and a posted key never reached it. The handler is in place and unproven from a real menu choice:

- `ui_popup_remove()` in `Ui.cpp` posts `kMsgRemoveInsert`
- `MainWindow::RemoveInsert()` compacts the four insert slots, resets that slot's knobs, clears the track midi flag when the head of the chain is no longer an instrument, and marks the song dirty
- `plugin_dismiss()` closes the editor or transport voice for that track and plugin, then drops the remembered settings so the next load starts at defaults

Do not treat Remove as done until a real right-click, then Remove, clears the name, stops `ardour-preview`, leaves the session up, and a second load does not log `plugin: restored`.

## Next work, in this order

The last request before the reboot:

1. Standard right-click menus, as a mouse workflow. The Remove item that appeared was one sticky popup and it sat on top of the open plugin window. Context menus should behave like normal ones: open on right-click, close when an item is chosen or the click is outside, and not stay parked over another window.
   - Instrument or effect: Remove, and Open for the editor.
   - Track header and mixer channel: Delete track. Edit > Delete and Region > Remove only delete the selected clip. The Track menu has no delete. Nothing removes Audio 1 or Mr Circuit.
2. VU meters have to show level, not decoration. `MixerView::MeterLevel()` is a sine of the playhead. Mute, solo, and master mute zero it. It does not read the plugin or the session output.
3. Gain has to do something. The strip knobs copy names onto `Track::knob` and do not move the live plugin. The channel fader does not change what ALSA plays. UI mute does not mute ALSA. Wire the control the user is dragging to the thing they can hear. Do not write that into `test.ardour`.

Still parked, and not the next job: cut, trim, and splice change the on-screen song only. ALSA still plays the session's original regions. Do not start that until the menu, meters, and gain work above are in.

## Do not regress

- Do not exclusive-open `hw:1,11`. HDMI playback stays on PipeWire. Last checked owner of `/proc/asound/card1/pcm11p/sub0/status` was pid 4480 (`/usr/bin/pipewire`). If that owner changes, playback was stolen.
- Quantum stays min=max=256. `ulimit -r` is 0. Playback only. Do not send a second transport play, and do not call `goto_start` or `Session::save_state`.
- The read-only bind at `/data/sandboxes/ardour/tmp/ui-session` must stay mounted while a session is live. `statvfs` f_flag was 4097 (`ST_RDONLY` set). Never pass the writable session directory to `Session`.
- Last checksums, and they must stay identical unless the user asks to save:
  - `test.ardour` sha256 `2eb2c0dbe7d9d6ae334bd88e319ecf36224adbae4be709261dbc25d735c232c6`
  - `instant.xml` sha256 `3d42e352171df9385f7778cad6b52c425f85682d41e7b3cd93dcf93e630067cf`
- Do not rebuild the X11 shim. Do not rebuild `Engine.o` unless `Engine.cpp` changes. Window thread uses `Temporal::TempoMap::read()`, never `use()`.
- Do not hey-resize or hey-set the window frame. The app places itself. Last frame was BRect(24, 28, 1319, 699).
- Do not relaunch the GTK Ardour session, and do not click its transport.
- Prototype edits stay in the song model until a change is deliberately wired to libardour. Adding a real insert into the Ardour graph can queue an autosave.

## After reboot

The UI that was on screen does not survive the reboot. Start it again with the binary above only after the link you intend to run is the one on disk. Log to `/tmp/ardour-ui-proto.log`. Leave transport stopped. Do not leave a preview tone running when the check is over.
