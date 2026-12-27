# Menu lanes

On 2026-12-26 every menu item that did nothing, or did something other than its label says, was taken out: 189 of them. These lanes put the useful ones back, one lane at a time. An item returns to the menu in the same commit that makes it work.

## Rules for every lane

- **Menu items live in** `MainWindow::BuildMenus()`; the work happens in `MainWindow::HandleMenuAction()`. `check-menus.sh` runs in the build and stops it when an item has no handler. Do not get past it with an empty handler.
- **Engine calls** go in `Engine.cpp` behind a plain function in `Engine.h`. The rest of the program does not include Ardour headers. Start with `engine_ok()`, `ready_session()` and `ensure_pool()`, as `engine_duplicate_route()` does.
- **The engine is the truth.** After a change, call `ReloadKept()`. It reads the session again.
- **No blocking the window.** Anything that may take longer than about 0.2 s runs on its own thread with a progress line and a Cancel button. Copy how import does it: `engine_import_read()` on a thread, `kMsgImportFile` back to the window.
- **Native Be API only.** No GTK. A new window goes in `SetupWindows.cpp` or `Dialogs.cpp` and is dark like the others there.
- **`BMessage::FindFloat()` and its relatives write 0 when the field is missing.** Check for `B_OK` before you trust a default. This made Paste land at the start of the song.
- **Home folders are slow for small writes.** Write temporary files to `/var/tmp`, in blocks.
- **Deleting a person's files** needs a question first that says what will go and how much. Move, do not unlink, unless the lane says otherwise.
- GCC 13 only, from the Kanso buildroot. Build with `make ENGINE_OUT=... KANSO_OS_DIR=...` (README).
- Commit as Ailang-author, named files only. Do not push, sign or publish. Do not touch the engine folder without asking.
- A lane is done when its test has been run in a Kanso VM and the result is in `docs/test-record.txt`.

A menu action can be sent from a shell in the VM, as the signed-in user:

    hey -s MediaWerks mact of Window 0 with 'action="zoom-to-extents"'

## Lane A — Take care of session files

Small, and people need it first.

- **Edit Metadata...** (Session): title, artist, album, genre, year. Set them with `ARDOUR::SessionMetadata::Metadata()->set_title()` and so on, mark the session dirty, and fill the window from the same object. *Test:* set all five, save, quit, open again: they are still there. Then make a mixdown and see whether the file carries them; write down the answer.
- **Bring All Media into Session** (Session): `session->bring_all_sources_into_session(callback)`, on a thread, with progress. *Test:* a session that uses a file from outside still plays after that file is renamed.
- **Clean-up > Unused Files...** (Session): `session->cleanup_sources(report)` moves unused files to the session's `dead` folder. Show the list and the total size first, then ask. **Empty Dead Files...** calls `cleanup_trash_sources(report)`, and asks too. *Test:* import two files, delete one clip, save, clean up: only that file moved, the other clip still plays, and an older snapshot that uses the moved file is mentioned before anything moves.

## Lane B — Locations window

**Window > Locations...**: one list of marks, the loop, the punch range and the session start and end. Columns: name, start, end. Double-click goes there. Rename, delete, and "Add mark at playhead" are buttons.

Have: `engine_mark_count()`, `engine_mark()`, `engine_add_mark(beat)`, `engine_goto_mark()`. Need: rename (`Location::set_name`), remove by index (`Locations::remove`), move (`Location::set`). The list follows changes made in the arrange view. Up to nine marks also stay in the Markers menu; show their names there.

*Test:* add three marks, rename one, move one, delete one, save, open again: the list and the ruler agree.

## Lane C — More than one selected clip and track (done 2026-12-26)

For the lanes that build on it: `Song::selectedClip` and `selectedTrack` are what was clicked last. Ask `ClipSelected()`, `TrackSelected()`, `SelectedClips()` and `SelectedTracks()` for the whole selection, and set it with `PickClip()`, `PickClips()`, `ToggleClip()` and the same for tracks. In `MainWindow`, `EditClips()` changes every selected clip as one undo step, and `EngineClips()` runs an engine call on each, also as one undo step when clips changed. For another engine call that changes clips, notes or automation, start with `Song before = Before()` and end with `TakeClips(before)`. That also covers what only the engine knows (`EngineHeld` in `Engine.h`: names, lock, opaque, layers, sync point, fades, notes). The same pair covers calls that add, remove or rename tracks. Each track has a `key` that stays the same when undo makes the track anew, so compare tracks by `key`, not by name or place.

Not undo steps, on purpose: fader, pan, mute, solo, record, input, output and sends. Undo leaves them as they are.

## Lane D — Playlists you can come back to (done 2026-12-26)

The menu is under **Track > Playlist**, on a right-click on a track, and on the playlist name in the track header. Undo goes back over a change of playlist. Deleting a playlist is not there yet.

## Lane E — Templates and archive

- **Save as Template...** and a **Template** choice in the New Session window: `session->save_template(name, description, replace)`. Templates go in `MediaWerks/Templates` in the person's home folder.
- **Archive Session...**: `session->archive_session(...)`, on a thread, with progress and Cancel, through the save panel that export uses (`AskExport`).

*Test:* a new session from a template has the same tracks, effects and routing and no clips. An archive unpacked elsewhere opens and plays.

## Lane F — Plugin manager

**Window > Plug-ins...**: every plug-in found, with name, maker, kind (effect or instrument), format, path, and why it was refused if it was. A box to hide one from the effect lists, a Rescan button. The list comes from the scanner in `PluginHost.cpp`; keep the hidden ones in the settings file.

*Test:* hide ACE Delay: it leaves the Effects list and stays gone after a restart, and a session that already uses it still plays it.

## Lane G — Keyboard shortcuts

**Edit > Keyboard Shortcuts...**: every menu action with its key; click one and press the new key. Warn when the key is taken. Keep changes in the settings file and apply them to the menu items at start. The plain keys in `MainWindow::DispatchMessage()` (Space, Home, arrows, Delete) belong in the same table.

*Test:* give Zoom to Extents a key, restart, use it. Give one key to two actions: the second is refused with a reason.

## Lane H — Small windows

- **Window > Big Clock**: a resizable window with the clock from the transport bar, in the chosen format, readable from across a room. It updates only while visible.
- **Window > Virtual Keyboard**: two octaves, mouse and computer keys, velocity, sends notes to the selected MIDI track. All notes go off when the window closes or loses focus.
- **Region > Spectrum...**: Draw the spectrum of the whole clip. Do it on a thread, as `kWorkLoudness` does.

## Lane I — Long work off the window thread (done 2026-12-26)

Reverse, Pitch Shift, Strip Silence, Normalize, Measure Loudness, Consolidate and Bounce. For more of the same: fill an `EngineWork`, call `MainWindow::StartWork()`, do the long part in `engine_work_run()`, which must change nothing anybody sees, and put the result in place in `engine_work_place()` and `MainWindow::FinishWork()`. Combine makes no new audio and stays on the window's thread.

## Not coming back

Transport masters, MIDI tracer, scripting, bundle manager, rhythm ferret, foldback, VCAs, cue pages, monitor section, and mastering file items. Video stays the last lane in `wiring-lanes.md`.
