// The window of the four reverbs, drawn with the Interface Kit after the original.
//
// Everything has a fixed place in a picture that grows as a whole, as in the
// original, so it has no layout and its own colors instead of those of the system.

#include "ReverbView.h"

#include "Graph.h"

#include "Artwork.hpp"

#include <Bitmap.h>
#include <Font.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const float kLeast = 0.6;
static const float kMost = 2.5;
// The picture of the dragonfly and the name, at the left top of upstream's
// background.
static const float kTitleHeight = 114;
static const float kHelpRadius = 10;
// Around the graph, for its numbers.
static const float kGraphLeft = 50;
static const float kGraphRight = 15;
static const float kGraphTop = 10;
static const float kGraphBottom = 20;

static const rgb_color kGround = { 61, 61, 61, 255 };
static const rgb_color kPanel = { 80, 80, 80, 255 };
static const rgb_color kWhite = { 240, 243, 248, 255 };
static const rgb_color kGrey = { 176, 176, 176, 255 };
static const rgb_color kBlack = { 0, 0, 0, 255 };

static const int kControlCount = sizeof(kControls) / sizeof(kControls[0]);
static const int kListCount = sizeof(kLists) / sizeof(kLists[0]);
// What the Tab key goes through: the controls, the lists, the question mark.
static const int kHelp = kControlCount + kListCount;
static const int kStopCount = kHelp + 1;

static const uint32 kMsgTick = 'tick';
// Microseconds: between two looks at the settings, and for the graph in each.
static const bigtime_t kTick = 40000;
static const bigtime_t kGraphTime = 10000;

static rgb_color
Rgb(const Color& color)
{
	return { color.red, color.green, color.blue, 255 };
}

// Presets leave the levels alone.
static bool
IsLevel(int id)
{
	for (const Control& control : kControls)
		if (control.kind == kBar && control.id == id)
			return true;
	return false;
}

int
MatchingPreset(Vst::EditController* controller)
{
	for (int preset = 0; preset < kPresetCount; preset++) {
		bool same = true;
		for (int i = 0; i < paramCount && same; i++)
			same = IsLevel(i) || fabs(controller->getParamNormalized(i)
				- Normalized(i, PresetValues(preset)[i])) < 1e-5;
		if (same)
			return preset;
	}
	return -1;
}

class PanelView : public BView {
public:
	PanelView(BRect frame, Vst::EditController* controller, int* preset)
		:
		BView(frame, DISTRHO_PLUGIN_NAME, B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fController(controller),
		fPreset(preset)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int i = 0; i < paramCount; i++)
			fShown[i] = fController->getParamNormalized(i);
		if (kPresetCount > 0)
			fBank = std::max(0, *fPreset) / kPerBank;
		MakeTitle();
#if REVERB_HAS_GRAPH
		fGraph.reset(new Graph);
#endif
		MakeBuffer();
		StartGraph();
	}

	~PanelView() override
	{
		delete fTick;
	}

	void AttachedToWindow() override
	{
		BMessage tick(kMsgTick);
		fTick = new BMessageRunner(BMessenger(this), &tick, kTick);
	}

	void DetachedFromWindow() override
	{
		EndDrag();
		delete fTick;
		fTick = NULL;
	}

	void FrameResized(float, float) override { MakeBuffer(); Refresh(); }

	void Draw(BRect update) override
	{
		if (!fBuffer)
			return;
		if ((fStale || fGraphStale) && fBuffer->Lock()) {
			fS = Scale();
			if (fStale)
				Paint(fCanvas);
			else
				PaintGraph(fCanvas);
			fCanvas->Sync();
			fBuffer->Unlock();
			fStale = fGraphStale = false;
		}
		DrawBitmap(fBuffer.get(), update, update);
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what == kMsgTick) {
			Tick();
			return;
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED) {
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			float delta = 0;
			int which = ControlAt(Place(where));
			if (which >= 0 && fDrag < 0
				&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
				&& delta != 0) {
				const int id = kControls[which].id;
				Set(id, fShown[id] - (delta > 0 ? Step() : -Step()));
			}
			return;
		}
		BView::MessageReceived(message);
	}

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		Refresh();
	}

	void KeyDown(const char* bytes, int32 count) override
	{
		int way = 0;
		switch (bytes[0]) {
			case B_TAB:
				fChosen = (fChosen + (Fine() ? kStopCount - 1 : 1)) % kStopCount;
				Refresh();
				return;
			case B_SPACE:
			case B_ENTER:
				if (fChosen == kHelp)
					ToggleHelp();
				return;
			case B_UP_ARROW:
				way = 1;
				break;
			case B_DOWN_ARROW:
				way = -1;
				break;
			case B_RIGHT_ARROW:
				way = 1;
				break;
			case B_LEFT_ARROW:
				way = -1;
				break;
			default:
				BView::KeyDown(bytes, count);
				return;
		}
		if (fChosen < kControlCount) {
			const int id = kControls[fChosen].id;
			Set(id, fShown[id] + way * Step());
		} else if (fChosen < kHelp) {
			// Down is the next line, and so is right.
			const bool next = bytes[0] == B_DOWN_ARROW
				|| bytes[0] == B_RIGHT_ARROW;
			const List& list = kLists[fChosen - kControlCount];
			const int row = ChosenRow(list) + (next ? 1 : -1);
			if (row >= 0 && row < list.count)
				Choose(list, row);
		}
	}

	void MouseDown(BPoint where) override
	{
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		int32 clicks = 1;
		if (Window()->CurrentMessage() != NULL) {
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
			Window()->CurrentMessage()->FindInt32("clicks", &clicks);
		}
		if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0 || fDrag >= 0)
			return;
		if (!IsFocus())
			MakeFocus(true);

		const BPoint at = Place(where);
		if (Distance(at, BPoint(kHelpX, kHelpY)) <= kHelpRadius + 4) {
			fChosen = kHelp;
			ToggleHelp();
			return;
		}
		const int which = ControlAt(at);
		if (which >= 0) {
			StartDrag(which, where, clicks);
			return;
		}
		if (fHelp && !REVERB_HAS_GRAPH)
			return;
		for (int i = 0; i < kListCount; i++) {
			const int row = RowAt(kLists[i], at);
			if (row < 0)
				continue;
			fChosen = kControlCount + i;
			Choose(kLists[i], row);
			Refresh();
			return;
		}
	}

	void MouseMoved(BPoint where, uint32, const BMessage*) override
	{
		if (fDrag < 0)
			return;
		// Up is more. A knob goes from end to end in 200 dots, a bar in its
		// length, and with Shift both need ten times that.
		const bool bar = kControls[fChosen].kind == kBar;
		const double part = (fDragAt - where.y)
			/ ((bar ? kBarHeight : 200) * Scale());
		fDragAt = where.y;
		fDragValue = std::clamp(fDragValue + part * (Fine() ? 0.1 : 1.0),
			0.0, 1.0);
		if (fDragValue != fShown[fDrag])
			Perform(fDrag, fDragValue);
	}

	void MouseUp(BPoint) override { EndDrag(); }

private:
	float Scale() const { return (Bounds().Width() + 1) / kWidth; }
	BPoint Place(BPoint where) const
	{
		return BPoint(where.x / Scale(), where.y / Scale());
	}
	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }
	static double Step() { return Fine() ? 0.002 : 0.02; }
	static float Distance(BPoint a, BPoint b)
	{
		return hypotf(a.x - b.x, a.y - b.y);
	}

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void Tick()
	{
		// The host or another window may have turned something.
		bool changed = false;
		bool wet = false;
		for (int i = 0; i < paramCount; i++) {
			const double now = fController->getParamNormalized(i);
			if (now == fShown[i])
				continue;
			fShown[i] = now;
			changed = true;
			wet |= i != paramDry;
		}
		if (wet)
			StartGraph();
		if (changed)
			Refresh();
		if (fGraph && !fHelp && fGraph->Work(kGraphTime)) {
			fGraphStale = true;
			fS = Scale();
			Invalidate(Grown(kGraph));
		}
	}

	void StartGraph()
	{
		if (!fGraph)
			return;
		float values[paramCount];
		for (int i = 0; i < paramCount; i++)
			values[i] = Plain(i, fShown[i]);
		fGraph->SetValues(values);
	}

	void ToggleHelp()
	{
		fHelp = !fHelp;
		Refresh();
	}

	static int ControlAt(BPoint at)
	{
		for (int i = 0; i < kControlCount; i++) {
			const Control& control = kControls[i];
			if (control.kind == kBar) {
				if (at.x >= control.x && at.x <= control.x + kBarWidth
					&& at.y >= control.y && at.y <= control.y + kBarHeight)
					return i;
			} else if (Distance(at, BPoint(control.x, control.y))
				<= kKnobRadius + 6)
				return i;
		}
		return -1;
	}

	void StartDrag(int which, BPoint where, int32 clicks)
	{
		const Control& control = kControls[which];
		const int id = control.id;
		fChosen = which;
		if (clicks == 2) {
			// Back to what the preset says.
			const float* normal = *fPreset >= 0 && !IsLevel(id)
				? PresetValues(*fPreset) : NormalValues();
			Set(id, Normalized(id, normal[id]));
			Refresh();
			return;
		}
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = id;
		fDragAt = where.y;
		fDragValue = fShown[id];
		fController->beginEdit(id);
		if (control.kind == kBar && !Fine()) {
			fDragValue = std::clamp((control.y + kBarHeight - Place(where).y)
				/ kBarHeight, 0.0f, 1.0f);
			Perform(id, fDragValue);
		}
		Refresh();
	}

	void EndDrag()
	{
		if (fDrag >= 0)
			fController->endEdit(fDrag);
		fDrag = -1;
	}

	void Perform(int id, double value)
	{
		fController->setParamNormalized(id, value);
		fController->performEdit(id, value);
		fShown[id] = value;
		if (id != paramDry)
			StartGraph();
		Refresh();
	}

	void Set(int id, double value)
	{
		value = std::clamp(value, 0.0, 1.0);
		if (value == fShown[id])
			return;
		fController->beginEdit(id);
		Perform(id, value);
		fController->endEdit(id);
	}

	// The lists.

	static float RowsHigh(const List& list)
	{
		return kRowHeight * ((list.count + list.columns - 1) / list.columns);
	}

	static BRect RowBox(const List& list, int row)
	{
		const int high = (list.count + list.columns - 1) / list.columns;
		const float x = list.x + (row / high) * (list.width + 5);
		const float y = list.y + (row % high) * kRowHeight;
		return BRect(x, y, x + list.width, y + kRowHeight);
	}

	static int RowAt(const List& list, BPoint at)
	{
		for (int row = 0; row < list.count; row++)
			if (RowBox(list, row).Contains(at))
				return row;
		return -1;
	}

	// -1 when the settings are from no preset.
	int ChosenRow(const List& list) const
	{
		switch (list.kind) {
			case kBankList:
				return fBank;
			case kPresetList:
				return *fPreset >= 0 && *fPreset / kPerBank == fBank
					? *fPreset % kPerBank : -1;
			case kSettingList:
				return (int)Plain(list.id, fShown[list.id]);
		}
		return -1;
	}

	const char* RowName(const List& list, int row) const
	{
		switch (list.kind) {
			case kBankList:
				return BankName(row);
			case kPresetList:
				return PresetName(fBank * kPerBank + row);
			case kSettingList:
				return ChoiceName(list.id, row);
		}
		return "";
	}

	void Choose(const List& list, int row)
	{
		if (list.kind == kSettingList)
			Set(list.id, Normalized(list.id, row));
		else if (list.kind == kPresetList)
			TakePreset(fBank * kPerBank + row);
		else {
			// As in the original, a group starts to work at once.
			const int same = *fPreset >= 0 ? *fPreset % kPerBank : 0;
			TakePreset(row * kPerBank + same);
		}
	}

	void TakePreset(int preset)
	{
		*fPreset = preset;
		fBank = preset / kPerBank;
		fController->startGroupEdit();
		for (int i = 0; i < paramCount; i++)
			if (!IsLevel(i))
				Set(i, Normalized(i, PresetValues(preset)[i]));
		fController->finishGroupEdit();
		Refresh();
	}

	// The drawing.

	void MakeTitle()
	{
		const int width = (int)kTitleWidth;
		const int height = (int)kTitleHeight;
		fTitle.reset(new BBitmap(BRect(0, 0, width - 1, height - 1), B_RGB32));
		if (fTitle->InitCheck() != B_OK) {
			fTitle.reset();
			return;
		}
		// Both are blue, green, red and one more.
		for (int y = 0; y < height; y++)
			std::memcpy((uint8*)fTitle->Bits() + y * fTitle->BytesPerRow(),
				Artwork::backgroundData + y * Artwork::backgroundWidth * 4,
				width * 4);
	}

	void MakeBuffer()
	{
		fStale = true;
		fCanvas = new BView(Bounds(), "canvas", B_FOLLOW_NONE, B_WILL_DRAW);
		fBuffer.reset(new BBitmap(Bounds(), B_RGB32, true));
		if (fBuffer->InitCheck() != B_OK) {
			delete fCanvas;
			fCanvas = NULL;
			fBuffer.reset();
			return;
		}
		fBuffer->AddChild(fCanvas);
		if (!fGraph)
			return;
		fS = Scale();
		const BRect place = GraphPlace();
		fGraph->SetSize(place.IntegerWidth() + 1, place.IntegerHeight() + 1);
		fPicture.reset(new BBitmap(place.OffsetToCopy(0, 0), B_RGB32));
		if (fPicture->InitCheck() != B_OK)
			fPicture.reset();
	}

	// The rest works in places for the plain size.
	BPoint At(float x, float y) const { return BPoint(x * fS, y * fS); }
	BRect Grown(const Box& box) const
	{
		return Grown(BRect(box.left, box.top, box.right, box.bottom));
	}
	BRect Grown(BRect box) const
	{
		return BRect(roundf(box.left * fS), roundf(box.top * fS),
			roundf(box.right * fS), roundf(box.bottom * fS));
	}
	BRect GraphPlace() const
	{
		return Grown(BRect(kGraph.left + kGraphLeft, kGraph.top + kGraphTop,
			kGraph.right - kGraphRight, kGraph.bottom - kGraphBottom));
	}
	// Lines that run straight look best a whole number of dots wide.
	float Line(float width) const { return std::max(1.0f, roundf(width * fS)); }

	// Smaller when it does not fit in the width.
	void Text(BView* view, const char* text, float x, float y, float size,
		rgb_color color, alignment side = B_ALIGN_CENTER, float width = 1000)
	{
		BFont font(be_plain_font);
		font.SetSize(size * fS);
		const float need = font.StringWidth(text);
		if (need > width * fS)
			font.SetSize(size * fS * width * fS / need);
		view->SetFont(&font);
		view->SetHighColor(color);
		const float wide = view->StringWidth(text);
		BPoint at = At(x, y);
		if (side == B_ALIGN_CENTER)
			at.x -= wide / 2;
		else if (side == B_ALIGN_RIGHT)
			at.x -= wide;
		view->DrawString(text, BPoint(roundf(at.x), roundf(at.y)));
	}

	void Paint(BView* view)
	{
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(kGround);
		view->FillRect(view->Bounds());
		if (fTitle)
			view->DrawBitmap(fTitle.get(), fTitle->Bounds(),
				Grown(BRect(0, 0, kTitleWidth, kTitleHeight)),
				B_FILTER_BITMAP_BILINEAR);

		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		for (const Box& panel : kPanels) {
			const BRect box = Grown(panel);
			view->SetHighColor(kPanel);
			view->FillRoundRect(box, 9 * fS, 9 * fS);
			view->SetPenSize(Line(1.5));
			view->SetHighColor(Rgb(kEdge));
			view->StrokeRoundRect(box, 9 * fS, 9 * fS);
		}
		for (int i = 0; i < kControlCount; i++) {
			if (kControls[i].kind == kBar)
				Bar(view, i);
			else
				Knob(view, i);
		}
		const bool covered = fHelp && !REVERB_HAS_GRAPH;
#ifdef REVERB_HEADINGS
		for (const Heading& heading : kHeadings)
			if (!covered)
				Text(view, heading.text, heading.x, heading.y, 14, kWhite);
#endif
		for (int i = 0; i < kListCount && !covered; i++)
			PaintList(view, i);
		PaintGraph(view);
	}

	void Bar(BView* view, int which)
	{
		const Control& control = kControls[which];
		const float middle = control.x + kBarWidth / 2;
		char first[32];
		snprintf(first, sizeof(first), "%s", control.label);
		char* second = strchr(first, '\n');
		if (second != NULL)
			*second++ = '\0';
		Text(view, first, middle, 134, 13, kWhite, B_ALIGN_CENTER, 39);
		if (second != NULL)
			Text(view, second, middle, 149, 13, kWhite, B_ALIGN_CENTER, 39);

		const BRect box = Grown(BRect(control.x, control.y,
			control.x + kBarWidth - 1, control.y + kBarHeight));
		view->SetHighColor(kBlack);
		view->FillRect(box);
		BRect full = box;
		full.top = roundf(box.bottom - box.Height() * fShown[control.id]);
		view->SetHighColor(Rgb(kAccent));
		if (fShown[control.id] > 0)
			view->FillRect(full);
		view->SetPenSize(Line(Marked(which) ? 3 : 1.5));
		view->SetHighColor(kWhite);
		view->StrokeRect(box);
		Value(view, control, middle, 335, 39);
	}

	void Knob(BView* view, int which)
	{
		const Control& control = kControls[which];
		const float turn = 145 * M_PI / 180;
		const BPoint middle = At(control.x, control.y);
		view->SetHighColor(Rgb(kAccent));
		view->FillEllipse(middle, 23 * fS, 23 * fS);
		view->SetHighColor(kWhite);
		view->SetPenSize(3 * fS);
		view->StrokeEllipse(middle, 23.5 * fS, 23.5 * fS);
		if (Marked(which)) {
			view->SetPenSize(1.5 * fS);
			view->StrokeEllipse(middle, 28 * fS, 28 * fS);
		}
		// Where it begins and ends.
		for (int side = -1; side <= 1; side += 2)
			view->FillEllipse(At(control.x + side * 15, control.y + 27),
				2.2 * fS, 2.2 * fS);
		const float angle = -turn + 2 * turn * fShown[control.id];
		view->SetPenSize(3.5 * fS);
		view->StrokeLine(
			At(control.x + sinf(angle) * 12, control.y - cosf(angle) * 12),
			At(control.x + sinf(angle) * 22, control.y - cosf(angle) * 22));
		Text(view, control.label, control.x, control.y - 32, 13, kWhite,
			B_ALIGN_CENTER, 72);
		Value(view, control, control.x, control.y + 43, 72);
	}

	void Value(BView* view, const Control& control, float x, float y, float width)
	{
		char text[32];
		snprintf(text, sizeof(text), control.format,
			Plain(control.id, fShown[control.id]));
		Text(view, text, x, y, 12, kWhite, B_ALIGN_CENTER, width);
	}

	// Whether the keyboard works on it.
	bool Marked(int stop) const { return IsFocus() && fChosen == stop; }

	void PaintList(BView* view, int which)
	{
		const List& list = kLists[which];
		const int chosen = ChosenRow(list);
		for (int row = 0; row < list.count; row++) {
			const BRect box = RowBox(list, row);
			const bool on = row == chosen;
			if (list.kind == kBankList) {
				const BRect tab = Grown(box.InsetByCopy(1, 1));
				view->SetHighColor(on ? Rgb(kAccent) : kPanel);
				view->FillRoundRect(tab, 8 * fS, 8 * fS);
				view->SetHighColor(Rgb(kEdge));
				view->SetPenSize(Line(1));
				view->StrokeRoundRect(tab, 8 * fS, 8 * fS);
			} else if (on) {
				view->SetHighColor(Rgb(kAccent));
				view->FillRoundRect(Grown(box.InsetByCopy(1, 1)), 4 * fS, 4 * fS);
			}
			Text(view, RowName(list, row), box.left + 9, box.bottom - 6, 13,
				on ? kWhite : kGrey, B_ALIGN_LEFT, list.width - 14);
		}
		if (Marked(kControlCount + which)) {
			const float right = list.x + list.columns * (list.width + 5) - 5;
			view->SetHighColor(kWhite);
			view->SetPenSize(Line(1.5));
			view->StrokeRoundRect(Grown(BRect(list.x, list.y, right,
				list.y + RowsHigh(list))), 5 * fS, 5 * fS);
		}
	}

	void PaintGraph(BView* view)
	{
		const bool room = REVERB_HAS_GRAPH || fHelp;
		if (room) {
			view->SetHighColor(kPanel);
			view->FillRect(Grown(kGraph).InsetByCopy(5 * fS, 2 * fS));
		}
		if (fHelp)
			Credits(view);
		else if (fGraph)
			Decay(view);

		const BPoint help = At(kHelpX, kHelpY);
		view->SetHighColor(Rgb(kEdge));
		view->SetPenSize(Line(1.5));
		view->StrokeEllipse(help, (kHelpRadius - 1) * fS, (kHelpRadius - 1) * fS);
		if (Marked(kHelp)) {
			view->SetHighColor(kWhite);
			view->StrokeEllipse(help, (kHelpRadius + 2) * fS,
				(kHelpRadius + 2) * fS);
		}
		Text(view, fHelp ? "×" : "?", kHelpX, kHelpY + 5, 14, kWhite);
	}

	void Decay(BView* view)
	{
		const BRect place = GraphPlace();
		if (fPicture && fPicture->Bounds().IntegerWidth() + 1 == fGraph->Width()) {
			const uint8_t* from = fGraph->Pixels();
			for (int y = 0; y < fGraph->Height(); y++) {
				uint8* to = (uint8*)fPicture->Bits() + y * fPicture->BytesPerRow();
				for (int x = 0; x < fGraph->Width(); x++, to += 4) {
					const uint8 light = 80 + *from++ * 175 / 255;
					to[0] = to[1] = to[2] = light;
					to[3] = 255;
				}
			}
			view->SetDrawingMode(B_OP_COPY);
			view->DrawBitmap(fPicture.get(), place.LeftTop());
			view->SetDrawingMode(B_OP_ALPHA);
		}

		static const struct { float at; const char* name; } kPitches[] = {
			{ 125, "125 Hz" }, { 250, "250 Hz" }, { 500, "500 Hz" },
			{ 1000, "1 kHz" }, { 2000, "2 kHz" }, { 4000, "4 kHz" },
			{ 8000, "8 kHz" }, { 16000, "16 kHz" }
		};
		static const struct { float at; const char* name; } kTimes[] = {
			{ 0.5, "½ s" }, { 1, "1 s" }, { 2, "2 s" }, { 4, "4 s" }, { 8, "8 s" }
		};
		const float left = kGraph.left + kGraphLeft;
		const float right = kGraph.right - kGraphRight;
		const float top = kGraph.top + kGraphTop;
		const float bottom = kGraph.bottom - kGraphBottom;
		for (const auto& pitch : kPitches)
			Text(view, pitch.name, left - 7,
				bottom - (bottom - top) * Graph::PlaceOfPitch(pitch.at) + 4, 11,
				kWhite, B_ALIGN_RIGHT);
		for (const auto& time : kTimes)
			Text(view, time.name, left + (right - left)
				* Graph::PlaceOfTime(time.at), bottom + 15, 11, kWhite);
	}

	void Credits(BView* view)
	{
		static const char* const kLines[] = {
			DISTRHO_PLUGIN_NAME, "Version " DRAGONFLY_VERSION,
			"License: GPL 3 or later", "",
			"Michael Willis, Rob van den Berg",
			"James Peters: quality assurance",
			"Chris Share: technical writer",
			"Teru Kamogashira: Freeverb3",
			"Native window for Kanso OS"
		};
		float y = kGraph.top + (REVERB_HAS_GRAPH ? 20 : 45);
		for (const char* line : kLines) {
			Text(view, line, kGraph.left + 10, y, 13, kWhite, B_ALIGN_LEFT,
				kGraph.right - kGraph.left - 20);
			y += 19;
		}
	}

	Vst::EditController*		fController;
	// Where the settings started, or -1. Belongs to the controller.
	int*						fPreset;
	int							fBank = 0;
	std::unique_ptr<BBitmap>	fTitle;
	std::unique_ptr<BBitmap>	fPicture;
	std::unique_ptr<BBitmap>	fBuffer;
	// Belongs to fBuffer.
	BView*						fCanvas = NULL;
	std::unique_ptr<Graph>		fGraph;
	BMessageRunner*				fTick = NULL;
	double						fShown[paramCount];
	int							fDrag = -1;
	float						fDragAt = 0;
	double						fDragValue = 0;
	// The place in the order of the Tab key that the keyboard works on.
	int							fChosen = 0;
	bool						fHelp = false;
	bool						fStale = true;
	bool						fGraphStale = false;
	float						fS = 1;
};

ReverbView::ReverbView(Vst::EditController* controller, int* preset)
	:
	EditorView(controller),
	fView(NULL),
	fPreset(preset)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

ReverbView::~ReverbView()
{
	Close();
}

void
ReverbView::Close()
{
	if (fView == NULL)
		return;
	BLooper* looper = fView->Looper();
	bool locked = looper != NULL && looper->Lock();
	fView->RemoveSelf();
	delete fView;
	fView = NULL;
	if (locked)
		looper->Unlock();
}

tresult PLUGIN_API
ReverbView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
ReverbView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != NULL
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new PanelView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		getController(), fPreset);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
ReverbView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
ReverbView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
ReverbView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	float scale = std::clamp(std::min(size->getWidth() / kWidth,
		size->getHeight() / kHeight), kLeast, kMost);
	size->right = size->left + (int32)lroundf(kWidth * scale);
	size->bottom = size->top + (int32)lroundf(kHeight * scale);
	return kResultTrue;
}

tresult PLUGIN_API
ReverbView::onSize(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	rect = *size;
	checkSizeConstraint(&rect);
	if (fView != NULL && fView->LockLooper()) {
		fView->ResizeTo(rect.getWidth() - 1, rect.getHeight() - 1);
		fView->UnlockLooper();
	}
	return kResultTrue;
}
