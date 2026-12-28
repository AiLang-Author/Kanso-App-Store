#include "Ui.h"

#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Window.h>
#include <string.h>

#include "Commands.h"
#include "Engine.h"
#include "Song.h"

rgb_color ui_app() { return ui_rgb(22, 22, 26); }
rgb_color ui_chrome() { return ui_rgb(34, 34, 40); }
rgb_color ui_panel() { return ui_rgb(30, 30, 36); }
rgb_color ui_lane() { return ui_rgb(26, 26, 30); }
rgb_color ui_lane_alt() { return ui_rgb(31, 31, 36); }
rgb_color ui_line() { return ui_rgb(52, 52, 60); }
rgb_color ui_text() { return ui_rgb(226, 226, 230); }
rgb_color ui_dim() { return ui_rgb(140, 140, 150); }
rgb_color ui_play() { return ui_rgb(64, 168, 96); }
rgb_color ui_rec() { return ui_rgb(196, 64, 64); }
rgb_color ui_accent() { return ui_rgb(72, 148, 210); }
rgb_color ui_meter() { return ui_rgb(86, 196, 112); }
rgb_color ui_playhead() { return ui_rgb(236, 208, 72); }

float
ui_clampf(float v, float lo, float hi)
{
	if (v < lo)
		return lo;
	if (v > hi)
		return hi;
	return v;
}

bool
ui_past_threshold(BPoint a, BPoint b)
{
	float dx = a.x - b.x;
	float dy = a.y - b.y;
	return dx * dx + dy * dy >= 16.f;
}

void
ui_strip_wav(BString& name)
{
	int32 n = name.Length();
	if (n >= 4 && strcmp(name.String() + n - 4, ".wav") == 0)
		name.Remove(n - 4, 4);
}

void
ui_fill(BView* view, BRect rect, rgb_color color)
{
	view->SetHighColor(color);
	view->FillRect(rect);
}

void
ui_text(BView* view, BPoint at, const char* text, rgb_color color, float size)
{
	view->SetFontSize(size);
	view->SetHighColor(color);
	view->DrawString(text, at);
}

void
ui_button(BView* view, BRect rect, const char* label, bool on, rgb_color onColor)
{
	ui_fill(view, rect, on ? onColor : ui_rgb(48, 48, 56));
	view->SetHighColor(on ? ui_rgb(16, 16, 18) : ui_line());
	view->StrokeRect(rect);
	float size = 11;
	view->SetFontSize(size);
	float width = view->StringWidth(label);
	ui_text(view,
		BPoint(rect.left + (rect.Width() - width) / 2,
			rect.top + (rect.Height() + size) / 2 - 1),
		label, on ? ui_rgb(250, 250, 252) : ui_text(), size);
}

bool
ui_choose_effect(BView* view, BPoint where, const Song& song, BString* slot)
{
	BPopUpMenu menu("effects", false, false);
	for (size_t i = 0; i < song.effects.size(); i++) {
		BMenuItem* item = new BMenuItem(song.effects[i].name.String(), NULL);
		if (slot->Length() > 0
			&& strcmp(slot->String(), song.effects[i].name.String()) == 0)
			item->SetMarked(true);
		menu.AddItem(item);
	}
	if (slot->Length() > 0) {
		menu.AddSeparatorItem();
		menu.AddItem(new BMenuItem("Remove", NULL));
	}
	BMenuItem* item = menu.Go(view->ConvertToScreen(where));
	if (item == NULL)
		return false;
	if (strcmp(item->Label(), "Remove") == 0)
		slot->SetTo("");
	else
		slot->SetTo(item->Label());
	return true;
}

bool
ui_secondary_click(BView* view)
{
	if (view == NULL || view->Window() == NULL)
		return false;
	BMessage* message = view->Window()->CurrentMessage();
	if (message == NULL)
		return false;
	int32 buttons = 0;
	if (message->FindInt32("buttons", &buttons) != B_OK)
		return false;
	return (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
}

void
ui_popup_insert(BView* view, BPoint where, const Song& song, int track,
	int slot)
{
	if (view == NULL || view->Window() == NULL)
		return;
	// Heap: async tracking deletes the menu when it closes.
	BPopUpMenu* menu = new BPopUpMenu("insert", false, false);
	menu->SetAsyncAutoDestruct(true);
	const Track* strip = track >= 0 && track < (int)song.tracks.size()
		? &song.tracks[track] : &song.master;
	char source[128];
	if (slot >= 0 && slot < 4 && engine_side_input(strip->name.String(),
			strip->insert[slot].String(), source, sizeof(source))) {
		BMenu* side = new BMenu("Side input");
		for (int i = -1; i < (int)song.tracks.size(); i++) {
			const char* name = i < 0 ? "" : song.tracks[i].name.String();
			if (i >= 0 && (i == track))
				continue;
			BMessage* choose = new BMessage(kMsgSetSideInput);
			choose->AddString("name", strip->name);
			choose->AddString("insert", strip->insert[slot]);
			choose->AddString("source", name);
			BMenuItem* item = new BMenuItem(i < 0 ? "None" : name, choose);
			item->SetMarked(strcmp(source, name) == 0);
			side->AddItem(item);
			if (i < 0)
				side->AddSeparatorItem();
		}
		side->SetTargetForItems(view->Window());
		menu->AddItem(side);
		menu->AddSeparatorItem();
	}
	BMessage* remove = new BMessage(kMsgRemoveInsert);
	remove->AddInt32("track", track);
	remove->AddInt32("slot", slot);
	menu->AddItem(new BMenuItem("Remove", remove));
	menu->SetTargetForItems(view->Window());
	// keepOpen and async: the menu stays after the button comes up, and
	// the window keeps handling the session while it is open.
	menu->Go(view->ConvertToScreen(where), true, true, true);
}


PanelWindow::PanelWindow(BRect frame, const char* title, uint32 flags)
	:
	BWindow(frame, title, B_TITLED_WINDOW, flags),
	fPanel(new BView(Bounds(), "panel", B_FOLLOW_ALL, B_WILL_DRAW))
{
	fPanel->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	fPanel->SetLowColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	BWindow::AddChild(fPanel);
}

void
PanelWindow::AddChild(BView* child, BView* before)
{
	fPanel->AddChild(child, before);
}
