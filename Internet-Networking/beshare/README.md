# BeShare

BeShare shares files with other people on a network.

BeShare
===================
![BeShare Screenshot](BeShare.png "BeShare")
BeShare is a Haiku-native filesharing program. It operates similarly to
other such programs (Napster, Hotline, etc) but with a few advantages:

- BeShare allows you to upload or download any type of file, not just mp3.
- When browsing files, you can see their attributes (similar to Be's
Tracker view)
- Your query is always "live", so if new files that match your query become
available, you will see them added to the results list right away (you
won't have to click "refresh" or anything first)
- BeShare includes a rudimentary chat mechanism for you social types.
- BeShare supports any number of simultaneous uploads and downloads in
parallel, but will serialize simultaneous file requests to any given
host for efficiency.

NOTE:  If you are behind a firewall, make sure you have checked the
       "I'm Firewalled" menu item in the settings menu.  In this mode,
       other people who are not behind firewalls will be able to download
       from you, but other people who are also behind firewalls will
       not be able to see or download the files in your "shared" directory.

- Upstream: BeShare 3.04, Jeremy Friesner. The archive is the one named in the recipe.
- Licence: Public Commons, file `LICENSE`. MUSCLE is BSD, file `muscle/LICENSE`. Santa keeps `santa/LICENSE.md`.
- Store category: Internet-Networking; Deskbar section: Internet
- Status: works with gaps


## Build

Built from this folder with the Kanso OS tree and the Kanso GCC 13. The program target is `kanso_bin_BeShare`.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Start BeShare. Its window should open. Sharing needs a server the user chooses.

## What does not work

A test run has not been recorded. Upstream comments in ShareWindow.cpp, PrivateChatWindow.cpp, and the muscle headers are unfinished notes from the original code.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: CLVColumn.h, CLVListItem.h, ColumnListView.h, CountedObject.h, DataIO.h, Directory.h, Message.cpp, MessageTransceiverThread.h, Mutex.h, NetworkUtilityFunctions.cpp, NetworkUtilityFunctions.h, RefCount.h, Socket.h, StorageReflectConstants.h, StorageReflectSession.cpp, StringTokenizer.h, SysLog.cpp, SystemInfo.h, Thread.h, ThreadLocalStorage.h.

## Notes

The old description follows.
