#include "SetupWindows.h"
#include "Paths.h"

#include <Alert.h>
#include <Button.h>
#include <CheckBox.h>
#include <InterfaceDefs.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringItem.h>
#include <StringView.h>
#include <TabView.h>
#include <TextControl.h>
#include <algorithm>
#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Commands.h"
#include "Engine.h"
#include "Song.h"
#include "Options.h"
#include "Ui.h"

enum {
	kApplyOptions = 'apop',
	kApplySong = 'apsg',
	kPage0 = 'pg00',
	kPage1 = 'pg01',
	kPage2 = 'pg02',
	kPage3 = 'pg03',
	kPage4 = 'pg04'
};

static const uint32 kDialogFlags = B_NOT_RESIZABLE | B_NOT_ZOOMABLE
	| B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE;

static BRect
center_frame(BRect over, float width, float height)
{
	float x = over.left + (over.Width() - width) / 2.f;
	float y = over.top + 36.f;
	if (x < 8)
		x = 8;
	if (y < 24)
		y = 24;
	return BRect(x, y, x + width, y + height);
}


static BButton*
add_button(PanelWindow* window, BRect frame, const char* label, uint32 command,
	bool isDefault)
{
	BButton* button = new BButton(frame, label, label, new BMessage(command));
	window->AddChild(button);
	if (isDefault)
		button->MakeDefault(true);
	return button;
}


static BPopUpMenu*
make_menu(const char** labels, int count, int marked)
{
	BPopUpMenu* menu = new BPopUpMenu("menu");
	for (int i = 0; i < count; i++) {
		BMenuItem* item = new BMenuItem(labels[i], NULL);
		menu->AddItem(item);
		if (i == marked)
			item->SetMarked(true);
	}
	return menu;
}


static BMenuField*
add_menu(BView* parent, BRect frame, const char* name, const char* label,
	const char** labels, int count, int marked, float divider)
{
	BMenuField* field = new BMenuField(frame, name, label,
		make_menu(labels, count, marked));
	field->SetDivider(divider);
	parent->AddChild(field);
	return field;
}


static BTextControl*
add_text(BView* parent, BRect frame, const char* name, const char* label,
	const char* text, float divider)
{
	BTextControl* control = new BTextControl(frame, name, label,
		text != NULL ? text : "", NULL);
	control->SetDivider(divider);
	parent->AddChild(control);
	return control;
}


static BCheckBox*
add_check(BView* parent, BRect frame, const char* name, const char* label,
	bool on)
{
	BCheckBox* box = new BCheckBox(frame, name, label, NULL);
	box->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
	parent->AddChild(box);
	return box;
}


static BView*
make_page(const char* name)
{
	BView* page = new BView(BRect(0, 0, 820, 460), name, B_FOLLOW_NONE,
		B_WILL_DRAW);
	page->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	page->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	return page;
}


static void
add_page(BTabView* tabs, BView* page)
{
	BView* container = tabs->ContainerView();
	if (container != NULL) {
		BRect inner = container->Bounds();
		page->MoveTo(0, 0);
		page->ResizeTo(inner.Width(), inner.Height());
	}
	tabs->AddTab(page);
}


static int
label_index(const char** labels, int count, const char* value)
{
	if (value == NULL)
		return 0;
	for (int i = 0; i < count; i++) {
		if (strcmp(labels[i], value) == 0)
			return i;
	}
	return 0;
}


static int
number_index(const char** labels, int count, int value)
{
	char text[16];
	snprintf(text, sizeof(text), "%d", value);
	return label_index(labels, count, text);
}


static const char*
marked_label(BMenuField* field, const char* fallback)
{
	if (field == NULL || field->Menu() == NULL)
		return fallback;
	BMenuItem* item = field->Menu()->FindMarked();
	if (item == NULL || item->Label() == NULL)
		return fallback;
	return item->Label();
}


static bool
checked(BCheckBox* box)
{
	return box != NULL && box->Value() == B_CONTROL_ON;
}


static const char*
field_text(BTextControl* control)
{
	if (control == NULL || control->Text() == NULL)
		return "";
	return control->Text();
}


class SetupDialog : public PanelWindow {
public:
	SetupDialog(BRect frame, const char* title, BMessenger target)
		:
		PanelWindow(frame, title, kDialogFlags),
		fTarget(target),
		fTabs(NULL)
	{
	}

	bool QuitRequested()
	{
		BMessage gone(kMsgDialogClosed);
		gone.AddPointer("window", this);
		fTarget.SendMessage(&gone);
		return true;
	}

	void SelectPage(int index)
	{
		if (fTabs != NULL && index >= 0 && index < fTabs->CountTabs())
			fTabs->Select(index);
	}

protected:
	int PageFromMessage(uint32 what) const
	{
		switch (what) {
			case kPage0: return 0;
			case kPage1: return 1;
			case kPage2: return 2;
			case kPage3: return 3;
			case kPage4: return 4;
			default: return -1;
		}
	}

	BMessenger	fTarget;
	BTabView*	fTabs;
};


class RollView : public BView {
public:
	RollView(BRect frame, BMessenger target, int track, rgb_color color,
		int beatsPerBar, float songBeats, float bpm, float beatWidth,
		float viewBeat, float playhead, const std::vector<MidiNote>& notes)
		:
		BView(frame, "roll", B_FOLLOW_NONE, B_WILL_DRAW | B_NAVIGABLE),
		fTarget(target),
		fTrack(track),
		fColor(color),
		fBeatsPerBar(beatsPerBar > 0 ? beatsPerBar : 4),
		fSongEnd(songBeats > 1.f ? songBeats : 4.f),
		fViewBeat(viewBeat > 0.f ? viewBeat : 0.f),
		fBpm(bpm >= 1.f ? bpm : 120.f),
		fBeatWidth(beatWidth >= 4.f ? beatWidth : 16.f),
		fPlayhead(playhead > 0.f ? playhead : 0.f),
		fPitchLo(21),
		fPitchHi(108),
		fNotes(notes),
		fSelected(-1),
		fKeyPitch(-1),
		fHoverPitch(-1),
		fCursorBeat(0),
		fCursorSet(false),
		fHasClipboard(false),
		fTopPitch(60),
		fScrollDrag(0),
		fScrollGrab(60),
		fScrollGrabBeat(0.f),
		fScrollY(0),
		fScrollX(0),
		fDragNote(0),
		fDragPitch(60),
		fDragBeat(0.f),
		fDragLength(1.f),
		fGrabBeat(0.f),
		fDragMoved(false),
		fGrabIndex(-1),
		fGrabY(0.f),
		fMarqueeAdd(false),
		fShowVel(false),
		fVelOctave(-1),
		fPendingPitch(60),
		fPendingBeat(0.f)
	{
		// A0 through C8. C3 sits on the bottom of the first view.
		// Beat 0 is bar 1, same as the arrange. Zoom changes pixels per beat.
		SetViewColor(ui_rgb(28, 30, 34));
		fTopPitch = 48 + VisibleRows() - 1;
		ClampTop();
		ClampView();
	}

	void AttachedToWindow()
	{
		BView::AttachedToWindow();
		MakeFocus(true);
		ClampTop();
		ClampView();
	}

	void FrameResized(float width, float height)
	{
		(void)width;
		(void)height;
		ClampTop();
		ClampView();
		Invalidate();
	}

	void MouseDown(BPoint where)
	{
		BRect across = HScrollbarRect();
		if (across.Contains(where)) {
			MakeFocus(true);
			BRect thumb = HThumbRect();
			if (thumb.Contains(where)) {
				fScrollDrag = 2;
				fScrollGrabBeat = fViewBeat;
				fScrollX = where.x;
				SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			} else if (where.x < thumb.left)
				ScrollBeats(-ViewSpan());
			else
				ScrollBeats(ViewSpan());
			return;
		}
		BRect bar = ScrollbarRect();
		if (bar.Contains(where)) {
			MakeFocus(true);
			BRect thumb = ThumbRect();
			if (thumb.Contains(where)) {
				fScrollDrag = 1;
				fScrollGrab = fTopPitch;
				fScrollY = where.y;
				SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			} else if (where.y < thumb.top)
				ScrollByRows(VisibleRows() - 1);
			else
				ScrollByRows(1 - VisibleRows());
			return;
		}
		if (where.y < kRuler)
			return;
		MakeFocus(true);
		bool secondary = SecondaryClick();
		bool shift = ShiftDown();

		// The velocity lane is pinned under the keys. A click there never plants.
		// The gutter steps to the next octave that has notes.
		if (InLane(where.y)) {
			if (where.x < kGutter) {
				StepVelocityOctave();
				Invalidate();
				return;
			}
			int hit = VelocityHit(where);
			if (secondary) {
				if (hit >= 0) {
					int bar = BarOf(fNotes[hit].startBeat);
					int pitch = fNotes[hit].pitch;
					if (!IsSelected(hit))
						SelectColumn(bar, pitch);
					else
						KeepGroup(hit);
				}
				Invalidate();
				if (hit >= 0 || !fSelection.empty())
					ShowNoteMenu(where);
				return;
			}
			if (hit < 0)
				return;
			int bar = BarOf(fNotes[hit].startBeat);
			int pitch = fNotes[hit].pitch;
			if (shift) {
				ToggleColumn(bar, pitch);
				Invalidate();
				return;
			}
			int columnCount = 0;
			int selectedIn = 0;
			for (int i = 0; i < (int)fNotes.size(); i++) {
				if (fNotes[i].pitch != pitch || BarOf(fNotes[i].startBeat) != bar)
					continue;
				columnCount++;
				if (IsSelected(i))
					selectedIn++;
			}
			// A stem that is already part of a larger selection drags that
			// selection. Any other click takes the whole pitch in this bar.
			if (columnCount > 0 && selectedIn == columnCount
				&& (int)fSelection.size() > selectedIn)
				KeepGroup(hit);
			else
				SelectColumn(bar, pitch);
			fDragNote = 5;
			fDragMoved = false;
			fShowVel = true;
			fGrabIndex = hit;
			fGrabY = where.y;
			TakeSnap();
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			Invalidate();
			return;
		}

		int pitch = PitchAt(where.y);
		if (pitch < fPitchLo || pitch > fPitchHi)
			return;

		// The keyboard selects every note of that pitch. It does not plant one.
		if (where.x < kGutter) {
			SelectPitch(pitch);
			Invalidate();
			if (secondary)
				ShowNoteMenu(where);
			return;
		}

		float beat = SnapBeat(BeatAt(where.x));
		if (beat < fViewBeat - 0.001f || beat >= fViewBeat + ViewSpan() + 0.001f)
			return;
		if (beat < 0.f)
			beat = 0.f;
		if (beat >= fSongEnd)
			return;
		fKeyPitch = pitch;
		fCursorBeat = beat;
		fCursorSet = true;

		int hit = -1;
		for (int i = (int)fNotes.size() - 1; i >= 0; i--) {
			if (NoteRect(fNotes[i]).Contains(where)) {
				hit = i;
				break;
			}
		}
		if (hit < 0) {
			for (size_t i = 0; i < fNotes.size(); i++) {
				if (fNotes[i].pitch == pitch
					&& fabsf(fNotes[i].startBeat - beat) < 0.01f) {
					hit = (int)i;
					break;
				}
			}
		}
		if (secondary) {
			if (hit >= 0)
				KeepGroup(hit);
			Invalidate();
			ShowNoteMenu(where);
			return;
		}
		if (hit >= 0) {
			// Shift toggles. It does not start a drag.
			if (shift) {
				ToggleSelect(hit);
				Invalidate();
				return;
			}
			KeepGroup(hit);
			fDragNote = 1;
			BRect note = NoteRect(fNotes[hit]);
			if (note.Width() > 14.f && where.x >= note.right - 6.f)
				fDragNote = 2;
			fDragOrigin = where;
			fDragMoved = false;
			fDragPitch = fNotes[hit].pitch;
			fDragBeat = fNotes[hit].startBeat;
			fDragLength = fNotes[hit].lengthBeats;
			fGrabBeat = BeatAt(where.x) - fNotes[hit].startBeat;
			fGrabIndex = hit;
			TakeSnap();
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			Invalidate();
			return;
		}
		// A still click plants a note. A drag past the threshold is the marquee.
		fDragNote = 3;
		fDragMoved = false;
		fDragOrigin = where;
		fMarqueeNow = where;
		fMarqueeAdd = shift;
		fPendingPitch = pitch;
		fPendingBeat = beat;
		if (shift)
			fMarqueeBase = fSelection;
		else
			fMarqueeBase.clear();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	}

	void MouseUp(BPoint where)
	{
		(void)where;
		if (fDragNote == 3 && !fDragMoved)
			PlantNote(fPendingPitch, fPendingBeat);
		else if (((fDragNote == 1 || fDragNote == 2) && fDragMoved)
			|| fDragNote == 5)
			CommitDrag();
		fDragNote = 0;
		fScrollDrag = 0;
		fShowVel = false;
		Invalidate();
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage* message)
	{
		(void)message;
		fPointer = where;
		if (fDragNote == 3 || fDragNote == 4) {
			if (fDragNote == 3) {
				if (fabsf(where.x - fDragOrigin.x) < 3.f
					&& fabsf(where.y - fDragOrigin.y) < 3.f)
					return;
				fDragNote = 4;
				fDragMoved = true;
			}
			fMarqueeNow = where;
			ApplyMarquee();
			Invalidate();
			return;
		}
		if (fDragNote == 5) {
			ApplyVelocity(where.y);
			Invalidate();
			return;
		}
		if ((fDragNote == 1 || fDragNote == 2) && !fDragSnap.empty()) {
			if (!fDragMoved) {
				if (fabsf(where.x - fDragOrigin.x) < 3.f
					&& fabsf(where.y - fDragOrigin.y) < 3.f)
					return;
				fDragMoved = true;
			}
			if (fDragNote == 2) {
				float end = SnapCeil(BeatAt(where.x));
				ApplyLength(end - fDragBeat - fDragLength);
			} else {
				int nextPitch = PitchAt(where.y);
				if (nextPitch < fPitchLo || nextPitch > fPitchHi) {
					if (fGrabIndex >= 0 && fGrabIndex < (int)fNotes.size())
						nextPitch = fNotes[fGrabIndex].pitch;
					else
						nextPitch = fDragPitch;
				}
				int dPitch = nextPitch - fDragPitch;
				float nextBeat = SnapBeat(BeatAt(where.x) - fGrabBeat);
				if (nextBeat < 0.f)
					nextBeat = 0.f;
				float dBeat = nextBeat - fDragBeat;
				ClampMove(&dPitch, &dBeat);
				ApplyMove(dPitch, dBeat);
			}
			Invalidate();
			return;
		}
		if (fScrollDrag == 1) {
			int all = fPitchHi - fPitchLo + 1;
			int vis = VisibleRows();
			int maxOffset = all - vis;
			BRect bar = ScrollbarRect();
			float thumbH = ThumbRect().Height();
			float travel = bar.Height() - thumbH;
			int delta = 0;
			if (travel > 1.f && maxOffset > 0)
				delta = (int)roundf((where.y - fScrollY) / travel * maxOffset);
			fTopPitch = fScrollGrab - delta;
			ClampTop();
			Invalidate();
			return;
		}
		if (fScrollDrag == 2) {
			float maxBeat = fSongEnd - ViewSpan();
			if (maxBeat < 0.f)
				maxBeat = 0.f;
			BRect across = HScrollbarRect();
			float thumbW = HThumbRect().Width();
			float travel = across.Width() - thumbW;
			float delta = 0.f;
			if (travel > 1.f && maxBeat > 0.f)
				delta = (where.x - fScrollX) / travel * maxBeat;
			fViewBeat = fScrollGrabBeat + delta;
			ClampView();
			Invalidate();
			return;
		}
		int pitch = -1;
		if (transit != B_EXITED_VIEW && where.y >= kRuler
			&& !ScrollbarRect().Contains(where)
			&& !HScrollbarRect().Contains(where))
			pitch = PitchAt(where.y);
		if (pitch < fPitchLo || pitch > fPitchHi)
			pitch = -1;
		if (pitch == fHoverPitch)
			return;
		fHoverPitch = pitch;
		Invalidate();
	}

	void MessageReceived(BMessage* message)
	{
		if (message->what == '_MWC') {
			float dx = 0.f;
			float dy = 0.f;
			message->FindFloat("be:wheel_delta_x", &dx);
			message->FindFloat("be:wheel_delta_y", &dy);
			int32 modifiers = 0;
			message->FindInt32("modifiers", &modifiers);
			bool shift = (modifiers & B_SHIFT_KEY) != 0;
			bool command = (modifiers & (B_COMMAND_KEY | B_CONTROL_KEY)) != 0;
			if (command && dy != 0.f) {
				ZoomAt(dy > 0.f ? -1 : 1, BeatAt(fPointer.x));
				return;
			}
			if (dx != 0.f || (shift && dy != 0.f)) {
				float step = dx != 0.f ? dx : dy;
				float page = (float)fBeatsPerBar;
				if (page < 1.f)
					page = 1.f;
				ScrollBeats(step > 0.f ? -page : page);
				return;
			}
			if (dy != 0.f)
				ScrollByRows(dy > 0.f ? -3 : 3);
			return;
		}
		BView::MessageReceived(message);
	}

	void ZoomBy(int direction)
	{
		ZoomAt(direction, fViewBeat + ViewSpan() * 0.5f);
	}

	float SnapStep() const
	{
		return GridSnap();
	}

	void ZoomText(char* out, size_t size) const
	{
		if (out == NULL || size == 0)
			return;
		float bars = ViewSpan() / (float)fBeatsPerBar;
		if (bars < 0.1f)
			bars = 0.1f;
		if (bars >= 10.f)
			snprintf(out, size, "%.0f bars", bars);
		else
			snprintf(out, size, "%.1f bars", bars);
	}

	void SetPlayhead(float beat, bool follow)
	{
		if (fDragNote != 0)
			follow = false;
		if (beat < 0.f)
			beat = 0.f;
		float oldBeat = fPlayhead;
		float oldView = fViewBeat;
		fPlayhead = beat;
		if (follow) {
			float span = ViewSpan();
			float right = fViewBeat + span;
			if (beat < fViewBeat + span * 0.02f || beat > right - span * 0.08f) {
				fViewBeat = beat - span * 0.3f;
				ClampView();
			}
		}
		if (fabsf(fPlayhead - oldBeat) < 0.0001f
			&& fabsf(fViewBeat - oldView) < 0.0001f)
			return;
		if (fabsf(fViewBeat - oldView) > 0.0001f) {
			Invalidate();
			return;
		}
		InvalidateColumn(oldBeat);
		InvalidateColumn(fPlayhead);
	}

	void NudgeSelected(float dBeat, int dPitch)
	{
		if (fSelection.empty())
			return;
		TakeSnap();
		ClampMove(&dPitch, &dBeat);
		if (dPitch == 0 && fabsf(dBeat) < 0.0001f)
			return;
		ApplyMove(dPitch, dBeat);
		if (!CommitDrag())
			return;
		if (fSelected >= 0 && fSelected < (int)fNotes.size()) {
			const MidiNote& note = fNotes[fSelected];
			if (note.pitch > fTopPitch)
				fTopPitch = note.pitch;
			if (note.pitch < BottomPitch())
				fTopPitch = note.pitch + VisibleRows() - 1;
			ClampTop();
			if (note.startBeat < fViewBeat
				|| note.startBeat > fViewBeat + ViewSpan())
				fViewBeat = note.startBeat - ViewSpan() * 0.25f;
			ClampView();
		}
		Invalidate();
		if (Window() != NULL)
			Window()->PostMessage(kMsgMidiBars);
	}

	void CopySelected()
	{
		fClipboard.clear();
		std::vector<int> order = fSelection;
		std::sort(order.begin(), order.end(), [this](int a, int b) {
			if (a < 0 || b < 0 || a >= (int)fNotes.size() || b >= (int)fNotes.size())
				return a < b;
			if (fNotes[a].startBeat != fNotes[b].startBeat)
				return fNotes[a].startBeat < fNotes[b].startBeat;
			return fNotes[a].pitch < fNotes[b].pitch;
		});
		for (size_t i = 0; i < order.size(); i++) {
			int index = order[i];
			if (index < 0 || index >= (int)fNotes.size())
				continue;
			fClipboard.push_back(fNotes[index]);
		}
		fHasClipboard = !fClipboard.empty();
	}

	void CutSelected()
	{
		if (fSelection.empty())
			return;
		CopySelected();
		DeleteSelected();
	}

	void PasteNotes()
	{
		if (!fHasClipboard || fClipboard.empty())
			return;
		float origin = fClipboard[0].startBeat;
		for (size_t i = 1; i < fClipboard.size(); i++) {
			if (fClipboard[i].startBeat < origin)
				origin = fClipboard[i].startBeat;
		}
		float place = fCursorSet ? fCursorBeat : origin + fClipboard[0].lengthBeats;
		place = floorf(place);
		if (place < 0.f)
			place = 0.f;
		float last = floorf(fSongEnd - 1.f);
		if (last < 0.f)
			last = 0.f;
		if (place > last)
			place = last;
		float shift = place - origin;
		std::vector<MidiNote> made;
		std::vector<NoteEdit> edits;
		for (size_t i = 0; i < fClipboard.size(); i++) {
			MidiNote note = fClipboard[i];
			note.track = fTrack;
			note.startBeat = fClipboard[i].startBeat + shift;
			if (note.startBeat < 0.f)
				note.startBeat = 0.f;
			if (note.lengthBeats <= 0.f)
				note.lengthBeats = 1.f;
			if (note.pitch < fPitchLo)
				note.pitch = fPitchLo;
			if (note.pitch > fPitchHi)
				note.pitch = fPitchHi;
			made.push_back(note);
			edits.push_back(EditOf(kNoteAdd, note, note));
		}
		if (!SendEdits(edits))
			return;
		fVelOctave = -1;
		fSelection.clear();
		fSelected = (int)fNotes.size();
		for (size_t i = 0; i < made.size(); i++) {
			fSelection.push_back((int)fNotes.size());
			fNotes.push_back(made[i]);
		}
		fKeyPitch = fNotes[fSelected].pitch;
		fCursorBeat = place;
		fCursorSet = true;
		GrowSong();
		Invalidate();
	}

	void DeleteSelected()
	{
		if (fSelection.empty())
			return;
		std::vector<NoteEdit> edits;
		std::vector<MidiNote> kept;
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (IsSelected(i))
				edits.push_back(EditOf(kNoteDelete, fNotes[(size_t)i],
					fNotes[(size_t)i]));
			else
				kept.push_back(fNotes[(size_t)i]);
		}
		if (!SendEdits(edits))
			return;
		fVelOctave = -1;
		fNotes.swap(kept);
		fSelection.clear();
		fSelected = -1;
		Invalidate();
	}

	void SelectAll()
	{
		fVelOctave = -1;
		fSelection.clear();
		for (int i = 0; i < (int)fNotes.size(); i++)
			fSelection.push_back(i);
		fSelected = fSelection.empty() ? -1 : 0;
		Invalidate();
	}

	// The notes as the song has them now: after an undo, or an edit made
	// elsewhere. Our own edits are here already.
	void TakeNotes(const std::vector<MidiNote>& notes, int beatsPerBar,
		float bpm, float songBeats)
	{
		bool dragging = fDragNote == 1 || fDragNote == 2 || fDragNote == 5;
		std::vector<MidiNote> now = fNotes;
		if (dragging) {
			for (size_t i = 0; i < fDragSnap.size(); i++)
				now[(size_t)fDragSnap[i].index] = SnapNote(fDragSnap[i]);
		}
		std::vector<MidiNote> left = notes;
		bool same = now.size() == left.size();
		for (size_t i = 0; same && i < now.size(); i++) {
			size_t k = 0;
			while (k < left.size() && !SameNote(now[i], left[k]))
				k++;
			if (k == left.size())
				same = false;
			else
				left.erase(left.begin() + (int)k);
		}
		if (beatsPerBar < 1)
			beatsPerBar = 4;
		if (same && beatsPerBar == fBeatsPerBar && fabsf(bpm - fBpm) < 0.001f
			&& songBeats <= fSongEnd)
			return;
		fBeatsPerBar = beatsPerBar;
		if (bpm >= 1.f)
			fBpm = bpm;
		if (!same) {
			// A drag of notes that changed under it ends here.
			if (dragging) {
				fDragNote = 0;
				fShowVel = false;
			}
			fDragSnap.clear();
			std::vector<MidiNote> chosen;
			for (size_t i = 0; i < fSelection.size(); i++)
				chosen.push_back(now[(size_t)fSelection[i]]);
			MidiNote primary;
			bool hasPrimary = fSelected >= 0 && fSelected < (int)now.size();
			if (hasPrimary)
				primary = now[(size_t)fSelected];
			fNotes = notes;
			fSelection.clear();
			fMarqueeBase.clear();
			fSelected = -1;
			fGrabIndex = -1;
			for (int i = 0; i < (int)fNotes.size(); i++) {
				for (size_t k = 0; k < chosen.size(); k++) {
					if (chosen[k].pitch != fNotes[(size_t)i].pitch
						|| chosen[k].channel != fNotes[(size_t)i].channel
						|| fabsf(chosen[k].startBeat
							- fNotes[(size_t)i].startBeat) >= 0.004f)
						continue;
					fSelection.push_back(i);
					if (fSelected < 0 || (hasPrimary
							&& chosen[k].pitch == primary.pitch
							&& chosen[k].startBeat == primary.startBeat))
						fSelected = i;
					break;
				}
			}
		}
		if (songBeats > fSongEnd)
			fSongEnd = songBeats;
		GrowSong();
		ClampView();
		Invalidate();
	}

	void Draw(BRect update)
	{
		(void)update;
		BRect bounds = Bounds();
		int topPitch = fTopPitch;
		int bottomPitch = BottomPitch();
		float keysBottom = KeysBottom();
		float gridRight = GridRight();
		int highlight = HighlightPitch();
		SetHighColor(ui_rgb(28, 30, 34));
		FillRect(bounds);

		for (int pitch = topPitch; pitch >= bottomPitch; pitch--) {
			float top = PitchTop(pitch);
			bool natural = IsNatural(pitch);
			rgb_color row = natural ? ui_rgb(46, 48, 54) : ui_rgb(30, 32, 36);
			if (KeyHot(pitch))
				row = Blend(row, fColor, 0.22f);
			else if (pitch == fHoverPitch)
				row = Blend(row, ui_rgb(255, 255, 255), 0.06f);
			SetHighColor(row);
			FillRect(BRect(kGutter, top, gridRight, top + kKeyH));
		}

		for (int pitch = topPitch; pitch >= bottomPitch; pitch--) {
			if (!IsNatural(pitch))
				continue;
			float top = PitchTop(pitch);
			float bottom = top + kKeyH;
			rgb_color key = ui_rgb(236, 234, 226);
			if (KeyHot(pitch))
				key = Blend(key, fColor, 0.42f);
			else if (pitch == fHoverPitch)
				key = Blend(key, ui_rgb(255, 255, 255), 0.35f);
			SetHighColor(key);
			FillRect(BRect(0, top, kGutter - 1, bottom));
			SetHighColor(ui_rgb(168, 162, 150));
			StrokeLine(BPoint(0, bottom), BPoint(kGutter - 1, bottom));
		}
		for (int pitch = topPitch; pitch >= bottomPitch; pitch--) {
			if (IsNatural(pitch))
				continue;
			float top = PitchTop(pitch);
			float bottom = top + kKeyH;
			rgb_color key = ui_rgb(24, 24, 28);
			if (KeyHot(pitch))
				key = Blend(key, fColor, 0.62f);
			else if (pitch == fHoverPitch)
				key = ui_rgb(58, 58, 66);
			SetHighColor(key);
			FillRect(BRect(0, top, kBlack, bottom - 1.f));
			SetHighColor(Blend(key, ui_rgb(255, 255, 255), 0.28f));
			StrokeLine(BPoint(0, top), BPoint(kBlack, top));
		}
		SetFontSize(8);
		for (int pitch = topPitch; pitch >= bottomPitch; pitch--) {
			bool named = (pitch % 12) == 0 || pitch == highlight;
			if (!named && !PitchOccupied(pitch))
				continue;
			float top = PitchTop(pitch);
			if (PitchOccupied(pitch) && pitch != highlight) {
				float mark = IsNatural(pitch) ? kGutter - 4.f : kBlack - 3.f;
				float right = IsNatural(pitch) ? kGutter - 1.f : kBlack;
				SetHighColor(fColor);
				FillRect(BRect(mark, top + 1.f, right, top + kKeyH - 2.f));
			}
			if (!named)
				continue;
			char label[16];
			snprintf(label, sizeof(label), "%s%d", NoteName(pitch),
				pitch / 12 - 1);
			bool black = !IsNatural(pitch);
			SetHighColor(black && pitch == highlight
				? ui_rgb(255, 255, 255)
				: ui_rgb(32, 30, 28));
			float x = black && pitch == highlight ? 3.f : kBlack + 3.f;
			DrawString(label, BPoint(x, top + kKeyH - 1.f));
		}

		SetFontSize(11);
		SetHighColor(ui_rgb(22, 24, 28));
		FillRect(BRect(0, 0, bounds.right, kRuler - 1));
		SetFontSize(9);
		SetHighColor(ui_rgb(236, 240, 246));
		char tempo[24];
		snprintf(tempo, sizeof(tempo), "%.0f BPM", fBpm);
		DrawString(tempo, BPoint(4.f, 14.f));
		SetFontSize(11);
		float span = ViewSpan();
		float snap = GridSnap();
		if (snap < 0.05f)
			snap = 0.05f;
		float first = floorf(fViewBeat / snap) * snap;
		float last = fViewBeat + span;
		int steps = (int)ceilf((last - first) / snap) + 1;
		if (steps > 4000)
			steps = 4000;
		for (int step = 0; step <= steps; step++) {
			float beat = first + (float)step * snap;
			if (beat + 0.001f < fViewBeat)
				continue;
			float x = BeatX(beat);
			if (x < kGutter - 0.5f || x > gridRight + 0.5f)
				continue;
			int whole = (int)floorf(beat + 0.001f);
			bool onBeat = fabsf(beat - (float)whole) < snap * 0.2f;
			bool bar = onBeat && fBeatsPerBar > 0
				&& (whole % fBeatsPerBar) == 0 && beat <= fSongEnd + 0.001f;
			bool past = beat > fSongEnd + 0.001f;
			if (past)
				continue;
			if (bar)
				SetHighColor(ui_rgb(92, 96, 104));
			else if (onBeat)
				SetHighColor(ui_rgb(52, 54, 60));
			else
				SetHighColor(ui_rgb(40, 42, 48));
			StrokeLine(BPoint(x, kRuler), BPoint(x, keysBottom));
			if (!bar)
				continue;
			SetHighColor(ui_rgb(210, 212, 216));
			int number = whole / fBeatsPerBar + 1;
			char text[16];
			snprintf(text, sizeof(text), "%d", number);
			DrawString(text, BPoint(x + 3, kRuler - 6));
		}

		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch < bottomPitch || fNotes[i].pitch > topPitch)
				continue;
			BRect note = NoteRect(fNotes[i]);
			if (note.right < kGutter || note.left > gridRight)
				continue;
			SetHighColor(fColor);
			FillRect(note);
			SetHighColor(IsSelected(i)
				? ui_rgb(255, 255, 255) : ui_rgb(20, 16, 28));
			StrokeRect(note);
			if (i == fSelected && note.Width() > 10.f) {
				SetHighColor(ui_rgb(255, 255, 255));
				StrokeLine(BPoint(note.right - 2.f, note.top + 1.f),
					BPoint(note.right - 2.f, note.bottom - 1.f));
			}
		}

		if (fDragNote == 4) {
			BRect box = MarqueeRect();
			if (box.top < kRuler)
				box.top = kRuler;
			if (box.bottom > keysBottom)
				box.bottom = keysBottom;
			if (box.left < kGutter)
				box.left = kGutter;
			if (box.right > gridRight)
				box.right = gridRight;
			if (box.left <= box.right && box.top <= box.bottom) {
				SetHighColor(ui_rgb(40, 70, 100));
				FillRect(box);
				SetHighColor(ui_accent());
				StrokeRect(box);
			}
		}

		DrawVelocity(gridRight, keysBottom);

		float head = BeatX(fPlayhead);
		if (head >= kGutter && head <= gridRight) {
			SetHighColor(ui_playhead());
			SetPenSize(2);
			StrokeLine(BPoint(head, 0), BPoint(head, LaneBottom()));
			SetPenSize(1);
			FillTriangle(BPoint(head - 5, 0), BPoint(head + 5, 0),
				BPoint(head, 8));
		}

		if (NeedsScroll()) {
			BRect bar = ScrollbarRect();
			SetHighColor(ui_rgb(18, 18, 20));
			FillRect(bar);
			BRect thumb = ThumbRect();
			SetHighColor(ui_rgb(90, 90, 100));
			FillRect(BRect(thumb.left + 2.f, thumb.top + 2.f,
				thumb.right - 2.f, thumb.bottom - 2.f));
		}
		if (NeedsHScroll()) {
			BRect across = HScrollbarRect();
			SetHighColor(ui_rgb(52, 56, 66));
			FillRect(across);
			BRect thumb = HThumbRect();
			SetHighColor(ui_rgb(226, 230, 236));
			FillRect(BRect(thumb.left + 2.f, thumb.top + 2.f,
				thumb.right - 2.f, thumb.bottom - 2.f));
		}
		if (NeedsScroll() && NeedsHScroll()) {
			SetHighColor(ui_rgb(18, 18, 20));
			FillRect(BRect(bounds.right - kScrollW, bounds.bottom - kHScroll + 1.f,
				bounds.right, bounds.bottom));
		}

		SetHighColor(ui_rgb(70, 74, 82));
		StrokeLine(BPoint(kGutter, 0), BPoint(kGutter, keysBottom));
		StrokeLine(BPoint(0, kRuler), BPoint(bounds.right, kRuler));
	}

private:
	// 88 * 9px is 792, so a keyboard about 800px tall shows A0 through C8.
	static constexpr float kGutter = 78.f;
	static constexpr float kBlack = 46.f;
	static constexpr float kRuler = 22.f;
	static constexpr float kKeyH = 9.f;
	static constexpr float kScrollW = 14.f;
	static constexpr float kHScroll = 14.f;

	struct DragSnap {
		int		index;
		int		pitch;
		float	start;
		float	length;
		int		velocity;
	};

	static rgb_color Blend(rgb_color a, rgb_color b, float t)
	{
		if (t < 0.f)
			t = 0.f;
		if (t > 1.f)
			t = 1.f;
		a.red = (uint8)(a.red + (b.red - a.red) * t);
		a.green = (uint8)(a.green + (b.green - a.green) * t);
		a.blue = (uint8)(a.blue + (b.blue - a.blue) * t);
		return a;
	}

	static bool IsNatural(int pitch)
	{
		int step = pitch % 12;
		return step == 0 || step == 2 || step == 4 || step == 5
			|| step == 7 || step == 9 || step == 11;
	}

	static const char* NoteName(int pitch)
	{
		static const char* names[] = {
			"C", "C#", "D", "D#", "E", "F",
			"F#", "G", "G#", "A", "A#", "B"
		};
		return names[pitch % 12];
	}

	int VisibleRows() const
	{
		float body = KeysBottom() - kRuler;
		int rows = (int)(body / kKeyH);
		if (rows < 1)
			rows = 1;
		int all = fPitchHi - fPitchLo + 1;
		if (rows > all)
			rows = all;
		return rows;
	}

	int BottomPitch() const
	{
		return fTopPitch - VisibleRows() + 1;
	}

	void ClampTop()
	{
		int minTop = fPitchLo + VisibleRows() - 1;
		if (minTop > fPitchHi)
			minTop = fPitchHi;
		if (fTopPitch > fPitchHi)
			fTopPitch = fPitchHi;
		if (fTopPitch < minTop)
			fTopPitch = minTop;
	}

	void ScrollByRows(int rows)
	{
		fTopPitch += rows;
		ClampTop();
		Invalidate();
	}

	// Width of the time grid. Kept off GridRight() so the scrollbar test
	// cannot recurse through the visible page.
	float TimeWidth() const
	{
		float width = Bounds().Width() - kGutter - kScrollW;
		if (width < 1.f)
			width = 1.f;
		return width;
	}

	float ViewSpan() const
	{
		float page = TimeWidth() / fBeatWidth;
		if (page < 0.25f)
			page = 0.25f;
		return page;
	}

	float GridSnap() const
	{
		if (fBeatWidth >= 64.f)
			return 0.125f;
		if (fBeatWidth >= 32.f)
			return 0.25f;
		if (fBeatWidth >= 16.f)
			return 0.5f;
		return 1.f;
	}

	float SnapBeat(float beat) const
	{
		float grid = GridSnap();
		if (grid < 0.05f)
			grid = 0.05f;
		float snapped = floorf(beat / grid + 0.0001f) * grid;
		if (snapped < 0.f)
			snapped = 0.f;
		return snapped;
	}

	float SnapCeil(float beat) const
	{
		float grid = GridSnap();
		if (grid < 0.05f)
			grid = 0.05f;
		float snapped = ceilf((beat - 0.001f) / grid) * grid;
		if (snapped < grid)
			snapped = grid;
		return snapped;
	}

	void ZoomAt(int direction, float anchor)
	{
		float x = BeatX(anchor);
		float factor = direction > 0 ? 1.25f : 0.8f;
		float next = fBeatWidth * factor;
		if (next < 4.f)
			next = 4.f;
		if (next > 128.f)
			next = 128.f;
		if (fabsf(next - fBeatWidth) < 0.05f)
			return;
		fBeatWidth = next;
		fViewBeat = anchor - (x - kGutter) / fBeatWidth;
		ClampView();
		Invalidate();
		if (Window() != NULL)
			Window()->PostMessage(kMsgMidiBars);
	}

	void InvalidateColumn(float beat)
	{
		float x = BeatX(beat);
		if (x < kGutter - 8.f || x > GridRight() + 8.f)
			return;
		Invalidate(BRect(x - 8.f, 0, x + 8.f, Bounds().bottom));
	}

	void ClampView()
	{
		float maxBeat = fSongEnd - ViewSpan();
		if (maxBeat < 0.f)
			maxBeat = 0.f;
		if (fViewBeat < 0.f)
			fViewBeat = 0.f;
		if (fViewBeat > maxBeat)
			fViewBeat = maxBeat;
	}

	void ScrollBeats(float delta)
	{
		fViewBeat += delta;
		ClampView();
		Invalidate();
	}

	bool NeedsScroll() const
	{
		return VisibleRows() < (fPitchHi - fPitchLo + 1);
	}

	bool NeedsHScroll() const
	{
		return fSongEnd > ViewSpan() + 0.05f;
	}

	float GridBottom() const
	{
		if (!NeedsHScroll())
			return Bounds().bottom;
		return Bounds().bottom - kHScroll;
	}

	float GridRight() const
	{
		if (!NeedsScroll())
			return Bounds().right;
		return Bounds().right - kScrollW;
	}

	BRect ScrollbarRect() const
	{
		if (!NeedsScroll())
			return BRect(-1, -1, -1, -1);
		BRect bounds = Bounds();
		float bottom = KeysBottom();
		if (bottom < kRuler)
			bottom = kRuler;
		return BRect(bounds.right - kScrollW, kRuler, bounds.right, bottom);
	}

	BRect HScrollbarRect() const
	{
		if (!NeedsHScroll())
			return BRect(-1, -1, -1, -1);
		BRect bounds = Bounds();
		return BRect(kGutter, bounds.bottom - kHScroll + 1.f, GridRight(),
			bounds.bottom);
	}

	BRect HThumbRect() const
	{
		BRect bar = HScrollbarRect();
		float span = ViewSpan();
		float song = fSongEnd;
		if (song < span)
			song = span;
		float thumbW = bar.Width() * span / song;
		if (thumbW < 18.f)
			thumbW = 18.f;
		if (thumbW > bar.Width())
			thumbW = bar.Width();
		float maxBeat = song - span;
		if (maxBeat < 0.f)
			maxBeat = 0.f;
		float travel = bar.Width() - thumbW;
		float x = bar.left;
		if (maxBeat > 0.f)
			x += (fViewBeat / maxBeat) * travel;
		return BRect(x, bar.top, x + thumbW, bar.bottom);
	}

	BRect ThumbRect() const
	{
		BRect bar = ScrollbarRect();
		int all = fPitchHi - fPitchLo + 1;
		int vis = VisibleRows();
		if (vis >= all)
			return bar;
		float thumbH = bar.Height() * (float)vis / (float)all;
		if (thumbH < 18.f)
			thumbH = 18.f;
		if (thumbH > bar.Height())
			thumbH = bar.Height();
		int maxOffset = all - vis;
		int offset = fPitchHi - fTopPitch;
		if (offset < 0)
			offset = 0;
		if (offset > maxOffset)
			offset = maxOffset;
		float travel = bar.Height() - thumbH;
		float y = bar.top;
		if (maxOffset > 0)
			y += (offset / (float)maxOffset) * travel;
		return BRect(bar.left, y, bar.right, y + thumbH);
	}

	float PitchTop(int pitch) const
	{
		return kRuler + (fTopPitch - pitch) * kKeyH;
	}

	int PitchAt(float y) const
	{
		if (y < kRuler || y >= KeysBottom())
			return -1;
		int pitch = fTopPitch - (int)((y - kRuler) / kKeyH);
		if (pitch > fTopPitch || pitch < BottomPitch())
			return -1;
		return pitch;
	}

	float BeatX(float beat) const
	{
		float span = ViewSpan();
		float width = TimeWidth();
		return kGutter + (beat - fViewBeat) / span * width;
	}

	float BeatAt(float x) const
	{
		float span = ViewSpan();
		float width = TimeWidth();
		return fViewBeat + (x - kGutter) / width * span;
	}

	BRect NoteRect(const MidiNote& note) const
	{
		float top = PitchTop(note.pitch);
		float left = BeatX(note.startBeat);
		float right = BeatX(note.startBeat + note.lengthBeats);
		return BRect(left + 1.f, top + 1.f, right - 2.f, top + kKeyH - 1.f);
	}

	int HighlightPitch() const
	{
		if (fSelected >= 0 && fSelected < (int)fNotes.size())
			return fNotes[fSelected].pitch;
		return fKeyPitch;
	}

	bool PitchOccupied(int pitch) const
	{
		for (size_t i = 0; i < fNotes.size(); i++) {
			if (fNotes[i].pitch == pitch)
				return true;
		}
		return false;
	}

	bool SecondaryClick() const
	{
		if (Window() == NULL)
			return false;
		BMessage* message = Window()->CurrentMessage();
		if (message == NULL)
			return false;
		int32 buttons = 0;
		if (message->FindInt32("buttons", &buttons) != B_OK)
			return false;
		return (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
	}

	static NoteEdit EditOf(int op, const MidiNote& was, const MidiNote& now)
	{
		NoteEdit edit;
		edit.op = op;
		edit.pitch = was.pitch;
		edit.start = was.startBeat;
		edit.channel = was.channel;
		edit.newPitch = now.pitch;
		edit.newStart = now.startBeat;
		edit.newLength = now.lengthBeats;
		edit.velocity = now.velocity;
		return edit;
	}

	// All in one message, so it is one step to undo.
	bool SendEdits(const std::vector<NoteEdit>& edits)
	{
		if (edits.empty())
			return true;
		BMessage message(kMsgEditNotes);
		message.AddInt32("track", fTrack);
		for (size_t i = 0; i < edits.size(); i++) {
			message.AddInt32("op", edits[i].op);
			message.AddInt32("pitch", edits[i].pitch);
			message.AddFloat("start", edits[i].start);
			message.AddInt32("channel", edits[i].channel);
			message.AddInt32("newPitch", edits[i].newPitch);
			message.AddFloat("newStart", edits[i].newStart);
			message.AddFloat("newLength", edits[i].newLength);
			message.AddInt32("velocity", edits[i].velocity);
		}
		BMessage reply;
		if (fTarget.SendMessage(&message, &reply, 30000000, 30000000) != B_OK)
			return false;
		bool ok = false;
		reply.FindBool("ok", &ok);
		return ok;
	}

	static bool SameNote(const MidiNote& a, const MidiNote& b)
	{
		return a.pitch == b.pitch && a.channel == b.channel
			&& a.velocity == b.velocity
			&& fabsf(a.startBeat - b.startBeat) < 0.004f
			&& fabsf(a.lengthBeats - b.lengthBeats) < 0.004f;
	}

	bool ShiftDown() const
	{
		if (Window() == NULL)
			return false;
		BMessage* message = Window()->CurrentMessage();
		if (message == NULL)
			return false;
		int32 modifiers = 0;
		if (message->FindInt32("modifiers", &modifiers) != B_OK)
			return false;
		return (modifiers & B_SHIFT_KEY) != 0;
	}

	bool IsSelected(int index) const
	{
		for (size_t i = 0; i < fSelection.size(); i++) {
			if (fSelection[i] == index)
				return true;
		}
		return false;
	}

	void SelectOnly(int index)
	{
		fVelOctave = -1;
		fSelection.clear();
		if (index < 0 || index >= (int)fNotes.size()) {
			fSelected = -1;
			return;
		}
		fSelection.push_back(index);
		fSelected = index;
		fKeyPitch = fNotes[index].pitch;
	}

	void ToggleSelect(int index)
	{
		fVelOctave = -1;
		if (index < 0 || index >= (int)fNotes.size())
			return;
		for (size_t i = 0; i < fSelection.size(); i++) {
			if (fSelection[i] != index)
				continue;
			fSelection.erase(fSelection.begin() + (int)i);
			if (fSelected == index)
				fSelected = fSelection.empty() ? -1 : fSelection.back();
			if (fSelected >= 0)
				fKeyPitch = fNotes[fSelected].pitch;
			return;
		}
		fSelection.push_back(index);
		fSelected = index;
		fKeyPitch = fNotes[index].pitch;
	}

	// A note already in the group stays with it and becomes the primary.
	void KeepGroup(int index)
	{
		fVelOctave = -1;
		if (!IsSelected(index))
			SelectOnly(index);
		else if (index >= 0 && index < (int)fNotes.size()) {
			fSelected = index;
			fKeyPitch = fNotes[index].pitch;
		}
	}

	void SelectPitch(int pitch)
	{
		fVelOctave = -1;
		fKeyPitch = pitch;
		fSelection.clear();
		fSelected = -1;
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch != pitch)
				continue;
			if (fSelected < 0)
				fSelected = i;
			fSelection.push_back(i);
		}
	}

	bool PitchSelected(int pitch) const
	{
		for (size_t i = 0; i < fSelection.size(); i++) {
			int index = fSelection[i];
			if (index < 0 || index >= (int)fNotes.size())
				continue;
			if (fNotes[index].pitch == pitch)
				return true;
		}
		return false;
	}

	bool KeyHot(int pitch) const
	{
		if (pitch == fKeyPitch)
			return true;
		return PitchSelected(pitch);
	}

	float LaneHeight() const
	{
		// 72px under the keys. A short window shrinks it, and it stays usable.
		float room = Bounds().Height() - kRuler - kHScroll - 8.f * kKeyH;
		float height = 72.f;
		if (height > room)
			height = room;
		float limit = Bounds().Height() - kRuler - kKeyH - kHScroll;
		if (height > limit)
			height = limit;
		if (height < 36.f)
			height = 36.f;
		return height;
	}

	float KeysBottom() const
	{
		float top = GridBottom() - LaneHeight();
		if (top < kRuler + kKeyH)
			top = kRuler + kKeyH;
		return top;
	}

	float LaneTop() const
	{
		return KeysBottom();
	}

	float LaneBottom() const
	{
		return GridBottom();
	}

	bool InLane(float y) const
	{
		return y >= LaneTop() && y <= LaneBottom();
	}

	float VelY(int velocity) const
	{
		int v = velocity;
		if (v < 1)
			v = 1;
		if (v > 127)
			v = 127;
		float span = LaneBottom() - LaneTop();
		if (span < 1.f)
			span = 1.f;
		float t = (float)(v - 1) / 126.f;
		return LaneBottom() - t * span;
	}

	// One octave inside one bar is one velocity group. The bar is split into
	// twelve columns, one per pitch, so a full chord cannot stack on one x.
	int BarOf(float beat) const
	{
		int per = fBeatsPerBar > 0 ? fBeatsPerBar : 4;
		if (beat < 0.f)
			beat = 0.f;
		return (int)floorf(beat / (float)per + 0.0001f);
	}

	int SlotOf(float beat) const
	{
		int per = fBeatsPerBar > 0 ? fBeatsPerBar : 4;
		int bar = BarOf(beat);
		float into = beat - (float)(bar * per);
		if (into < 0.f)
			into = 0.f;
		int slot = (int)floorf(into / (float)per * 12.f);
		if (slot < 0)
			slot = 0;
		if (slot > 11)
			slot = 11;
		return slot;
	}

	void ColumnX(int bar, int slot, float* left, float* right) const
	{
		int per = fBeatsPerBar > 0 ? fBeatsPerBar : 4;
		float start = (float)(bar * per);
		float x0 = BeatX(start);
		float x1 = BeatX(start + (float)per);
		float col = (x1 - x0) / 12.f;
		if (col < 1.f)
			col = 1.f;
		if (left != NULL)
			*left = x0 + (float)slot * col;
		if (right != NULL)
			*right = x0 + (float)(slot + 1) * col;
	}

	int ActiveOctave() const
	{
		if (fVelOctave >= 0)
			return fVelOctave;
		if (fSelected >= 0 && fSelected < (int)fNotes.size())
			return fNotes[fSelected].pitch / 12;
		int count[12];
		for (int i = 0; i < 12; i++)
			count[i] = 0;
		for (size_t i = 0; i < fNotes.size(); i++) {
			int octave = fNotes[i].pitch / 12;
			if (octave >= 0 && octave < 12)
				count[octave]++;
		}
		int mid = fTopPitch - VisibleRows() / 2;
		if (mid < fPitchLo)
			mid = fPitchLo;
		if (mid > fPitchHi)
			mid = fPitchHi;
		int best = mid / 12;
		int bestCount = 0;
		int lo = fPitchLo / 12;
		int hi = fPitchHi / 12;
		for (int octave = lo; octave <= hi && octave < 12; octave++) {
			if (count[octave] > bestCount) {
				best = octave;
				bestCount = count[octave];
			}
		}
		return best;
	}

	void StepVelocityOctave()
	{
		int lo = fPitchLo / 12;
		int hi = fPitchHi / 12;
		if (hi < lo)
			return;
		bool used[12];
		for (int i = 0; i < 12; i++)
			used[i] = false;
		int count = 0;
		for (size_t i = 0; i < fNotes.size(); i++) {
			int octave = fNotes[i].pitch / 12;
			if (octave < 0 || octave >= 12 || used[octave])
				continue;
			used[octave] = true;
			count++;
		}
		int current = ActiveOctave();
		if (current < lo)
			current = lo;
		if (current > hi)
			current = hi;
		int span = hi - lo + 1;
		for (int step = 1; step <= span; step++) {
			int octave = lo + (current - lo + step) % span;
			if (count == 0 || (octave >= 0 && octave < 12 && used[octave])) {
				fVelOctave = octave;
				return;
			}
		}
	}

	int ColumnRep(int bar, int pitch) const
	{
		int first = -1;
		int selected = -1;
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch != pitch || BarOf(fNotes[i].startBeat) != bar)
				continue;
			if (first < 0)
				first = i;
			if (i == fSelected)
				return i;
			if (selected < 0 && IsSelected(i))
				selected = i;
		}
		if (selected >= 0)
			return selected;
		return first;
	}

	void SelectColumn(int bar, int pitch)
	{
		fVelOctave = -1;
		fSelection.clear();
		fSelected = -1;
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch != pitch || BarOf(fNotes[i].startBeat) != bar)
				continue;
			if (fSelected < 0)
				fSelected = i;
			fSelection.push_back(i);
		}
		if (fSelected >= 0)
			fKeyPitch = pitch;
	}

	void ToggleColumn(int bar, int pitch)
	{
		fVelOctave = -1;
		int count = 0;
		int selected = 0;
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch != pitch || BarOf(fNotes[i].startBeat) != bar)
				continue;
			count++;
			if (IsSelected(i))
				selected++;
		}
		if (count == 0)
			return;
		if (selected == count) {
			std::vector<int> kept;
			for (size_t i = 0; i < fSelection.size(); i++) {
				int index = fSelection[i];
				if (index < 0 || index >= (int)fNotes.size())
					continue;
				if (fNotes[index].pitch == pitch
					&& BarOf(fNotes[index].startBeat) == bar)
					continue;
				kept.push_back(index);
			}
			fSelection.swap(kept);
			fSelected = fSelection.empty() ? -1 : fSelection.back();
			if (fSelected >= 0)
				fKeyPitch = fNotes[fSelected].pitch;
			return;
		}
		for (int i = 0; i < (int)fNotes.size(); i++) {
			if (fNotes[i].pitch != pitch || BarOf(fNotes[i].startBeat) != bar)
				continue;
			if (IsSelected(i))
				continue;
			fSelection.push_back(i);
			fSelected = i;
			fKeyPitch = pitch;
		}
	}

	BRect VelRect(const MidiNote& note) const
	{
		if (note.pitch / 12 != ActiveOctave())
			return BRect(0, 0, -1, -1);
		int slot = note.pitch % 12;
		if (slot < 0)
			slot += 12;
		float left = 0.f;
		float right = 0.f;
		ColumnX(BarOf(note.startBeat), slot, &left, &right);
		float inset = (right - left) > 3.f ? 1.f : 0.f;
		left += inset;
		right -= inset;
		if (left < kGutter)
			left = kGutter;
		float gridRight = GridRight();
		if (right > gridRight)
			right = gridRight;
		if (right <= left + 0.5f)
			return BRect(0, 0, -1, -1);
		float top = VelY(note.velocity);
		float bottom = LaneBottom() - 1.f;
		if (top > bottom - 2.f)
			top = bottom - 2.f;
		return BRect(left, top, right, bottom);
	}

	int VelocityHit(BPoint where) const
	{
		if (where.x < kGutter || !InLane(where.y))
			return -1;
		float beat = BeatAt(where.x);
		if (beat < -0.001f)
			return -1;
		int bar = BarOf(beat);
		int slot = SlotOf(beat);
		int pitch = ActiveOctave() * 12 + slot;
		if (pitch < fPitchLo || pitch > fPitchHi)
			return -1;
		return ColumnRep(bar, pitch);
	}

	static bool RectsHit(BRect a, BRect b)
	{
		if (a.left > a.right || a.top > a.bottom)
			return false;
		if (b.left > b.right || b.top > b.bottom)
			return false;
		if (a.right < b.left || b.right < a.left)
			return false;
		if (a.bottom < b.top || b.bottom < a.top)
			return false;
		return true;
	}

	BRect MarqueeRect() const
	{
		float left = fDragOrigin.x;
		float top = fDragOrigin.y;
		float right = fMarqueeNow.x;
		float bottom = fMarqueeNow.y;
		if (right < left) {
			float swap = left;
			left = right;
			right = swap;
		}
		if (bottom < top) {
			float swap = top;
			top = bottom;
			bottom = swap;
		}
		return BRect(left, top, right, bottom);
	}

	void ApplyMarquee()
	{
		fVelOctave = -1;
		BRect box = MarqueeRect();
		if (box.top < kRuler)
			box.top = kRuler;
		if (box.bottom > KeysBottom())
			box.bottom = KeysBottom();
		if (box.left < kGutter)
			box.left = kGutter;
		fSelection = fMarqueeBase;
		if (box.left <= box.right && box.top <= box.bottom) {
			for (int i = 0; i < (int)fNotes.size(); i++) {
				if (!RectsHit(NoteRect(fNotes[i]), box))
					continue;
				if (!IsSelected(i))
					fSelection.push_back(i);
			}
		}
		if (!IsSelected(fSelected))
			fSelected = fSelection.empty() ? -1 : fSelection[0];
		if (fSelected >= 0 && fSelected < (int)fNotes.size())
			fKeyPitch = fNotes[fSelected].pitch;
	}

	void TakeSnap()
	{
		fDragSnap.clear();
		for (size_t i = 0; i < fSelection.size(); i++) {
			int index = fSelection[i];
			if (index < 0 || index >= (int)fNotes.size())
				continue;
			const MidiNote& note = fNotes[index];
			DragSnap snap;
			snap.index = index;
			snap.pitch = note.pitch;
			snap.start = note.startBeat;
			snap.length = note.lengthBeats;
			snap.velocity = note.velocity;
			fDragSnap.push_back(snap);
		}
	}

	MidiNote SnapNote(const DragSnap& snap) const
	{
		MidiNote note = fNotes[(size_t)snap.index];
		note.pitch = snap.pitch;
		note.startBeat = snap.start;
		note.lengthBeats = snap.length;
		note.velocity = snap.velocity;
		return note;
	}

	void RestoreSnap()
	{
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			const DragSnap& snap = fDragSnap[i];
			if (snap.index < 0 || snap.index >= (int)fNotes.size())
				continue;
			fNotes[(size_t)snap.index] = SnapNote(snap);
		}
	}

	void ClampMove(int* dPitch, float* dBeat) const
	{
		if (dPitch == NULL || dBeat == NULL || fDragSnap.empty())
			return;
		int minPitch = 127;
		int maxPitch = 0;
		float minStart = 1.0e9f;
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			if (fDragSnap[i].pitch < minPitch)
				minPitch = fDragSnap[i].pitch;
			if (fDragSnap[i].pitch > maxPitch)
				maxPitch = fDragSnap[i].pitch;
			if (fDragSnap[i].start < minStart)
				minStart = fDragSnap[i].start;
		}
		if (minPitch + *dPitch < fPitchLo)
			*dPitch = fPitchLo - minPitch;
		if (maxPitch + *dPitch > fPitchHi)
			*dPitch = fPitchHi - maxPitch;
		if (minStart + *dBeat < 0.f)
			*dBeat = -minStart;
	}

	void ApplyMove(int dPitch, float dBeat)
	{
		fVelOctave = -1;
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			const DragSnap& snap = fDragSnap[i];
			if (snap.index < 0 || snap.index >= (int)fNotes.size())
				continue;
			MidiNote& note = fNotes[snap.index];
			note.pitch = snap.pitch + dPitch;
			note.startBeat = snap.start + dBeat;
			note.lengthBeats = snap.length;
			note.velocity = snap.velocity;
		}
		if (fSelected >= 0 && fSelected < (int)fNotes.size())
			fKeyPitch = fNotes[fSelected].pitch;
	}

	void ApplyLength(float dLen)
	{
		float minLength = GridSnap();
		if (minLength < 0.125f)
			minLength = 0.125f;
		float shortest = 1.0e9f;
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			if (fDragSnap[i].length < shortest)
				shortest = fDragSnap[i].length;
		}
		if (shortest + dLen < minLength)
			dLen = minLength - shortest;
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			const DragSnap& snap = fDragSnap[i];
			if (snap.index < 0 || snap.index >= (int)fNotes.size())
				continue;
			MidiNote& note = fNotes[snap.index];
			note.pitch = snap.pitch;
			note.startBeat = snap.start;
			note.lengthBeats = snap.length + dLen;
			note.velocity = snap.velocity;
		}
	}

	void ApplyVelocity(float y)
	{
		float span = LaneBottom() - LaneTop();
		if (span < 1.f)
			span = 1.f;
		int delta = (int)lroundf((fGrabY - y) / span * 126.f);
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			const DragSnap& snap = fDragSnap[i];
			if (snap.index < 0 || snap.index >= (int)fNotes.size())
				continue;
			int velocity = snap.velocity + delta;
			if (velocity < 1)
				velocity = 1;
			if (velocity > 127)
				velocity = 127;
			fNotes[snap.index].velocity = velocity;
		}
		fShowVel = true;
	}

	void GrowSong()
	{
		float per = (float)fBeatsPerBar;
		if (per < 1.f)
			per = 1.f;
		for (size_t i = 0; i < fNotes.size(); i++) {
			float end = fNotes[i].startBeat + fNotes[i].lengthBeats;
			if (end > fSongEnd)
				fSongEnd = ceilf(end / per) * per;
		}
	}

	void PlantNote(int pitch, float beat)
	{
		if (pitch < fPitchLo || pitch > fPitchHi)
			return;
		MidiNote note;
		note.track = fTrack;
		note.pitch = pitch;
		note.startBeat = beat;
		note.lengthBeats = GridSnap();
		if (note.lengthBeats < 0.25f)
			note.lengthBeats = 0.25f;
		note.velocity = 96;
		if (!SendEdits(std::vector<NoteEdit>(1, EditOf(kNoteAdd, note, note))))
			return;
		fNotes.push_back(note);
		SelectOnly((int)fNotes.size() - 1);
		GrowSong();
	}

	// Sends what the drag changed. The view goes back when that fails.
	bool CommitDrag()
	{
		std::vector<NoteEdit> edits;
		for (size_t i = 0; i < fDragSnap.size(); i++) {
			MidiNote was = SnapNote(fDragSnap[i]);
			const MidiNote& now = fNotes[(size_t)fDragSnap[i].index];
			if (was.pitch != now.pitch || was.velocity != now.velocity
				|| fabsf(was.startBeat - now.startBeat) >= 0.001f
				|| fabsf(was.lengthBeats - now.lengthBeats) >= 0.001f)
				edits.push_back(EditOf(kNoteChange, was, now));
		}
		if (!SendEdits(edits)) {
			RestoreSnap();
			return false;
		}
		GrowSong();
		return true;
	}

	void DrawVelocity(float gridRight, float keysBottom)
	{
		float top = keysBottom;
		float bottom = LaneBottom();
		if (bottom <= top + 1.f)
			return;
		SetHighColor(ui_rgb(14, 20, 28));
		FillRect(BRect(0, top, gridRight, bottom));
		if (NeedsScroll()) {
			SetHighColor(ui_rgb(18, 18, 20));
			FillRect(BRect(gridRight + 1.f, top, Bounds().right, bottom));
		}
		int per = fBeatsPerBar > 0 ? fBeatsPerBar : 4;
		int firstBar = (int)floorf(fViewBeat / (float)per);
		int lastBar = (int)ceilf((fViewBeat + ViewSpan()) / (float)per) + 1;
		SetHighColor(ui_rgb(40, 48, 60));
		for (int bar = firstBar; bar <= lastBar; bar++) {
			float beat = (float)(bar * per);
			if (beat < 0.f || beat > fSongEnd + 0.001f)
				continue;
			float x = BeatX(beat);
			if (x < kGutter || x > gridRight)
				continue;
			StrokeLine(BPoint(x, top), BPoint(x, bottom));
		}
		SetHighColor(ui_rgb(36, 44, 56));
		float guide = VelY(64);
		StrokeLine(BPoint(kGutter, guide), BPoint(gridRight, guide));
		guide = VelY(96);
		StrokeLine(BPoint(kGutter, guide), BPoint(gridRight, guide));
		int octave = ActiveOctave();
		for (int pass = 0; pass < 2; pass++) {
			for (int i = 0; i < (int)fNotes.size(); i++) {
				if (fNotes[i].pitch / 12 != octave)
					continue;
				int barIndex = BarOf(fNotes[i].startBeat);
				if (ColumnRep(barIndex, fNotes[i].pitch) != i)
					continue;
				bool hot = IsSelected(i);
				if (pass == 0 && hot)
					continue;
				if (pass == 1 && !hot)
					continue;
				BRect bar = VelRect(fNotes[i]);
				if (bar.left > bar.right)
					continue;
				rgb_color color = fColor;
				if (!IsNatural(fNotes[i].pitch))
					color = Blend(color, ui_rgb(14, 20, 28), 0.45f);
				if (!hot)
					color = Blend(color, ui_rgb(14, 20, 28), 0.35f);
				SetHighColor(color);
				FillRect(bar);
				if (hot) {
					SetHighColor(ui_rgb(255, 255, 255));
					StrokeLine(BPoint(bar.left, bar.top), BPoint(bar.right, bar.top));
				}
			}
		}
		SetHighColor(ui_rgb(70, 74, 82));
		StrokeLine(BPoint(0, top), BPoint(gridRight, top));
		SetFontSize(11);
		SetHighColor(ui_rgb(180, 188, 198));
		DrawString("Vel", BPoint(6.f, top + 14.f));
		char oct[16];
		snprintf(oct, sizeof(oct), "%s%d", NoteName(octave * 12), octave - 1);
		SetHighColor(ui_rgb(236, 240, 246));
		DrawString(oct, BPoint(6.f, top + 28.f));
		if (fShowVel && fSelected >= 0 && fSelected < (int)fNotes.size()) {
			char text[8];
			snprintf(text, sizeof(text), "%d", fNotes[fSelected].velocity);
			SetHighColor(ui_rgb(255, 255, 255));
			DrawString(text, BPoint(36.f, top + 14.f));
		}
	}

	void ShowNoteMenu(BPoint where)
	{
		BPopUpMenu menu("notes", false, false);
		BMenuItem* cut = new BMenuItem("Cut", NULL, 'X', B_COMMAND_KEY);
		BMenuItem* copy = new BMenuItem("Copy", NULL, 'C', B_COMMAND_KEY);
		BMenuItem* paste = new BMenuItem("Paste", NULL, 'V', B_COMMAND_KEY);
		BMenuItem* remove = new BMenuItem("Delete", NULL);
		bool selected = !fSelection.empty();
		cut->SetEnabled(selected);
		copy->SetEnabled(selected);
		paste->SetEnabled(fHasClipboard);
		remove->SetEnabled(selected);
		menu.AddItem(cut);
		menu.AddItem(copy);
		menu.AddItem(paste);
		menu.AddSeparatorItem();
		menu.AddItem(remove);
		BMenuItem* chosen = menu.Go(ConvertToScreen(where));
		if (chosen == cut)
			CutSelected();
		else if (chosen == copy)
			CopySelected();
		else if (chosen == paste)
			PasteNotes();
		else if (chosen == remove)
			DeleteSelected();
	}

	BMessenger				fTarget;
	int						fTrack;
	rgb_color				fColor;
	int						fBeatsPerBar;
	float					fSongEnd;
	float					fViewBeat;
	float					fBpm;
	float					fBeatWidth;
	float					fPlayhead;
	int						fPitchLo;
	int						fPitchHi;
	std::vector<MidiNote>	fNotes;
	int						fSelected;
	int						fKeyPitch;
	int						fHoverPitch;
	float					fCursorBeat;
	bool					fCursorSet;
	std::vector<MidiNote>	fClipboard;
	bool					fHasClipboard;
	int						fTopPitch;
	int						fScrollDrag;
	int						fScrollGrab;
	float					fScrollGrabBeat;
	float					fScrollY;
	float					fScrollX;
	BPoint					fPointer;
	int						fDragNote;
	BPoint					fDragOrigin;
	int						fDragPitch;
	float					fDragBeat;
	float					fDragLength;
	float					fGrabBeat;
	bool					fDragMoved;
	int						fGrabIndex;
	float					fGrabY;
	bool					fMarqueeAdd;
	bool					fShowVel;
	int						fVelOctave;
	int						fPendingPitch;
	float					fPendingBeat;
	BPoint					fMarqueeNow;
	std::vector<int>		fSelection;
	std::vector<int>		fMarqueeBase;
	std::vector<DragSnap>	fDragSnap;
};


class OptionsWindow : public SetupDialog {
public:
	OptionsWindow(BRect over, BMessenger target)
		:
		SetupDialog(center_frame(over, 620, 400), "Options", target)
	{
		Options now = options();
		fTabs = new BTabView(BRect(8, 8, 612, 340), "tabs", B_WIDTH_FROM_LABEL,
			B_FOLLOW_NONE);
		AddChild(fTabs);

		BView* general = make_page("General");
		char undoText[16];
		snprintf(undoText, sizeof(undoText), "%d", now.undoSteps);
		fUndo = add_text(general, BRect(16, 16, 300, 38), "undo",
			"Undo steps (up to 200):", undoText, 190);
		static const char* recentLabels[] = { "5", "10", "20", "50" };
		fRecent = add_menu(general, BRect(16, 52, 300, 74), "recent",
			"Recent sessions shown:", recentLabels, 4,
			number_index(recentLabels, 4, now.recentSessions), 190);
		fBackup = add_check(general, BRect(16, 92, 560, 114), "backup",
			"Save a backup of the session every two minutes", now.backup);
		fScan = add_check(general, BRect(16, 124, 560, 146), "scan",
			"Look for plug-ins at start", now.scanPlugins);
		add_page(fTabs, general);

		BView* audio = make_page("Audio");
		std::vector<EngineDevice> cards = engine_audio_devices();
		fOutput = AddDevices(audio, BRect(16, 16, 570, 38), "Output:",
			"Same as Kanso", cards, false, now.audioOutput, &fOutputs);
		fInput = AddDevices(audio, BRect(16, 52, 570, 74), "Input:", "None",
			cards, true, now.audioInput, &fInputs);
		static const char* sizes[] = {
			"64", "128", "256", "512", "1024", "2048", "4096"
		};
		fBuffer = add_menu(audio, BRect(16, 88, 570, 110), "buffer",
			"Buffer size:", sizes, 7, number_index(sizes, 7, now.bufferSize),
			110);
		audio->AddChild(new BStringView(BRect(16, 120, 570, 140), "buffers",
			"Smaller answers faster, larger does not crackle. Two different "
			"cards use at least 1024."));
		fHear = add_check(audio, BRect(16, 152, 570, 174), "hear",
			"Play the input of an armed audio track (not with a microphone "
			"near speakers)", now.hearArmed);
		audio->AddChild(new BStringView(BRect(16, 190, 570, 210), "direct",
			"A card that is chosen as output here is not free for other "
			"programs."));
		audio->AddChild(new BStringView(BRect(16, 212, 570, 232), "where",
			"The inputs, outputs and MIDI channels of each track are under "
			"Send in the console."));
		add_page(fTabs, audio);

		BView* metronome = make_page("Metronome");
		fEmphasis = add_check(metronome, BRect(16, 16, 560, 38), "emph",
			"Accent the first beat of a bar", now.clickAccent);
		fRecordOnly = add_check(metronome, BRect(16, 48, 560, 70), "reconly",
			"Play only while recording", now.clickOnlyRecording);
		add_page(fTabs, metronome);

		BView* folders = make_page("Folders");
		fProjects = add_text(folders, BRect(16, 16, 570, 38), "parent",
			"New sessions:", now.projects.c_str(), 110);
		fSamples = add_text(folders, BRect(16, 52, 570, 74), "audio",
			"Samples:", now.samples.c_str(), 110);
		fPlugins = add_text(folders, BRect(16, 88, 570, 110), "vst",
			"Plug-ins:", now.plugins.c_str(), 110);
		folders->AddChild(new BStringView(BRect(16, 124, 570, 144), "several",
			"Samples and Plug-ins can name several folders, with : between them."));
		folders->AddChild(new BStringView(BRect(16, 146, 570, 166), "note",
			paths_noexec(paths().vst)
				? "Home folders cannot run programs here. Install plug-ins from the App Store."
				: "Put a plug-in in MediaWerks/VST, then press Apply to look again."));
		add_page(fTabs, folders);

		add_button(this, BRect(412, 356, 500, 384), "Close", B_QUIT_REQUESTED,
			false);
		add_button(this, BRect(512, 356, 608, 384), "Apply", kApplyOptions,
			true);
	}

	void MessageReceived(BMessage* message)
	{
		int page = PageFromMessage(message->what);
		if (page >= 0) {
			SelectPage(page);
			return;
		}
		if (message->what == kApplyOptions) {
			Apply();
			return;
		}
		BWindow::MessageReceived(message);
	}

private:
	// The first item is for no card. A chosen card that is not there now stays
	// in the list, so that Apply does not forget it.
	BMenuField* AddDevices(BView* page, BRect frame, const char* label,
		const char* first, const std::vector<EngineDevice>& cards, bool input,
		const std::string& chosen, std::vector<std::string>* ids)
	{
		std::vector<std::string> names(1, first);
		ids->assign(1, "");
		int marked = 0;
		for (size_t i = 0; i < cards.size(); i++) {
			if (input ? !cards[i].input : !cards[i].output)
				continue;
			if (cards[i].id == chosen)
				marked = (int)ids->size();
			ids->push_back(cards[i].id);
			names.push_back(cards[i].name);
		}
		if (marked == 0 && !chosen.empty()) {
			marked = (int)ids->size();
			ids->push_back(chosen);
			names.push_back(chosen + " (not connected)");
		}
		std::vector<const char*> labels;
		for (size_t i = 0; i < names.size(); i++)
			labels.push_back(names[i].c_str());
		return add_menu(page, frame, label, label, labels.data(),
			(int)labels.size(), marked, 110);
	}

	static std::string Picked(BMenuField* field,
		const std::vector<std::string>& ids)
	{
		int32 index = field->Menu()->IndexOf(field->Menu()->FindMarked());
		return index >= 0 && index < (int32)ids.size() ? ids[index] : "";
	}

	void Apply()
	{
		Options before = options();
		Options chosen;
		chosen.audioOutput = Picked(fOutput, fOutputs);
		chosen.audioInput = Picked(fInput, fInputs);
		chosen.bufferSize = atoi(marked_label(fBuffer, "256"));
		chosen.hearArmed = checked(fHear);
		chosen.undoSteps = atoi(field_text(fUndo));
		chosen.recentSessions = atoi(marked_label(fRecent, "10"));
		chosen.backup = checked(fBackup);
		chosen.scanPlugins = checked(fScan);
		chosen.clickAccent = checked(fEmphasis);
		chosen.clickOnlyRecording = checked(fRecordOnly);
		chosen.projects = field_text(fProjects);
		chosen.samples = field_text(fSamples);
		chosen.plugins = field_text(fPlugins);
		if (!options_set(chosen)) {
			(new BAlert("Options", "The options could not be saved. They hold "
				"until MediaWerks quits.", "OK", NULL, NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go();
		}
		// Shows what was made of the numbers.
		Options now = options();
		char undoText[16];
		snprintf(undoText, sizeof(undoText), "%d", now.undoSteps);
		fUndo->SetText(undoText);
		fProjects->SetText(now.projects.c_str());
		fSamples->SetText(now.samples.c_str());
		fPlugins->SetText(now.plugins.c_str());
		BMessage result(kMsgOptionsResult);
		result.AddBool("audio", now.audioOutput != before.audioOutput
			|| now.audioInput != before.audioInput
			|| now.bufferSize != before.bufferSize);
		fTarget.SendMessage(&result);
	}

	BTextControl*	fUndo;
	BMenuField*		fRecent;
	BCheckBox*		fBackup;
	BCheckBox*		fScan;
	BMenuField*		fOutput;
	BMenuField*		fInput;
	BMenuField*		fBuffer;
	std::vector<std::string>	fOutputs;
	std::vector<std::string>	fInputs;
	BCheckBox*		fHear;
	BCheckBox*		fEmphasis;
	BCheckBox*		fRecordOnly;
	BTextControl*	fProjects;
	BTextControl*	fSamples;
	BTextControl*	fPlugins;
};


class SongSetupWindow : public SetupDialog {
public:
	SongSetupWindow(BRect over, BMessenger target, const Song& song)
		:
		SetupDialog(center_frame(over, 620, 400), "Song Setup", target)
	{
		fTabs = new BTabView(BRect(8, 8, 612, 340), "tabs", B_WIDTH_FROM_LABEL,
			B_FOLLOW_NONE);
		AddChild(fTabs);

		BView* general = make_page("General");
		char bpmText[16];
		snprintf(bpmText, sizeof(bpmText), "%.1f", song.bpm);
		fTempo = add_text(general, BRect(16, 16, 520, 38), "tempo", "Tempo:",
			bpmText, 140);
		static const char* numerators[] = {
			"2", "3", "4", "5", "6", "7", "8", "9", "12"
		};
		fBeats = add_menu(general, BRect(16, 56, 520, 78), "beats",
			"Beats per bar:", numerators, 9,
			number_index(numerators, 9, song.beatsPerBar), 140);
		static const char* units[] = { "2", "4", "8", "16" };
		fUnit = add_menu(general, BRect(16, 96, 520, 118), "unit",
			"Beat value:", units, 4,
			number_index(units, 4, song.beatUnit), 140);
		static const char* keys[] = {
			"C", "G", "D", "A", "E", "B", "F#", "F", "Bb", "Eb", "Ab", "Db",
			"Am", "Em", "Bm", "Dm", "Gm", "Cm"
		};
		fKey = add_menu(general, BRect(16, 136, 520, 158), "key", "Key:",
			keys, 18, label_index(keys, 18, song.keySignature.String()), 140);
		char barText[16];
		snprintf(barText, sizeof(barText), "%d",
			song.lengthBars > 0 ? song.lengthBars : 32);
		fBars = add_text(general, BRect(16, 176, 520, 198), "bars",
			"Length (bars):", barText, 140);
		add_page(fTabs, general);

		BView* meta = make_page("About the Song");
		fTitle = add_text(meta, BRect(16, 16, 570, 38), "title", "Title:",
			song.title.String(), 120);
		fArtist = add_text(meta, BRect(16, 56, 570, 78), "artist", "Artist:",
			song.artist.String(), 120);
		fAlbum = add_text(meta, BRect(16, 96, 570, 118), "album", "Album:",
			song.album.String(), 120);
		fGenre = add_text(meta, BRect(16, 136, 570, 158), "genre", "Genre:",
			song.genre.String(), 120);
		fYear = add_text(meta, BRect(16, 176, 420, 198), "year", "Year:",
			song.year.String(), 120);
		fCopyright = add_text(meta, BRect(16, 216, 570, 238), "copy",
			"Copyright:", song.copyright.String(), 120);
		add_page(fTabs, meta);

		add_button(this, BRect(412, 356, 500, 384), "Close", B_QUIT_REQUESTED,
			false);
		add_button(this, BRect(512, 356, 608, 384), "Apply", kApplySong, true);
	}

	void MessageReceived(BMessage* message)
	{
		int page = PageFromMessage(message->what);
		if (page >= 0) {
			SelectPage(page);
			return;
		}
		if (message->what == kApplySong) {
			Apply();
			return;
		}
		BWindow::MessageReceived(message);
	}

private:
	void Apply()
	{
		float bpm = (float)atof(field_text(fTempo));
		int bars = atoi(field_text(fBars));
		if (bpm < 20.f || bpm > 320.f || bars < 1 || bars > 1024) {
			(new BAlert("Song Setup",
				"Tempo must be between 20 and 320.\n"
				"Length must be between 1 and 1024 bars.",
				"OK", NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go();
			return;
		}
		BMessage result(kMsgSongSetupResult);
		result.AddFloat("bpm", bpm);
		result.AddInt32("beats", atoi(marked_label(fBeats, "4")));
		result.AddInt32("unit", atoi(marked_label(fUnit, "4")));
		result.AddString("key", marked_label(fKey, "C"));
		result.AddInt32("bars", bars);
		result.AddString("title", field_text(fTitle));
		result.AddString("artist", field_text(fArtist));
		result.AddString("album", field_text(fAlbum));
		result.AddString("genre", field_text(fGenre));
		result.AddString("year", field_text(fYear));
		result.AddString("copy", field_text(fCopyright));
		fTarget.SendMessage(&result);
	}

	BTextControl*	fTempo;
	BMenuField*	fBeats;
	BMenuField*	fUnit;
	BMenuField*	fKey;
	BTextControl*	fBars;
	BTextControl*	fTitle;
	BTextControl*	fArtist;
	BTextControl*	fAlbum;
	BTextControl*	fGenre;
	BTextControl*	fYear;
	BTextControl*	fCopyright;
};


class MidiWindow : public SetupDialog {
public:
	MidiWindow(BRect over, BMessenger target, const char* title,
		RollView* roll)
		:
		SetupDialog(editor_frame(over), title, target),
		fRoll(roll),
		fZoomOut(NULL),
		fZoomIn(NULL),
		fZoomLabel(NULL),
		fClose(NULL)
	{
		// Floats over the arrange so playback does not bury the roll.
		// Escape must not dismiss it while the song is rolling.
		SetType(B_FLOATING_WINDOW);
		SetFlags((Flags() & ~(B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_CLOSE_ON_ESCAPE)) | B_WILL_ACCEPT_FIRST_CLICK);
		SetSizeLimits(520, 2000, 280, 1400);
		AddChild(fRoll);
		BMessage* out = new BMessage(kMsgMidiZoom);
		out->AddInt32("dir", -1);
		BMessage* in = new BMessage(kMsgMidiZoom);
		in->AddInt32("dir", 1);
		fZoomOut = new BButton(BRect(0, 0, 36, 28), "zoom-out", "-", out);
		fZoomIn = new BButton(BRect(0, 0, 36, 28), "zoom-in", "+", in);
		fZoomLabel = new BStringView(BRect(0, 0, 88, 28), "bars", "bars");
		AddChild(fZoomOut);
		AddChild(fZoomIn);
		AddChild(fZoomLabel);
		fZoomLabel->SetFontSize(12);
		fClose = add_button(this, BRect(0, 0, 104, 28), "Close",
			B_QUIT_REQUESTED, false);
		Layout(Bounds().Width(), Bounds().Height());
		UpdateZoomLabel();
	}

	void FrameResized(float width, float height)
	{
		Layout(width, height);
		UpdateZoomLabel();
	}

	void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgMidiHead && fRoll != NULL) {
			float beat = 0.f;
			bool follow = false;
			message->FindFloat("beat", &beat);
			message->FindBool("follow", &follow);
			fRoll->SetPlayhead(beat, follow);
			return;
		}
		if (message->what == kMsgMidiZoom && fRoll != NULL) {
			int32 dir = 1;
			message->FindInt32("dir", &dir);
			fRoll->ZoomBy(dir > 0 ? 1 : -1);
			UpdateZoomLabel();
			return;
		}
		if (message->what == kMsgMidiBars) {
			UpdateZoomLabel();
			return;
		}
		if (message->what == kMsgMidiFront) {
			Activate(true);
			return;
		}
		if (message->what == kMsgMidiNotes && fRoll != NULL) {
			std::vector<MidiNote> notes;
			MidiNote note;
			int32 value = 0;
			for (int32 i = 0; message->FindInt32("pitch", i, &value) == B_OK;
				i++) {
				note.pitch = value;
				message->FindFloat("start", i, &note.startBeat);
				message->FindFloat("length", i, &note.lengthBeats);
				message->FindInt32("velocity", i, &value);
				note.velocity = value;
				message->FindInt32("channel", i, &value);
				note.channel = value;
				notes.push_back(note);
			}
			int32 per = 4;
			float bpm = 120.f;
			float beats = 0.f;
			message->FindInt32("per", &per);
			message->FindFloat("bpm", &bpm);
			message->FindFloat("beats", &beats);
			fRoll->TakeNotes(notes, per, bpm, beats);
			const char* title = message->FindString("title");
			if (title != NULL && strcmp(title, Title()) != 0)
				SetTitle(title);
			UpdateZoomLabel();
			return;
		}
		BWindow::MessageReceived(message);
	}

	void DispatchMessage(BMessage* message, BHandler* handler)
	{
		if (message->what == B_KEY_DOWN && fRoll != NULL) {
			int32 modifiers = 0;
			message->FindInt32("modifiers", &modifiers);
			const char* bytes = message->FindString("bytes");
			if (bytes != NULL && (modifiers & B_COMMAND_KEY) != 0) {
				char key = bytes[0];
				if (key == 'z' || key == 'Z') {
					fTarget.SendMessage((modifiers & B_SHIFT_KEY) != 0
						? kMsgRedo : kMsgUndo);
					return;
				}
				if (key == 'a' || key == 'A') {
					fRoll->SelectAll();
					return;
				}
				if (key == 'x' || key == 'X') {
					fRoll->CutSelected();
					return;
				}
				if (key == 'c' || key == 'C') {
					fRoll->CopySelected();
					return;
				}
				if (key == 'v' || key == 'V') {
					fRoll->PasteNotes();
					return;
				}
				if (key == '+' || key == '=') {
					fRoll->ZoomBy(1);
					UpdateZoomLabel();
					return;
				}
				if (key == '-' || key == '_') {
					fRoll->ZoomBy(-1);
					UpdateZoomLabel();
					return;
				}
			}
			if (bytes != NULL && (modifiers & B_COMMAND_KEY) == 0) {
				unsigned char key = (unsigned char)bytes[0];
				if (key == B_SPACE) {
					BMessage play(kMsgPlay);
					fTarget.SendMessage(&play);
					return;
				}
				if (key == '+' || key == '=') {
					fRoll->ZoomBy(1);
					UpdateZoomLabel();
					return;
				}
				if (key == '-' || key == '_') {
					fRoll->ZoomBy(-1);
					UpdateZoomLabel();
					return;
				}
				if (key == B_LEFT_ARROW) {
					fRoll->NudgeSelected(-fRoll->SnapStep(), 0);
					return;
				}
				if (key == B_RIGHT_ARROW) {
					fRoll->NudgeSelected(fRoll->SnapStep(), 0);
					return;
				}
				if (key == B_UP_ARROW) {
					fRoll->NudgeSelected(0, 1);
					return;
				}
				if (key == B_DOWN_ARROW) {
					fRoll->NudgeSelected(0, -1);
					return;
				}
				if (key == B_DELETE || key == B_BACKSPACE) {
					fRoll->DeleteSelected();
					return;
				}
			}
		}
		BWindow::DispatchMessage(message, handler);
	}

private:
	static BRect editor_frame(BRect over)
	{
		// Sit below the transport so play stays visible while the roll is up.
		BRect frame = center_frame(over, 760, 520);
		frame.OffsetBy(0, 48.f);
		if (frame.bottom > 748.f)
			frame.OffsetBy(0, 748.f - frame.bottom);
		if (frame.top < 24.f)
			frame.OffsetBy(0, 24.f - frame.top);
		return frame;
	}

	void UpdateZoomLabel()
	{
		if (fZoomLabel == NULL || fRoll == NULL)
			return;
		char text[32];
		fRoll->ZoomText(text, sizeof(text));
		fZoomLabel->SetText(text);
	}

	void Layout(float width, float height)
	{
		const float buttonH = 28.f;
		if (fZoomOut != NULL)
			fZoomOut->MoveTo(8.f, height - 8.f - buttonH);
		if (fZoomIn != NULL)
			fZoomIn->MoveTo(48.f, height - 8.f - buttonH);
		if (fZoomLabel != NULL) {
			fZoomLabel->MoveTo(92.f, height - 8.f - buttonH + 4.f);
			fZoomLabel->ResizeTo(96.f, 20.f);
		}
		if (fClose != NULL) {
			fClose->MoveTo(width - 8.f - 104.f, height - 8.f - buttonH);
			fClose->ResizeTo(104.f, buttonH);
		}
		if (fRoll != NULL) {
			float rollW = width - 16.f;
			float rollH = height - buttonH - 24.f;
			if (rollW < 80.f)
				rollW = 80.f;
			if (rollH < 40.f)
				rollH = 40.f;
			fRoll->MoveTo(8, 8);
			fRoll->ResizeTo(rollW, rollH);
		}
	}

	RollView*		fRoll;
	BButton*		fZoomOut;
	BButton*		fZoomIn;
	BStringView*	fZoomLabel;
	BButton*		fClose;
};


BWindow*
show_options(BMessenger target, BRect over)
{
	BWindow* window = new OptionsWindow(over, target);
	window->Show();
	return window;
}


BWindow*
show_song_setup(BMessenger target, BRect over, const Song& song)
{
	BWindow* window = new SongSetupWindow(over, target, song);
	window->Show();
	return window;
}


BWindow*
show_midi_editor(BMessenger target, BRect over, const Song& song, int track,
	float beatWidth, float viewBeat, float playhead)
{
	if (track < 0 || track >= (int)song.tracks.size())
		return NULL;
	std::vector<MidiNote> notes;
	int per = song.beatsPerBar > 0 ? song.beatsPerBar : 4;
	float field = song.SongBeats();
	for (size_t i = 0; i < song.notes.size(); i++) {
		if (song.notes[i].track != track)
			continue;
		notes.push_back(song.notes[i]);
		float end = song.notes[i].startBeat + song.notes[i].lengthBeats;
		if (end > field)
			field = end;
	}
	float bars = ceilf(field / (float)per);
	if (bars < 1.f)
		bars = 1.f;
	field = bars * (float)per;
	if (beatWidth < 4.f)
		beatWidth = 16.f;
	if (viewBeat < 0.f)
		viewBeat = 0.f;
	fprintf(stderr,
		"ui: midi field %.0f beats %.0f bpm %d/%d view %.1f width %.1f\n",
		field, song.bpm, per, song.beatUnit > 0 ? song.beatUnit : 4,
		viewBeat, beatWidth);

	BString title(song.tracks[track].name);
	title << " - MIDI";
	RollView* roll = new RollView(BRect(8, 8, 744, 460), target, track,
		song.tracks[track].color, per, field, song.bpm, beatWidth, viewBeat,
		playhead, notes);
	BWindow* window = new MidiWindow(over, target, title.String(), roll);
	window->Show();
	return window;
}


enum {
	kMatrixPick = 'mxpk'
};


class ConnectionWindow : public PanelWindow {
public:
	ConnectionWindow(BRect frame, BMessenger target)
		:
		PanelWindow(frame, "Audio Connections", kDialogFlags),
		fTarget(target)
	{
		int tracks = engine_track_count();
		float y = 8;
		int rows = 0;
		for (int i = 0; i < tracks && rows < 16; i++) {
			EngineTrack info;
			if (!engine_track(i, &info) || info.midi || info.channels < 1)
				continue;
			int channels = info.channels > 2 ? 2 : info.channels;
			for (int ch = 0; ch < channels && rows < 16; ch++) {
				EngineEnd ends[32];
				int count = engine_input_choices(info.name, ch, ends, 32);
				BMenu* menu = new BMenu("Input");
				menu->SetRadioMode(true);
				menu->SetLabelFromMarked(true);
				const char* shown = "Off";
				for (int end = 0; end < count; end++) {
					BMessage* message = new BMessage(kMatrixPick);
					message->AddString("name", info.name);
					message->AddInt32("channel", ch);
					message->AddString("port", ends[end].id);
					BMenuItem* item = new BMenuItem(ends[end].label[0] != '\0'
						? ends[end].label : "Off", message);
					item->SetTarget(this);
					if (ends[end].current) {
						item->SetMarked(true);
						shown = item->Label();
					}
					menu->AddItem(item);
				}
				char label[128];
				snprintf(label, sizeof(label), "%.96s %d", info.name, ch + 1);
				AddChild(new BMenuField(BRect(8, y, frame.Width() - 8, y + 22),
					NULL, label, menu));
				fprintf(stderr, "engine: matrix %s %d %s\n", info.name, ch + 1,
					shown);
				y += 28;
				rows++;
			}
		}
		if (rows == 0)
			AddChild(new BStringView(BRect(8, 8, 320, 28), NULL, "No audio inputs"));
		if (y < 36)
			y = 36;
		ResizeTo(frame.Width(), y + 12);
		fprintf(stderr, "engine: matrix open\n");
	}

	bool QuitRequested()
	{
		fprintf(stderr, "engine: matrix close\n");
		BMessage gone(kMsgDialogClosed);
		gone.AddPointer("window", this);
		fTarget.SendMessage(&gone);
		return true;
	}

	void MessageReceived(BMessage* message)
	{
		if (message->what != kMatrixPick) {
			BWindow::MessageReceived(message);
			return;
		}
		const char* name = message->FindString("name");
		const char* port = message->FindString("port");
		int32 channel = 0;
		message->FindInt32("channel", &channel);
		if (port == NULL || port[0] == '\0')
			port = "Off";
		engine_set_input(name, (int)channel, port);
		fprintf(stderr, "engine: matrix set %s %d %s\n",
			name != NULL ? name : "", (int)channel + 1, port);
	}

private:
	BMessenger	fTarget;
};


BWindow*
show_connection_matrix(BMessenger target, BRect over)
{
	BWindow* window = new ConnectionWindow(center_frame(over, 460, 280), target);
	window->Show();
	return window;
}
