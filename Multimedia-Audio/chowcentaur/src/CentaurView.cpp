// The pedal on the screen, drawn with the Interface Kit.
//
// It is a picture of a pedal with fixed places, not a panel of controls, so it has
// no layout and its own colors instead of those of the system.

#include "CentaurView.h"

#include <Bitmap.h>
#include <Font.h>
#include <GradientLinear.h>
#include <GradientRadial.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

// All places are for this size and grow with the view.
static const float kWidth = 380;
static const float kHeight = 470;
static const float kLeast = 0.6;
static const float kMost = 2.5;

static const float kKnobTop = 168;
static const float kKnobLeft[] = { 80, 190, 300 };
static const float kKnobRadius = 36;
static const char* const kKnobName[] = { "Gain", "Treble", "Level" };
static const BRect kModeBox(40, 278, 240, 306);
static const BRect kMonoBox(260, 278, 340, 306);
static const BPoint kLamp(190, 342);
static const BPoint kSwitch(190, 404);
static const float kSwitchRadius = 30;

static const rgb_color kInk = { 43, 38, 28, 255 };
static const rgb_color kGoldLight = { 244, 205, 98, 255 };
static const rgb_color kGoldDark = { 190, 136, 32, 255 };
static const rgb_color kCream = { 250, 240, 214, 255 };

// The way of the Tab key through the controls.
static const int kOrder[] = { kGain, kTreble, kLevel, kNeural, kMono, kBypass };
static const int kOrderCount = sizeof(kOrder) / sizeof(kOrder[0]);

static const uint32 kMsgTick = 'tick';
static const bigtime_t kTick = 40000;

class PedalView : public BView {
public:
	PedalView(BRect frame, Vst::EditController* controller)
		:
		BView(frame, "ChowCentaur", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fController(controller),
		fBuffer(NULL),
		fCanvas(NULL),
		fTick(NULL),
		fDrag(-1),
		fChosen(0),
		fPressed(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int i = 0; i < kSettingCount; i++)
			fShown[i] = fController->getParamNormalized(i);
		MakeBuffer();
	}

	~PedalView() override
	{
		delete fTick;
		delete fBuffer;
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

	void FrameResized(float, float) override { MakeBuffer(); Invalidate(); }

	void Draw(BRect update) override
	{
		if (fBuffer == NULL)
			return;
		if (fBuffer->Lock()) {
			Paint(fCanvas);
			fCanvas->Sync();
			fBuffer->Unlock();
		}
		DrawBitmap(fBuffer, update, update);
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what == kMsgTick) {
			// The host or another window may have turned something.
			bool changed = false;
			for (int i = 0; i < kSettingCount; i++) {
				double now = fController->getParamNormalized(i);
				changed |= now != fShown[i];
				fShown[i] = now;
			}
			if (changed)
				Invalidate();
			return;
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED) {
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			float delta = 0;
			int knob = KnobAt(Place(where));
			if (knob >= 0 && fDrag < 0
				&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
				&& delta != 0) {
				double step = Fine() ? 0.005 : 0.02;
				Set(knob, fShown[knob] - (delta > 0 ? step : -step));
			}
			return;
		}
		BView::MessageReceived(message);
	}

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		Invalidate();
	}

	void KeyDown(const char* bytes, int32 count) override
	{
		const int id = kOrder[fChosen];
		const bool knob = id <= kLevel;
		const double step = Fine() ? 0.005 : 0.02;
		switch (bytes[0]) {
			case B_TAB:
				fChosen = (fChosen + (Fine() ? kOrderCount - 1 : 1)) % kOrderCount;
				Invalidate();
				return;
			case B_SPACE:
			case B_ENTER:
				if (!knob)
					Set(id, fShown[id] >= 0.5 ? 0 : 1);
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
				Set(id, knob ? fShown[id] + step : 1);
				return;
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
				Set(id, knob ? fShown[id] - step : 0);
				return;
		}
		BView::KeyDown(bytes, count);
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
		BPoint at = Place(where);
		int knob = KnobAt(at);
		if (!IsFocus())
			MakeFocus(true);
		if (knob >= 0) {
			fChosen = knob;
			if (clicks == 2) {
				Set(knob, kNormal[knob]);
				return;
			}
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			fDrag = knob;
			fDragAt = where.y;
			fDragValue = fShown[knob];
			fController->beginEdit(knob);
			Invalidate();
		} else if (kModeBox.Contains(at)) {
			fChosen = 3;
			Set(kNeural, at.x > (kModeBox.left + kModeBox.right) / 2 ? 1 : 0);
		} else if (kMonoBox.Contains(at)) {
			fChosen = 4;
			Set(kMono, fShown[kMono] >= 0.5 ? 0 : 1);
		} else if (Distance(at, kSwitch) <= kSwitchRadius + 6) {
			// Acts when it is pressed, as the real one does.
			SetMouseEventMask(B_POINTER_EVENTS, 0);
			fChosen = 5;
			fPressed = true;
			Set(kBypass, fShown[kBypass] >= 0.5 ? 0 : 1);
			Invalidate();
		}
	}

	void MouseMoved(BPoint where, uint32, const BMessage*) override
	{
		if (fDrag < 0)
			return;
		// Up is more. From end to end in 200 dots, with Shift in 2000.
		double part = (fDragAt - where.y) / (200 * Scale());
		fDragAt = where.y;
		fDragValue = std::clamp(fDragValue + part * (Fine() ? 0.1 : 1.0),
			0.0, 1.0);
		if (fDragValue != fShown[fDrag])
			Perform(fDrag, fDragValue);
	}

	void MouseUp(BPoint) override
	{
		EndDrag();
		if (fPressed) {
			fPressed = false;
			Invalidate();
		}
	}

private:
	float Scale() const { return (Bounds().Width() + 1) / kWidth; }
	BPoint Place(BPoint where) const
	{
		return BPoint(where.x / Scale(), where.y / Scale());
	}
	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }
	static float Distance(BPoint a, BPoint b)
	{
		return hypotf(a.x - b.x, a.y - b.y);
	}

	static int KnobAt(BPoint at)
	{
		for (int i = 0; i < 3; i++)
			if (Distance(at, BPoint(kKnobLeft[i], kKnobTop)) <= kKnobRadius + 6)
				return i;
		return -1;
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
		Invalidate();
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

	void MakeBuffer()
	{
		delete fBuffer;
		fCanvas = new BView(Bounds(), "canvas", B_FOLLOW_NONE, B_WILL_DRAW);
		fBuffer = new BBitmap(Bounds(), B_RGB32, true);
		if (fBuffer->InitCheck() != B_OK) {
			delete fCanvas;
			delete fBuffer;
			fBuffer = NULL;
			fCanvas = NULL;
			return;
		}
		fBuffer->AddChild(fCanvas);
	}

	// The rest works in places for the plain size.
	BPoint At(float x, float y) const { return BPoint(x * fS, y * fS); }
	BRect Box(BRect box) const
	{
		return BRect(roundf(box.left * fS), roundf(box.top * fS),
			roundf(box.right * fS), roundf(box.bottom * fS));
	}
	// Lines that run straight look best a whole number of dots wide.
	float Line(float width) const { return std::max(1.0f, roundf(width * fS)); }

	void Text(BView* view, const char* text, float x, float y, float size,
		rgb_color color, bool bold = false)
	{
		BFont font(bold ? be_bold_font : be_plain_font);
		font.SetSize(size * fS);
		view->SetFont(&font);
		view->SetHighColor(color);
		BPoint at = At(x, y);
		at.x = roundf(at.x - view->StringWidth(text) / 2);
		at.y = roundf(at.y);
		view->DrawString(text, at);
	}

	void Ball(BView* view, BPoint at, float radius, rgb_color light,
		rgb_color dark)
	{
		BPoint middle = At(at.x, at.y);
		BGradientRadial shade(At(at.x - radius * 0.35, at.y - radius * 0.4),
			radius * 1.5 * fS);
		shade.AddColor(light, 0);
		shade.AddColor(dark, 255);
		view->FillEllipse(middle, radius * fS, radius * fS, shade);
	}

	void Paint(BView* view)
	{
		fS = Scale();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);

		// The box.
		BRect all = view->Bounds();
		view->SetHighColor(24, 22, 18);
		view->FillRect(all);
		BGradientLinear gold(all.LeftTop(), all.LeftBottom());
		gold.AddColor(kGoldLight, 0);
		gold.AddColor(kGoldDark, 255);
		view->FillRoundRect(all.InsetByCopy(3 * fS, 3 * fS), 16 * fS, 16 * fS,
			gold);
		view->SetPenSize(Line(1));
		view->SetHighColor(255, 240, 190, 130);
		view->StrokeRoundRect(Box(BRect(5, 5, kWidth - 6, kHeight - 6)), 14 * fS,
			14 * fS);
		view->SetHighColor(kInk);
		view->StrokeRoundRect(Box(BRect(14, 14, kWidth - 15, kHeight - 15)),
			9 * fS, 9 * fS);

		Text(view, "ChowCentaur", 190, 60, 34, kInk, true);
		Text(view, "overdrive", 190, 82, 14, kInk);

		for (int i = 0; i < 3; i++)
			Knob(view, i);

		bool neural = fShown[kNeural] >= 0.5;
		float half = (kModeBox.left + kModeBox.right) / 2;
		Choice(view, BRect(kModeBox.left, kModeBox.top, half, kModeBox.bottom),
			"Traditional", !neural);
		Choice(view, BRect(half, kModeBox.top, kModeBox.right, kModeBox.bottom),
			"Neural", neural);
		Choice(view, kMonoBox, "Mono", fShown[kMono] >= 0.5);

		bool on = fShown[kBypass] < 0.5;
		Lamp(view, on);
		Text(view, on ? "On" : "Bypassed", kLamp.x + (on ? 30 : 52), kLamp.y + 5,
			13, kInk);
		Footswitch(view);
		if (IsFocus())
			Mark(view);
	}

	void Knob(BView* view, int which)
	{
		const float x = kKnobLeft[which];
		const float turn = 150 * M_PI / 180;

		view->SetHighColor(kInk);
		for (int i = 0; i <= 10; i++) {
			float angle = -turn + 2 * turn * i / 10;
			float from = kKnobRadius + 5;
			float to = from + (i % 5 == 0 ? 7 : 4);
			view->SetPenSize((i % 5 == 0 ? 2 : 1.3) * fS);
			view->StrokeLine(
				At(x + sinf(angle) * from, kKnobTop - cosf(angle) * from),
				At(x + sinf(angle) * to, kKnobTop - cosf(angle) * to));
		}

		view->SetHighColor(0, 0, 0, 70);
		view->FillEllipse(At(x, kKnobTop + 4), (kKnobRadius + 1) * fS,
			(kKnobRadius + 1) * fS);
		static const rgb_color kEdge = { 92, 30, 26, 255 };
		static const rgb_color kEdgeDark = { 38, 12, 11, 255 };
		static const rgb_color kCap = { 150, 58, 48, 255 };
		static const rgb_color kCapDark = { 74, 22, 19, 255 };
		Ball(view, BPoint(x, kKnobTop), kKnobRadius, kEdge, kEdgeDark);
		Ball(view, BPoint(x, kKnobTop), kKnobRadius - 7, kCap, kCapDark);

		float angle = -turn + 2 * turn * fShown[which];
		view->SetHighColor(kCream);
		view->SetPenSize(3.5 * fS);
		view->StrokeLine(
			At(x + sinf(angle) * 12, kKnobTop - cosf(angle) * 12),
			At(x + sinf(angle) * (kKnobRadius - 5),
				kKnobTop - cosf(angle) * (kKnobRadius - 5)));

		Text(view, kKnobName[which], x, kKnobTop + 62, 17, kInk, true);
		char value[16];
		snprintf(value, sizeof(value), "%.1f", fShown[which] * 10);
		Text(view, value, x, kKnobTop + 80, 13, kInk);
	}

	void Choice(BView* view, BRect box, const char* name, bool on)
	{
		BRect place = Box(box);
		if (on) {
			view->SetHighColor(kInk);
			view->FillRoundRect(place, 5 * fS, 5 * fS);
		}
		view->SetHighColor(kInk);
		view->SetPenSize(Line(1));
		view->StrokeRoundRect(place, 5 * fS, 5 * fS);
		Text(view, name, (box.left + box.right) / 2, box.bottom - 9, 13,
			on ? kCream : kInk, on);
	}

	// Shows what the keyboard works on.
	void Mark(BView* view)
	{
		const int id = kOrder[fChosen];
		view->SetHighColor(kCream);
		view->SetPenSize(Line(2));
		if (id == kNeural || id == kMono) {
			BRect box = Box(id == kNeural ? kModeBox : kMonoBox);
			view->StrokeRoundRect(box.InsetByCopy(-3 * fS, -3 * fS), 7 * fS,
				7 * fS);
			return;
		}
		BPoint middle = id == kBypass ? kSwitch
			: BPoint(kKnobLeft[id], kKnobTop);
		float radius = (id == kBypass ? kSwitchRadius : kKnobRadius) + 3;
		view->StrokeEllipse(At(middle.x, middle.y), radius * fS, radius * fS);
	}

	void Lamp(BView* view, bool on)
	{
		static const rgb_color kOn = { 255, 130, 110, 255 };
		static const rgb_color kOnDark = { 214, 14, 10, 255 };
		static const rgb_color kOff = { 112, 44, 38, 255 };
		static const rgb_color kOffDark = { 52, 14, 12, 255 };
		if (on) {
			for (int i = 4; i > 0; i--) {
				view->SetHighColor(255, 70, 40, 30);
				view->FillEllipse(At(kLamp.x, kLamp.y), (8 + 2.5 * i) * fS,
					(8 + 2.5 * i) * fS);
			}
		}
		view->SetHighColor(70, 66, 60);
		view->FillEllipse(At(kLamp.x, kLamp.y), 10 * fS, 10 * fS);
		Ball(view, kLamp, 7.5, on ? kOn : kOff, on ? kOnDark : kOffDark);
	}

	void Footswitch(BView* view)
	{
		static const rgb_color kSteel = { 236, 238, 242, 255 };
		static const rgb_color kSteelDark = { 104, 108, 116, 255 };
		static const rgb_color kNut = { 176, 180, 188, 255 };
		static const rgb_color kNutDark = { 70, 72, 78, 255 };
		view->SetHighColor(0, 0, 0, 80);
		view->FillEllipse(At(kSwitch.x, kSwitch.y + 4), (kSwitchRadius + 1) * fS,
			(kSwitchRadius + 1) * fS);
		Ball(view, kSwitch, kSwitchRadius, kNut, kNutDark);
		float radius = fPressed ? 19 : 21;
		view->SetHighColor(0, 0, 0, 90);
		view->FillEllipse(At(kSwitch.x, kSwitch.y + (fPressed ? 1 : 2.5)),
			(radius + 1) * fS, (radius + 1) * fS);
		Ball(view, kSwitch, radius, kSteel, kSteelDark);
	}

	Vst::EditController*	fController;
	BBitmap*				fBuffer;
	BView*					fCanvas;
	BMessageRunner*			fTick;
	double					fShown[kSettingCount];
	int						fDrag;
	// The place in kOrder that the keyboard works on.
	int						fChosen;
	float					fDragAt;
	double					fDragValue;
	bool					fPressed;
	float					fS = 1;
};

CentaurView::CentaurView(Vst::EditController* controller)
	:
	EditorView(controller),
	fView(NULL)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

CentaurView::~CentaurView()
{
	Close();
}

void
CentaurView::Close()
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
CentaurView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
CentaurView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != NULL
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new PedalView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		getController());
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
CentaurView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
CentaurView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
CentaurView::checkSizeConstraint(ViewRect* size)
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
CentaurView::onSize(ViewRect* size)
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
