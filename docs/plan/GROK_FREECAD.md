# Grok mission: finish FreeCAD on the Kanso guest

Read this whole file before running anything. Where it disagrees with
your saved notes on FreeCAD, this file is right.

## The 3D view is fixed. Do not work on it.

Commit `e075351f4` fixed the frozen view. The 3D engine was always
running. `fcgl.c` pasted an old picture of the model over the Start page,
and the Start page took the clicks. Checked in the guest with real mouse
input: orbit, new document, switching documents, Start page, task panel.

These ideas are wrong. Do not go back to them:

- "The 3D engine does not start" or "there is no GL context". The log
  prints `No valid GL context found!` on runs that work.
- "The view is stuck at 400x300". That is the size of a tab that is not
  in front.
- "Go back to the version from the 22nd". It was rebuilt and tested here.
  The camera turned and the picture did not.
- "Capture frames in glFlush, glFinish or glBindFramebuffer". That
  guessing was the bug.

## Limits

1. FreeCAD work goes in `Development-Engineering/freecad/kanso/` in this repo. The
   Kanso OS repo gets no FreeCAD code, files or patches.
2. Do not edit `fcgl.c` or `fcgl.map`. If a check below fails because of
   them, stop and report it with the screenshot and the log.
3. Do not replace the guest's `libqhaiku.so`, Qt, `libbe.so`,
   `libkanso.so` or `libGL.so`. Task 3 is source work only.
4. Use the guest on port 2224. Do not restart or replace its QEMU, and
   leave Deskbar and Tracker running.
5. Do not rebuild FreeCAD, OCCT, Coin or Qt.
6. Do not bisect, stash, reset, or revert commits. Leave the existing
   stashes and the uncommitted app `CMakeLists.txt` edits alone.
7. Commit one task at a time as `Ailang-author <bob@pop-os.lan>`, naming
   the files you add. Do not push. The owner pushes.

## Tasks, in this order

### 1. A launcher that survives a reboot

The launch script that works is `/tmp/fc-gui.sh` in the guest, and `/tmp`
is likely to be wiped by a reboot. `launcher.c` still uses
`/usr/local/qt6`, which does not exist on this guest.

- Change `launcher.c` to the Qt paths in `/tmp/fc-gui.sh`:
  `/usr/lib/kanso/lib/qt6-base` and `/usr/lib/kanso/lib/qt6-svg`.
- Keep `/usr/local/freecad/plugins` first in `QT_PLUGIN_PATH`. The system
  Qt plugin has OpenGL turned off.
- Preload `libfcgl.so` only. Do not preload `libfcgl-on.so`.
- Open no document unless one is given on the command line.
- Install it as `/usr/local/freecad/bin/FreeCAD-launch`.

Done when: started through `kanso-jailrun` as admin, with no script in
`/tmp`, FreeCAD opens and passes the view check below.

### 2. The Kanso toolbar

The log shows `name 'apply_defaults' is not defined` and `name
'_PadObserver' is not defined` from `Mod/Kanso/InitGui.py`. Both are
defined in the file. They are gone when the timer calls `install()`.
Your notes say FreeCAD runs every `InitGui.py` in one shared namespace.

- Move the code into a normal module, such as `Mod/Kanso/KansoGui.py`.
- Leave `InitGui.py` with only the import and the timer. The timer must
  call a function that belongs to the module.

Done when: the log has no `NameError`, `Kanso: toolbar ready` appears,
and Leave sketch, Pad and Fit each work when clicked.

### 3. Check the source of the Qt plugin that works

The guest runs `/usr/local/freecad/plugins/platforms/libqhaiku.so`,
sha256 starting `d6c20fbe`. It was built at 14:04 on 24 December. The
file is already saved on the host as
`~/kanso-qt/freecad-plugin/libqhaiku.so`, and its checksum matches the
guest's. Do not overwrite, rebuild or move that copy.

The source in `~/kanso-qt/ports` was edited at 14:10, after that build,
so the source and the working file may not match.

- Report which edits in `~/kanso-qt/ports` came after 14:04.
- Do not commit or push `port-qt6`. Its top commit turns OpenGL on for
  every Qt app, including Telegram. The owner decides that.

Done when: the owner has the list of edits.

### 4. Test sketch drawing

Nobody has tested this since the fix. In a new document, create a Body
and a sketch, draw a line and a rectangle with the mouse, close the
sketch, and pad it.

Done when: there are screenshots of the line while it is being drawn, the
finished sketch, and the pad. If drawing does not update on screen, stop
and report. See limit 2.

## The view check

Run it after each task that changes the guest.

1. Start FreeCAD and open `EngineBlock.FCStd`. If the Start page is in
   front, that is normal. Click the `EngineBlock : 1` tab.
2. Orbit with the mouse. The default CAD style is middle button, then
   left button, then drag. For scripted input, write events to
   `/dev/input/event2` in the guest. It is the absolute tablet.
3. Take a QEMU screendump before and after through
   `/tmp/kanso-mule-2224.sock`.
4. Pass means the model has turned, the navigation cube has turned with
   it, and the Start tab shows no model when it is in front.

Look at which tab is in front before you call a view frozen.

## When to stop

Stop and report if a task fails twice, if a fix needs a file outside the
limits, or if you want to explain a failure with a new theory about the
GL stack. Report what you ran, what you saw, and the screenshot. Do not
start another line of investigation.

FEM, CAM, BIM, numpy, themes, packaging, signing and the store are not
part of this mission.
