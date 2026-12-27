#include "KnobWindow.h"

#include <ScrollBar.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <View.h>

#include <algorithm>
#include <cmath>

#include "Ui.h"

static const float kWidth = 480;
static const float kHeaderHeight = 64;
static const float kRow = 40;
static const float kMostHeight = 520;
// From here on there is a box to find a setting by its name.
static const size_t kManyKnobs = 17;
static const uint32 kMsgFind = 'find';

static const rgb_color kBack = { 18, 20, 26, 255 };
static const rgb_color kText = { 232, 234, 238, 255 };
static const rgb_color kDim = { 168, 176, 184, 255 };
static const rgb_color kGroove = { 42, 46, 56, 255 };

class KnobHeader : public BView {
public:
	KnobHeader(BRect frame, const char* name, const char* detail,
		rgb_color color)
		:
		BView(frame, "header", B_FOLLOW_LEFT_RIGHT | B_FOLLOW_TOP, B_WILL_DRAW),
		fName(name),
		fDetail(detail)
	{
		SetViewColor(color);
		SetLowColor(color);
	}

	virtual void Draw(BRect)
	{
		float room = Bounds().Width() - 32;
		// The box to find a setting is at the right.
		if (CountChildren() > 0)
			room = ChildAt(0)->Frame().left - 28;
		SetHighColor(kText);
		SetFontSize(16);
		BString name(fName);
		TruncateString(&name, B_TRUNCATE_END, room);
		DrawString(name.String(), BPoint(16, 28));
		SetHighColor(kDim);
		SetFontSize(12);
		BString detail(fDetail);
		TruncateString(&detail, B_TRUNCATE_END, room);
		DrawString(detail.String(), BPoint(16, 50));
	}

	void SetDetail(const char* detail)
	{
		if (fDetail == detail)
			return;
		fDetail = detail;
		Invalidate();
	}

private:
	BString	fName;
	BString	fDetail;
};

class KnobView : public BView {
public:
	KnobView(BRect frame, rgb_color fill, const std::vector<EngineKnob>& knobs)
		:
		BView(frame, "knobs", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
		fFill(tint_color(fill, B_LIGHTEN_1_TINT)),
		fList(knobs),
		fDrag(-1)
	{
		Choose();
		SetViewColor(kBack);
		SetLowColor(kBack);
	}

	virtual void AttachedToWindow() { FixScrollBar(); }
	virtual void FrameResized(float, float)
	{
		FixScrollBar();
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		if (fShown.empty()) {
			SetHighColor(kDim);
			SetFontSize(12);
			DrawString(fList.empty() ? "This plug-in has no settings."
				: "No setting has this in its name.", BPoint(16, 28));
			return;
		}
		int first = (int)(update.top / kRow);
		int last = (int)(update.bottom / kRow);
		for (int i = first < 0 ? 0 : first; i <= last && i < (int)fShown.size();
			i++)
			DrawRow(i);
	}

	virtual void MouseDown(BPoint where)
	{
		int row = (int)floorf(where.y / kRow);
		if (row < 0 || row >= (int)fShown.size())
			return;
		int index = fShown[(size_t)row];
		int32 clicks = 1;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("clicks", &clicks);
		EngineKnob& knob = fList[(size_t)index];
		if (knob.toggle) {
			Turn(index, knob.norm > 0.5f ? 0.f : 1.f);
			return;
		}
		if (clicks > 1) {
			Turn(index, knob.normal);
			return;
		}
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = index;
		Turn(index, NormAt(where.x));
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		if (fDrag >= 0)
			Turn(fDrag, NormAt(where.x));
	}

	virtual void MouseUp(BPoint) { fDrag = -1; }

	void TakeTurned(std::map<int, float>& turned)
	{
		turned.clear();
		turned.swap(fTurned);
	}

	void Follow(const std::vector<EngineKnob>& knobs)
	{
		if (knobs.size() != fList.size()) {
			fList = knobs;
			fDrag = -1;
			fTurned.clear();
			Choose();
			FixScrollBar();
			Invalidate();
			return;
		}
		for (size_t i = 0; i < knobs.size(); i++) {
			// Turned since the engine was asked. The next round has it.
			if (fTurned.find((int)i) != fTurned.end())
				continue;
			EngineKnob next = knobs[i];
			if ((int)i == fDrag)
				next.norm = fList[i].norm;
			// The default comes along when the plug-in lands on a track.
			bool same = next.id == fList[i].id && next.toggle == fList[i].toggle
				&& next.normal == fList[i].normal && fabsf(next.norm - fList[i].norm) < 0.0005f
				&& next.text == fList[i].text && next.label == fList[i].label;
			if (same)
				continue;
			fList[i] = next;
			InvalidateKnob((int)i);
		}
	}

	void Seen(std::vector<int>& which) const
	{
		which.clear();
		BRect bounds = Bounds();
		for (int row = (int)(bounds.top / kRow); row * kRow <= bounds.bottom
				&& row < (int)fShown.size(); row++) {
			if (row >= 0)
				which.push_back(fShown[(size_t)row]);
		}
	}

	void Find(const char* text)
	{
		fFind = text;
		fDrag = -1;
		Choose();
		FixScrollBar();
		ScrollTo(0, 0);
		Invalidate();
	}

private:
	// Every word has to be in the name, in any order.
	void Choose()
	{
		fShown.clear();
		for (size_t i = 0; i < fList.size(); i++) {
			BString label(fList[i].label.c_str());
			bool good = true;
			int32 at = 0;
			while (good && at < fFind.Length()) {
				int32 end = fFind.FindFirst(' ', at);
				if (end < 0)
					end = fFind.Length();
				BString word;
				fFind.CopyInto(word, at, end - at);
				if (word.Length() > 0)
					good = label.IFindFirst(word) >= 0;
				at = end + 1;
			}
			if (good)
				fShown.push_back((int)i);
		}
	}

	BRect RowRect(int row) const
	{
		return BRect(0, row * kRow, Bounds().Width(), (row + 1) * kRow - 1);
	}

	void InvalidateKnob(int index)
	{
		std::vector<int>::const_iterator at
			= std::lower_bound(fShown.begin(), fShown.end(), index);
		if (at != fShown.end() && *at == index)
			Invalidate(RowRect((int)(at - fShown.begin())));
	}

	BRect Groove(int row) const
	{
		float top = row * kRow + 22;
		return BRect(16, top, Bounds().Width() - 16, top + 10);
	}

	float NormAt(float x) const
	{
		BRect groove = Groove(0);
		return ui_clampf((x - groove.left) / groove.Width(), 0, 1);
	}

	void Turn(int index, float norm)
	{
		EngineKnob& knob = fList[(size_t)index];
		if (norm == knob.norm)
			return;
		knob.norm = norm;
		fTurned[index] = norm;
		InvalidateKnob(index);
	}

	void DrawRow(int row)
	{
		const EngineKnob& knob = fList[(size_t)fShown[(size_t)row]];
		BRect groove = Groove(row);
		SetFontSize(12);
		float shown = StringWidth(knob.text.c_str());
		SetHighColor(kDim);
		DrawString(knob.text.c_str(),
			BPoint(groove.right - shown, groove.top - 6));
		BString label(knob.label.c_str());
		TruncateString(&label, B_TRUNCATE_END, groove.Width() - shown - 12);
		SetHighColor(kText);
		DrawString(label.String(), BPoint(groove.left, groove.top - 6));
		if (knob.toggle) {
			BRect box(groove.left, groove.top, groove.left + 28, groove.bottom);
			bool on = knob.norm > 0.5f;
			SetHighColor(on ? fFill : kGroove);
			FillRect(box);
			SetHighColor(kText);
			FillRect(on ? BRect(box.right - 10, box.top - 2, box.right,
					box.bottom + 2)
				: BRect(box.left, box.top - 2, box.left + 10, box.bottom + 2));
			return;
		}
		SetHighColor(kGroove);
		FillRect(groove);
		float x = groove.left + floorf(knob.norm * groove.Width());
		SetHighColor(fFill);
		FillRect(BRect(groove.left, groove.top, x, groove.bottom));
		SetHighColor(kText);
		FillRect(BRect(x - 3, groove.top - 2, x + 3, groove.bottom + 2));
	}

	void FixScrollBar()
	{
		BScrollBar* bar = ScrollBar(B_VERTICAL);
		if (bar == NULL)
			return;
		float all = fShown.size() * kRow;
		float seen = Bounds().Height() + 1;
		bar->SetRange(0, all > seen ? all - seen : 0);
		bar->SetProportion(all > seen ? seen / all : 1);
		bar->SetSteps(kRow, seen > kRow * 2 ? seen - kRow : kRow);
	}

	rgb_color				fFill;
	std::vector<EngineKnob>	fList;
	std::vector<int>		fShown;		// entries of fList, in order
	BString					fFind;
	std::map<int, float>	fTurned;
	int						fDrag;
};

static BRect
window_frame(BPoint leftTop, size_t count)
{
	float rows = (count > 0 ? count : 1) * kRow + 8;
	if (rows > kMostHeight - kHeaderHeight)
		rows = kMostHeight - kHeaderHeight;
	return BRect(leftTop.x, leftTop.y, leftTop.x + kWidth - 1,
		leftTop.y + kHeaderHeight + rows - 1);
}

KnobWindow::KnobWindow(BPoint leftTop, const char* title, const char* name,
	const char* detail, rgb_color header, const std::vector<EngineKnob>& knobs)
	:
	BWindow(window_frame(leftTop, knobs.size()), title, B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fFind(NULL),
	fClosing(false)
{
	BRect frame = Bounds();
	frame.bottom = kHeaderHeight - 1;
	fHeader = new KnobHeader(frame, name, detail, header);
	if (knobs.size() >= kManyKnobs) {
		BRect box(frame.right - 176, 18, frame.right - 16, 42);
		fFind = new BTextControl(box, "find", "Find:", "", NULL,
			B_FOLLOW_RIGHT | B_FOLLOW_TOP);
		fFind->SetDivider(fFind->StringWidth("Find:") + 8);
		fFind->SetViewColor(header);
		fFind->SetLowColor(header);
		fFind->SetHighColor(kText);
		fFind->SetModificationMessage(new BMessage(kMsgFind));
		fHeader->AddChild(fFind);
	}
	AddChild(fHeader);
	if (fFind != NULL)
		fFind->SetTarget(this);
	frame = Bounds();
	frame.top = kHeaderHeight;
	frame.right -= B_V_SCROLL_BAR_WIDTH;
	fKnobs = new KnobView(frame, header, knobs);
	AddChild(new BScrollView("scroll", fKnobs, B_FOLLOW_ALL, 0, false, true,
		B_NO_BORDER));
	SetSizeLimits(400, 1200, kHeaderHeight + kRow * 2, 2000);
}

// The timer in plugin_editors_pump() takes the window away.
bool
KnobWindow::QuitRequested()
{
	fClosing = true;
	return false;
}

void
KnobWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgFind && fFind != NULL)
		fKnobs->Find(fFind->Text());
	else
		BWindow::MessageReceived(message);
}

void
KnobWindow::Seen(std::vector<int>& which) const
{
	fKnobs->Seen(which);
}

void
KnobWindow::TakeTurned(std::map<int, float>& turned)
{
	fKnobs->TakeTurned(turned);
}

void
KnobWindow::Follow(const std::vector<EngineKnob>& knobs)
{
	fKnobs->Follow(knobs);
}

void
KnobWindow::SetDetail(const char* detail)
{
	static_cast<KnobHeader*>(fHeader)->SetDetail(detail);
}
