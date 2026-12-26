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

## Lane C — More than one selected clip and track

The largest lane, and Lane D and several removed items wait for it. `Song` has one `selectedClip` and one `selectedTrack`. Keep those as the clip and track last clicked, and add a set of selected region IDs and track names next to them.

- Shift-click adds or removes. A drag on empty space with the pointer selects what it touches.
- Move, delete, mute, gain, nudge, cut, copy and paste work on the whole set, as one undo step.
- Then these return: **Select All Clips**, **Select All Tracks**, **Invert Selection**, **Select All in Loop Range**, **Select All in Punch Range**, **Select All after / before the Playhead**.

*Test:* select five clips on three tracks, move them one bar, undo once: all five are back. A locked clip in the set stays put.

## Lane D — Playlists you can come back to

New Playlist and Copy Playlist were taken out because nothing let you choose the old playlist again, so the clips looked lost. The engine half is there: `engine_playlist(track, copy, which)`.

Add a "Playlist" menu to the track header: the track's playlists (`session->playlists()->playlists_for_track(track)`) with the current one marked, New, Copy, Rename. Choosing one calls `track->use_playlist(...)`, then `ReloadKept()`.

*Test:* record three takes on three playlists, switch between them while stopped, save, open again.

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
- **Region > Spectrum...**: `engine_loudness()` already finds the loudest frequency. Draw the spectrum of the whole clip. Measure Loudness covers only the first 30 seconds; make it cover the whole clip on a thread.

## Lane I — Long work off the window thread

Reverse, Pitch Shift, Strip Silence, Normalize, Combine, Consolidate and Bounce run on the window's thread, so a long clip freezes the window. Give them a thread, a progress line and Cancel.

*Test:* pitch-shift a 5-minute stereo clip: the window answers during the work, and Cancel leaves the clip as it was.

## Not coming back

Transport masters, MIDI tracer, scripting, bundle manager, rhythm ferret, foldback, VCAs, cue pages, monitor section, and mastering file items. Video stays the last lane in `wiring-lanes.md`.
