#ifndef ARDOUR_UI_UI_H
#define ARDOUR_UI_UI_H

#include <View.h>
#include <Window.h>

#include "Song.h"

class BPoint;

rgb_color	ui_app();
rgb_color	ui_chrome();
rgb_color	ui_panel();
rgb_color	ui_lane();
rgb_color	ui_lane_alt();
rgb_color	ui_line();
rgb_color	ui_text();
rgb_color	ui_dim();
rgb_color	ui_play();
rgb_color	ui_rec();
rgb_color	ui_accent();
rgb_color	ui_meter();
rgb_color	ui_playhead();

float		ui_clampf(float v, float lo, float hi);
bool		ui_past_threshold(BPoint a, BPoint b);
void		ui_strip_wav(BString& name);

void		ui_fill(BView* view, BRect rect, rgb_color color);
void		ui_text(BView* view, BPoint at, const char* text, rgb_color color,
				float size);
void		ui_button(BView* view, BRect rect, const char* label, bool on,
				rgb_color onColor);

// Returns true when the slot string changed. Empty slots and filled slots
// both open the list. "Remove" clears a filled slot.
bool		ui_choose_effect(BView* view, BPoint where, const Song& song,
				BString* slot);

// Right button on the event that is being handled. A primary click is false.
bool		ui_secondary_click(BView* view);

// Sticky menu of a plug-in: the track its side input hears, if it has one,
// and "Remove". It posts kMsgSetSideInput or kMsgRemoveInsert and does not
// block the window.
class Song;
void		ui_popup_insert(BView* view, BPoint where, const Song& song,
				int track, int slot);

// A dialog. Its children sit on one panel, so labels and the space between
// them have the same background.
class PanelWindow : public BWindow {
public:
					PanelWindow(BRect frame, const char* title,
						uint32 flags);
	void			AddChild(BView* child, BView* before = NULL);

private:
	BView*			fPanel;
};

#endif
