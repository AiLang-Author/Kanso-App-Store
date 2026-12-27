#ifndef ARDOUR_UI_DIALOGS_H
#define ARDOUR_UI_DIALOGS_H

#include <Messenger.h>
#include <Rect.h>

class BWindow;
class Song;
struct Effect;

// Native stand-ins for Ardour's session, save-as, rename, snapshot,
// add-track, and properties dialogs. Open and Import use BFilePanel.

BWindow*	show_new_session(BMessenger target, BRect over, const char* folder);
BWindow*	show_recent_sessions(BMessenger target, BRect over);
BWindow*	show_save_as(BMessenger target, BRect over, const char* name,
				const char* folder);
BWindow*	show_prompt(BMessenger target, BRect over, const char* title,
				const char* prompt, const char* initial, int32 kind);
// Sends kMsgMenuAction with this action and the text as "value". low below
// high accepts only a number between them.
BWindow*	show_value_prompt(BMessenger target, BRect over, const char* title,
				const char* prompt, const char* initial, const char* action,
				float low, float high);
// Before a session is opened: after a crash there is a backup, and the person
// says whether to open that or the last save.
void		ask_about_backup(const char* folder, const char* name);
BWindow*	show_add_route(BMessenger target, BRect over, const Song& song);
// Opens an X11 editor for this plug-in. The returned window is always NULL;
// the editor is not a BWindow of sliders.
BWindow*	show_instrument_window(const Effect* effect, const char* track);

#endif
