// The window: four sliders, a check box, and a meter that shows why the sound is let
// through or not.

#include "PanelView.h"

#include <CheckBox.h>
#include <ControlLook.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Slider.h>
#include <String.h>
#include <StringView.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgTurn = 'turn';
static const uint32 kMsgDone = 'done';
static const uint32 kMsgBypass = 'bypa';
static const bigtime_t kTick = 50000;

static const rgb_color kOpenColor = { 60, 170, 80, 255 };
static const rgb_color kClosedColor = { 150, 150, 150, 255 };

struct Range {
	const char*	name;
	int32		least;
	int32		most;
	int32		wheel;
	const char*	low;
	const char*	high;
	const char*	help;
};

static const Range kRanges[] = {
	{ "Voice threshold", 0, 100, 1, "Let more through", "Voice only",
		"How sure it must be that it hears a voice. Below that it is silent." },
	{ "Stay open", kLeastHold, kMostHold, 5, "200 ms", "5 s",
		"More, if the ends of words are cut off." },
	{ "Open early", 0, kMostEarly, 1, "0 ms", "100 ms",
		"More, if the starts of words are cut off. The sound gets later by as much." },
	{ "Mix", 0, 100, 1, "As it was", "Cleaned",
		"Less brings back some of the sound as it was." }
};
static const int kSliders = sizeof(kRanges) / sizeof(kRanges[0]);

class SettingSlider : public BSlider {
public:
	SettingSlider(int id)
		:
		BSlider(kRanges[id].name, kRanges[id].name, NULL, kRanges[id].least,
			kRanges[id].most, B_HORIZONTAL),
		fId(id)
	{
		SetLimitLabels(kRanges[id].low, kRanges[id].high);
		SetToolTip(kRanges[id].help);
		SetHashMarks(id == kEarly ? B_HASH_MARKS_BOTTOM : B_HASH_MARKS_NONE);
		SetHashMarkCount(kMostEarly + 1);
		SetMessage(Tagged(kMsgDone));
		SetModificationMessage(Tagged(kMsgTurn));
		rgb_color fill = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		UseFillColor(true, &fill);
	}

	double Setting() const
	{
		return (double)(Value() - kRanges[fId].least)
			/ (kRanges[fId].most - kRanges[fId].least);
	}

	void Show(double setting)
	{
		const int32 value = kRanges[fId].least
			+ (int32)lround(setting * (kRanges[fId].most - kRanges[fId].least));
		if (value != Value())
			SetValue(value);
	}

	const char* UpdateText() const override
	{
		if (fId == kHold || fId == kEarly)
			fText.SetToFormat("%d ms", (int)Value() * 10);
		else
			fText.SetToFormat("%d %%", (int)Value());
		return fText.String();
	}

	void MouseDown(BPoint where) override
	{
		// For the arrow keys.
		MakeFocus(true);
		int32 clicks = 1;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("clicks", &clicks);
		if (clicks == 2) {
			Show(kNormal[fId]);
			Invoke();
		} else
			BSlider::MouseDown(where);
	}

	void MessageReceived(BMessage* message) override
	{
		float delta = 0;
		if (message->what != B_MOUSE_WHEEL_CHANGED
			|| message->FindFloat("be:wheel_delta_y", &delta) != B_OK || delta == 0) {
			BSlider::MessageReceived(message);
			return;
		}
		const int32 before = Value();
		SetValue(before + (delta < 0 ? 1 : -1) * kRanges[fId].wheel);
		if (Value() != before)
			Invoke();
	}

private:
	BMessage* Tagged(uint32 what) const
	{
		BMessage* message = new BMessage(what);
		message->AddInt32("setting", fId);
		return message;
	}

	int				fId;
	mutable BString	fText;
};

// How sure the network is that it hears a voice, with the threshold as a line.
class VoiceMeter : public BView {
public:
	VoiceMeter()
		:
		BView("voice", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetToolTip("How sure it is that it hears a voice. The line is the threshold.");
		SetExplicitMinSize(BSize(B_SIZE_UNSET, ceilf(be_plain_font->Size() * 1.4)));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, ceilf(be_plain_font->Size() * 1.4)));
	}

	void Show(float voice, double threshold, bool open)
	{
		if (voice == fVoice && threshold == fThreshold && open == fOpen)
			return;
		fVoice = voice;
		fThreshold = threshold;
		fOpen = open;
		Invalidate();
	}

	void Draw(BRect) override
	{
		BRect box = Bounds();
		const rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
		be_control_look->DrawTextControlBorder(this, box, box, base);
		SetHighColor(tint_color(base, B_DARKEN_1_TINT));
		FillRect(box);
		if (fVoice > 0) {
			BRect bar = box;
			bar.right = bar.left + roundf(bar.Width() * std::min(fVoice, 1.0f));
			SetHighColor(fOpen ? kOpenColor : kClosedColor);
			FillRect(bar);
		}
		const float x = roundf(box.left + box.Width() * fThreshold);
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		FillRect(BRect(std::max(x - 1, box.left), box.top, std::min(x, box.right),
			box.bottom));
	}

private:
	float	fVoice = 0;
	double	fThreshold = 0;
	bool	fOpen = false;
};

class SuppressPanel : public BView {
public:
	explicit SuppressPanel(SuppressPlugin* plugin)
		:
		BView("Noise Suppression", 0),
		fPlugin(plugin)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fMeter = new VoiceMeter;
		fState = new BStringView("state", "");
		fState->SetExplicitMinSize(BSize(be_plain_font->StringWidth("Closed: no voice"), B_SIZE_UNSET));
		fNote = new BStringView("note", "");
		// The longest text it will have, so that the window does not need to grow.
		fNote->SetExplicitMinSize(BSize(be_plain_font->StringWidth(
			"This song has 192000 Hz. It works at 48000 Hz only."), B_SIZE_UNSET));
		for (int i = 0; i < kSliders; i++)
			fSlider[i] = new SettingSlider(i);
		fBypass = new BCheckBox("bypass", "Bypass", new BMessage(kMsgBypass));

		BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_SPACING)
			.AddGroup(B_HORIZONTAL)
				.Add(new BStringView("name", "Voice"))
				.AddGlue()
				.Add(fState)
			.End()
			.Add(fMeter)
			.Add(fSlider[kThreshold])
			.Add(fSlider[kHold])
			.Add(fSlider[kEarly])
			.Add(fSlider[kMix])
			.AddGroup(B_HORIZONTAL)
				.Add(fBypass)
				.AddGlue()
				.Add(fNote)
			.End();
		fState->SetAlignment(B_ALIGN_RIGHT);
		fNote->SetAlignment(B_ALIGN_RIGHT);
		Update();
	}

	~SuppressPanel() override
	{
		delete fTick;
	}

	void AttachedToWindow() override
	{
		BView::AttachedToWindow();
		for (SettingSlider* slider : fSlider)
			slider->SetTarget(this);
		fBypass->SetTarget(this);
		BMessage tick(kMsgTick);
		fTick = new BMessageRunner(BMessenger(this), &tick, kTick);
	}

	void DetachedFromWindow() override
	{
		EndTurn();
		delete fTick;
		fTick = NULL;
	}

	void MessageReceived(BMessage* message) override
	{
		int32 id = 0;
		switch (message->what) {
			case kMsgTick:
				Update();
				return;
			case kMsgTurn:
			case kMsgDone:
				if (message->FindInt32("setting", &id) != B_OK || id < 0
					|| id >= kSliders)
					return;
				if (fTurned != id) {
					EndTurn();
					fTurned = id;
					fPlugin->beginEdit(id);
				}
				Perform(id, fSlider[id]->Setting());
				if (message->what == kMsgDone)
					EndTurn();
				return;
			case kMsgBypass:
				fPlugin->beginEdit(kBypass);
				Perform(kBypass, fBypass->Value() == B_CONTROL_ON ? 1 : 0);
				fPlugin->endEdit(kBypass);
				return;
		}
		BView::MessageReceived(message);
	}

private:
	void EndTurn()
	{
		if (fTurned >= 0)
			fPlugin->endEdit(fTurned);
		fTurned = -1;
	}

	void Perform(int id, double value)
	{
		fPlugin->setParamNormalized(id, value);
		fPlugin->performEdit(id, value);
	}

	static void SetText(BStringView* view, const char* text)
	{
		if (strcmp(view->Text(), text) != 0)
			view->SetText(text);
	}

	void Update()
	{
		// The host or another window may have changed something.
		for (int i = 0; i < kSliders; i++)
			if (i != fTurned)
				fSlider[i]->Show(fPlugin->getParamNormalized(i));
		const bool bypass = fPlugin->getParamNormalized(kBypass) >= 0.5;
		if (bypass != (fBypass->Value() == B_CONTROL_ON))
			fBypass->SetValue(bypass ? B_CONTROL_ON : B_CONTROL_OFF);

		// The bar goes up at once and falls slowly.
		const float voice = fPlugin->TakeVoice();
		fQuiet = voice < 0 ? std::min(fQuiet + 1, 100) : 0;
		fVoice = std::max(voice, fVoice > 0.01f ? fVoice * 0.8f : 0);
		const bool plays = fQuiet < 10;
		const bool fits = fPlugin->RateFits();
		const bool open = plays && fPlugin->Open();
		fMeter->Show(fVoice, fPlugin->getParamNormalized(kThreshold), open);
		SetText(fState, !fits ? "Off" : bypass ? "Bypassed" : !plays ? "No sound"
			: open ? "Open" : "Closed: no voice");

		BString note;
		if (fits)
			note.SetToFormat("Delay: %d ms", (int)(fPlugin->getLatencySamples() / 48));
		else
			note.SetToFormat("This song has %d Hz. It works at 48000 Hz only.",
				(int)fPlugin->Rate());
		SetText(fNote, note);
	}

	SuppressPlugin*	fPlugin;
	BMessageRunner*	fTick = NULL;
	VoiceMeter*		fMeter;
	BStringView*	fState;
	BStringView*	fNote;
	SettingSlider*	fSlider[kSliders];
	BCheckBox*		fBypass;
	int				fTurned = -1;	// the slider that the mouse holds
	int				fQuiet = 100;	// ticks without sound
	float			fVoice = 0;
};

PanelView::PanelView(SuppressPlugin* plugin)
	:
	EditorView(plugin),
	fPlugin(plugin)
{
	// Only to know how large it is with the fonts of this user.
	SuppressPanel panel(plugin);
	const BSize size = panel.PreferredSize();
	rect = ViewRect(0, 0, (int32)ceilf(size.width) + 1, (int32)ceilf(size.height) + 1);
}

PanelView::~PanelView()
{
	Close();
}

void
PanelView::Close()
{
	if (fView == nullptr)
		return;
	BLooper* looper = fView->Looper();
	const bool locked = looper != NULL && looper->Lock();
	fView->RemoveSelf();
	delete fView;
	fView = nullptr;
	if (locked)
		looper->Unlock();
}

tresult PLUGIN_API
PanelView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0 ? kResultTrue
		: kResultFalse;
}

tresult PLUGIN_API
PanelView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	const bool locked = holder->LockLooper();
	fView = new SuppressPanel(fPlugin);
	fView->ResizeTo(rect.getWidth() - 1, rect.getHeight() - 1);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
PanelView::removed()
{
	Close();
	return EditorView::removed();
}
