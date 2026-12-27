#include "KnobWindow.h"

#include <ScrollBar.h>
#include <ScrollView.h>
#include <View.h>

#include <cmath>

#include "Ui.h"

static const float kWidth = 480;
static const float kHeaderHeight = 64;
static const float kRow = 40;
static const float kMostHeight = 520;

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
		if (fList.empty()) {
			SetHighColor(kDim);
			SetFontSize(12);
			DrawString("This plug-in has no settings.", BPoint(16, 28));
			return;
		}
		int first = (int)(update.top / kRow);
		int last = (int)(update.bottom / kRow);
		for (int i = first < 0 ? 0 : first; i <= last && i < (int)fList.size();
			i++)
			DrawRow(i);
	}

	virtual void MouseDown(BPoint where)
	{
		int index = (int)floorf(where.y / kRow);
		if (index < 0 || index >= (int)fList.size())
			return;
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
			Invalidate(RowRect((int)i));
		}
	}

private:
	BRect RowRect(int index) const
	{
		return BRect(0, index * kRow, Bounds().Width(),
			(index + 1) * kRow - 1);
	}

	BRect Groove(int index) const
	{
		float top = index * kRow + 22;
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
		Invalidate(RowRect(index));
	}

	void DrawRow(int index)
	{
		const EngineKnob& knob = fList[(size_t)index];
		BRect groove = Groove(index);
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
		float all = fList.size() * kRow;
		float seen = Bounds().Height() + 1;
		bar->SetRange(0, all > seen ? all - seen : 0);
		bar->SetProportion(all > seen ? seen / all : 1);
		bar->SetSteps(kRow, seen > kRow * 2 ? seen - kRow : kRow);
	}

	rgb_color				fFill;
	std::vector<EngineKnob>	fList;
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
	fClosing(false)
{
	BRect frame = Bounds();
	frame.bottom = kHeaderHeight - 1;
	fHeader = new KnobHeader(frame, name, detail, header);
	AddChild(fHeader);
	frame = Bounds();
	frame.top = kHeaderHeight;
	frame.right -= B_V_SCROLL_BAR_WIDTH;
	fKnobs = new KnobView(frame, header, knobs);
	AddChild(new BScrollView("scroll", fKnobs, B_FOLLOW_ALL, 0, false, true,
		B_NO_BORDER));
	SetSizeLimits(320, 1200, kHeaderHeight + kRow * 2, 2000);
}

// The timer in plugin_editors_pump() takes the window away.
bool
KnobWindow::QuitRequested()
{
	fClosing = true;
	return false;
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
