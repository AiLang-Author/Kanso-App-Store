// The window of CHOW Tape, drawn with the Interface Kit after the original.
//
// Everything has a fixed place in a picture that grows as a whole, as in the
// original, so it has no layout and its own colors instead of those of the system.

#include "TapeView.h"

#include "Layout.h"

#include <Bitmap.h>
#include <Font.h>
#include <GradientLinear.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const float kLeast = 0.6;
static const float kMost = 2.5;
static const float kHelpRadius = 10;

static const rgb_color kGround = { 139, 50, 50, 255 };
static const rgb_color kScopeGround = { 108, 40, 41, 255 };
static const rgb_color kPanel = { 49, 50, 58, 255 };
static const rgb_color kLine = { 89, 92, 107, 255 };
static const rgb_color kTrack = { 156, 188, 189, 255 };
static const rgb_color kAccent = { 234, 169, 44, 255 };
static const rgb_color kWhite = { 255, 255, 255, 255 };
static const rgb_color kGrey = { 160, 160, 166, 255 };
static const rgb_color kDark = { 31, 32, 36, 255 };

static const BRect kScope(314, 10, 710, 100);
static const float kScopeSamples = 396;		// 40 ms

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgSet = 'tset';
static const uint32 kMsgPreset = 'tpre';
static const uint32 kMsgSync = 'tsyn';
static const bigtime_t kTick = 40000;	// microseconds

// What the Tab key goes through.
struct Stop {
	enum Kind { kNone, kTabs, kItem, kMenu, kPrevious, kNext, kHelp };

	Kind		kind = kNone;
	int			which = 0;			// the panel or the menu
	const Item*	item = nullptr;

	bool operator==(const Stop& other) const
	{
		return kind == other.kind && which == other.which && item == other.item;
	}
};

class PanelView : public BView {
public:
	PanelView(BRect frame, TapeController* controller)
		:
		BView(frame, "CHOW Tape Model", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fTape(controller)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		for (int i = 0; i < kSettingCount; i++)
			fShown[i] = fTape->getParamNormalized(i);
		fClean = fTape->IsPreset(fTape->Preset());
		fChosen = { Stop::kItem, 0, &kPages[0][0].items[0] };
		MakeBuffer();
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
		if (fStale && fBuffer->Lock()) {
			Paint(fCanvas);
			fCanvas->Sync();
			fBuffer->Unlock();
			fStale = false;
		}
		DrawBitmap(fBuffer.get(), update, update);
	}

	void MessageReceived(BMessage* message) override
	{
		int32 id = 0;
		float value = 0;
		switch (message->what) {
			case kMsgTick:
				Tick();
				return;
			case kMsgSet:
				if (message->FindInt32("id", &id) == B_OK
					&& message->FindFloat("value", &value) == B_OK
					&& id >= 0 && id < kSettingCount)
					Set(id, Normalized(id, value));
				return;
			case kMsgPreset:
				if (message->FindInt32("id", &id) == B_OK)
					TakePreset(id);
				return;
			case kMsgSync:
				if (message->FindInt32("id", &id) == B_OK
					&& message->FindFloat("value", &value) == B_OK)
					Sync(id, value);
				return;
			case B_MOUSE_WHEEL_CHANGED:
			{
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				const Stop stop = StopAt(Place(where));
				if (fDrag < 0 && message->FindFloat("be:wheel_delta_y", &delta) == B_OK
					&& delta != 0)
					Move(stop, delta > 0 ? -1 : 1);
				return;
			}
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
		switch (bytes[0]) {
			case B_TAB:
			{
				const std::vector<Stop> stops = Stops();
				const int size = (int)stops.size();
				const int at = (int)(std::find(stops.begin(), stops.end(), fChosen)
					- stops.begin());
				fChosen = stops[(at + (Fine() ? size - 1 : 1)) % size];
				// Until the mouse moves again.
				fHover = Stop();
				Refresh();
				return;
			}
			case B_SPACE:
			case B_ENTER:
				Press(fChosen);
				return;
			case B_ESCAPE:
				if (!fHelp)
					break;
				fHelp = false;
				Refresh();
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
			{
				const bool up = bytes[0] == B_UP_ARROW;
				const bool more = up || bytes[0] == B_RIGHT_ARROW;
				// In a menu down is the next line, and so is right.
				if (fChosen.kind == Stop::kMenu)
					Move(fChosen, up || bytes[0] == B_LEFT_ARROW ? -1 : 1);
				else
					Move(fChosen, more ? 1 : -1);
				return;
			}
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
		if (!IsFocus())
			MakeFocus(true);

		const BPoint at = Place(where);
		const Stop stop = StopAt(at);
		if (fHelp && stop.kind != Stop::kHelp) {
			fHelp = false;
			Refresh();
			return;
		}
		if (stop.kind == Stop::kNone)
			return;
		if (stop.kind != Stop::kPrevious && stop.kind != Stop::kNext)
			fChosen = stop;
		Refresh();
		if (stop.kind == Stop::kTabs) {
			const Panel& panel = kPanels[stop.which];
			fPage[stop.which] = std::clamp((int)((at.x - panel.left)
				/ TabWidth(panel)), 0, panel.pages - 1);
			return;
		}
		if (stop.kind == Stop::kItem && (stop.item->kind == kKnob
				|| stop.item->kind == kSlider)) {
			StartDrag(*stop.item, where, clicks);
			return;
		}
		Press(stop);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		if (fDrag >= 0) {
			// A knob goes from end to end in 200 dots up, a slider in its length.
			// With Shift both need ten times that.
			const bool flat = fChosen.item->kind == kSlider;
			const double part = flat
				? (where.x - fDragAt.x) / (fChosen.item->size * Scale())
				: (fDragAt.y - where.y) / (200 * Scale());
			fDragAt = where;
			fDragValue = std::clamp(fDragValue + part * (Fine() ? 0.1 : 1.0),
				0.0, 1.0);
			if (fDragValue != fShown[fDrag])
				Turn(fDrag, fDragValue);
			return;
		}
		const Stop now = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW
			? Stop() : StopAt(Place(where));
		if (now == fHover)
			return;
		fHover = now;
		Refresh();
	}

	void MouseUp(BPoint) override { EndDrag(); }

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
	static float TabWidth(const Panel& panel)
	{
		return (panel.right - panel.left) / panel.pages;
	}
	bool IsOn(int id) const { return id < 0 || fShown[id] > 0.5; }

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void Tick()
	{
		// The host, another window or a mix group may have turned something.
		bool changed = false;
		for (int i = 0; i < kSettingCount; i++) {
			const double now = fTape->getParamNormalized(i);
			changed |= now != fShown[i];
			fShown[i] = now;
		}
		if (fTape->Preset() != fPresetShown || changed) {
			fPresetShown = fTape->Preset();
			fClean = fTape->IsPreset(fPresetShown);
			Refresh();
		}
		fTape->CheckLatency();
		Live();
	}

	// The parts that move by themselves.
	void Live()
	{
		const auto show = fTape->Shown();
		if (!show || !fBuffer || fStale)
			return;
		const unsigned at = show->at;
		const bool moves = at != fWaveAt;
		if (!moves && fStill)
			return;
		// Once more after the sound stops.
		fStill = !moves;
		fWaveAt = at;
		if (!fBuffer->Lock())
			return;
		Start(fCanvas);
		PaintScope(fCanvas);
		Invalidate(Grown(kScope));
		if (!fHelp) {
			const Page& page = kPages[3][fPage[3]];
			for (int i = 0; i < page.count; i++) {
				if (page.items[i].kind != kLamp)
					continue;
				PaintLamp(fCanvas, page.items[i]);
				Invalidate(Grown(Box(page.items[i])));
			}
		}
		fCanvas->Sync();
		fBuffer->Unlock();
	}

	// The controls.

	static BRect Box(const Item& item)
	{
		return BRect(item.x, item.y, item.x + item.size, item.y
			+ (item.kind == kLamp ? kLampHeight : kButtonHeight));
	}

	static BRect Box(const Menu& menu)
	{
		return BRect(menu.left, kBarTop + 5, menu.right, kBarBottom - 5);
	}

	std::vector<Stop> Stops() const
	{
		std::vector<Stop> stops;
		for (int panel = 0; panel < kPanelCount; panel++) {
			stops.push_back({ Stop::kTabs, panel, nullptr });
			const Page& page = kPages[panel][fPage[panel]];
			for (int i = 0; i < page.count; i++)
				if (page.items[i].kind != kLamp)
					stops.push_back({ Stop::kItem, panel, &page.items[i] });
		}
		for (int i = 0; i < kMenuCount; i++)
			stops.push_back({ Stop::kMenu, i, nullptr });
		stops.push_back({ Stop::kHelp, 0, nullptr });
		return stops;
	}

	Stop StopAt(BPoint at) const
	{
		if (Distance(at, BPoint(kHelpX, kBarMiddle)) <= kHelpRadius + 3)
			return { Stop::kHelp, 0, nullptr };
		if (Distance(at, BPoint(kPreviousX, kBarMiddle)) <= 13)
			return { Stop::kPrevious, 0, nullptr };
		if (Distance(at, BPoint(kNextX, kBarMiddle)) <= 13)
			return { Stop::kNext, 0, nullptr };
		for (int i = 0; i < kMenuCount; i++)
			if (Box(kMenus[i]).Contains(at))
				return { Stop::kMenu, i, nullptr };
		for (int i = 0; i < kPanelCount; i++) {
			const Panel& panel = kPanels[i];
			if (at.x < panel.left || at.x > panel.right || at.y < kPanelTop
				|| at.y > kPanelBottom)
				continue;
			if (at.y < kPanelTop + kTabHeight)
				return { Stop::kTabs, i, nullptr };
			const Page& page = kPages[i][fPage[i]];
			for (int k = 0; k < page.count; k++)
				if (Hit(page.items[k], at))
					return { Stop::kItem, i, &page.items[k] };
		}
		return Stop();
	}

	static bool Hit(const Item& item, BPoint at)
	{
		switch (item.kind) {
			case kKnob:
				return Distance(at, BPoint(item.x, item.y)) <= item.size + 4;
			case kPower:
				return Distance(at, BPoint(item.x, item.y)) <= kPowerRadius + 6;
			case kSlider:
				return at.x >= item.x - 8 && at.x <= item.x + item.size + 8
					&& fabsf(at.y - item.y) <= 11;
			case kLamp:
				return false;
			default:
				return Box(item).Contains(at);
		}
	}

	// One step of the wheel or an arrow key.
	void Move(const Stop& stop, int way)
	{
		switch (stop.kind) {
			case Stop::kTabs:
				fPage[stop.which] = std::clamp(fPage[stop.which] + way, 0,
					kPanels[stop.which].pages - 1);
				Refresh();
				break;
			case Stop::kItem:
				if (stop.item->kind == kKnob || stop.item->kind == kSlider)
					Set(stop.item->id, fShown[stop.item->id]
						+ way * (Fine() ? 0.002 : 0.02));
				else if (stop.item->kind == kToggle || stop.item->kind == kPower)
					Set(stop.item->id, way > 0);
				break;
			case Stop::kMenu:
			{
				const int id = kMenus[stop.which].id;
				if (id < 0)
					NextPreset(way);
				else
					Set(id, Normalized(id, std::clamp((int)Plain(id, fShown[id])
						+ way, 0, kSettings[id].choices - 1)));
				break;
			}
			default:
				break;
		}
	}

	// A click or the space bar.
	void Press(const Stop& stop)
	{
		switch (stop.kind) {
			case Stop::kTabs:
				fPage[stop.which] = (fPage[stop.which] + 1)
					% kPanels[stop.which].pages;
				break;
			case Stop::kItem:
			{
				const Item& item = *stop.item;
				if (item.kind == kToggle || item.kind == kPower)
					Set(item.id, IsOn(item.id) ? 0 : 1);
				else if (item.kind == kSpeedButton)
					Set(item.id, Normalized(item.id, item.value));
				else if (item.kind == kSync)
					OpenSync(item);
				break;
			}
			case Stop::kMenu:
				OpenMenu(stop.which);
				break;
			case Stop::kPrevious:
				NextPreset(-1);
				break;
			case Stop::kNext:
				NextPreset(1);
				break;
			case Stop::kHelp:
				fHelp = !fHelp;
				break;
			default:
				break;
		}
		Refresh();
	}

	void StartDrag(const Item& item, BPoint where, int32 clicks)
	{
		const int id = item.id;
		if (clicks == 2) {
			// Back to what the preset says.
			const int preset = std::max(0, fTape->Preset());
			Set(id, Normalized(id, kPresets[preset].values[id]));
			return;
		}
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = id;
		fDragAt = where;
		fDragValue = fShown[id];
		fTape->Begin(id);
		if (item.kind == kSlider && !Fine()) {
			fDragValue = std::clamp((Place(where).x - item.x) / item.size,
				0.0f, 1.0f);
			Turn(id, fDragValue);
		}
	}

	void EndDrag()
	{
		if (fDrag >= 0)
			fTape->End(fDrag);
		fDrag = -1;
	}

	void Turn(int id, double value)
	{
		fTape->Turn(id, value);
		fShown[id] = value;
		fClean = fTape->IsPreset(fTape->Preset());
		Refresh();
	}

	void Set(int id, double value)
	{
		value = std::clamp(value, 0.0, 1.0);
		if (value == fShown[id])
			return;
		fTape->Begin(id);
		Turn(id, value);
		fTape->End(id);
	}

	void NextPreset(int way)
	{
		const int now = fTape->Preset();
		TakePreset(now < 0 ? 0 : (now + way + kPresetCount) % kPresetCount);
	}

	void TakePreset(int preset)
	{
		if (preset < 0 || preset >= kPresetCount)
			return;
		fTape->TakePreset(preset);
		Tick();
		Refresh();
	}

	// quarters: how many of them one round takes, or 0 to follow the tape.
	void Sync(int id, float quarters)
	{
		double pitch;
		if (quarters > 0) {
			const auto show = fTape->Shown();
			const double tempo = show ? show->tempo.load() : 120;
			pitch = tempo / 60 / quarters;
		} else {
			// The motor that upstream has in mind.
			pitch = Plain(kSpeed, fShown[kSpeed]) / (6 * M_PI);
			if (id == kWowRate)
				pitch = std::sqrt(pitch);
		}
		Set(id, id == kWowRate ? std::log(pitch + 1) / std::log(4.5)
			: std::log(10 * pitch) / std::log(1000));
	}

	// The menus.

	static void Add(BMenu* menu, const char* label, uint32 what, int32 id,
		float value, bool marked = false)
	{
		BMessage* message = new BMessage(what);
		message->AddInt32("id", id);
		message->AddFloat("value", value);
		BMenuItem* item = new BMenuItem(label, message);
		item->SetMarked(marked);
		menu->AddItem(item);
	}

	void AddChoices(BMenu* menu, int id, bool marks = true)
	{
		for (int i = 0; i < kSettings[id].choices; i++)
			Add(menu, ChoiceName(id, i), kMsgSet, id, i,
				marks && (int)Plain(id, fShown[id]) == i);
	}

	void Open(BPopUpMenu* menu, BRect box)
	{
		for (int i = 0; i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
		menu->SetAsyncAutoDestruct(true);
		const BRect place = ConvertToScreen(Grown(box));
		menu->Go(place.LeftBottom(), true, true, place, true);
	}

	void Aim(BMenuItem* item)
	{
		item->SetTarget(this);
		BMenu* menu = item->Submenu();
		for (int i = 0; menu != NULL && i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
	}

	void OpenMenu(int which)
	{
		BPopUpMenu* menu = new BPopUpMenu(kMenus[which].label, false, false);
		if (which == kOsMenu) {
			AddChoices(menu, kOsFactor);
			menu->AddSeparatorItem();
			AddChoices(menu, kOsMode);
			menu->AddSeparatorItem();
			BMenu* render = new BMenu("In a mixdown");
			const bool same = IsOn(kRenderSame);
			Add(render, "The same", kMsgSet, kRenderSame, !same, same);
			render->AddSeparatorItem();
			AddChoices(render, kRenderFactor, !same);
			render->AddSeparatorItem();
			AddChoices(render, kRenderMode, !same);
			menu->AddItem(render);
		} else if (which == kPresetMenu)
			AddPresets(menu);
		else
			AddChoices(menu, kMenus[which].id);
		Open(menu, Box(kMenus[which]));
	}

	// By who made them, and then by what they are for.
	void AddPresets(BMenu* menu)
	{
		std::map<std::string, BMenu*> menus;
		auto find = [&menus](BMenu* in, const std::string& path, const char* name) {
			BMenu*& found = menus[path];
			if (found == NULL) {
				found = new BMenu(name);
				in->AddItem(found);
			}
			return found;
		};
		for (int i = 0; i < kPresetCount; i++) {
			const Preset& preset = kPresets[i];
			BMenu* in = menu;
			if (i > 0) {
				in = find(menu, preset.maker, preset.maker);
				if (preset.group[0] != '\0')
					in = find(in, std::string(preset.maker) + "/" + preset.group,
						preset.group);
			}
			Add(in, preset.name, kMsgPreset, i, 0, i == fTape->Preset());
		}
	}

	void OpenSync(const Item& item)
	{
		BPopUpMenu* menu = new BPopUpMenu(item.label, false, false);
		Add(menu, "Tape speed", kMsgSync, item.id, 0);
		menu->AddSeparatorItem();
		if (item.id == kFlutterRate) {
			Add(menu, "Eighth note", kMsgSync, item.id, 0.5);
			Add(menu, "Quarter note", kMsgSync, item.id, 1);
			Add(menu, "Half note", kMsgSync, item.id, 2);
			Add(menu, "Whole note", kMsgSync, item.id, 4);
		} else {
			const auto show = fTape->Shown();
			const float bar = show ? show->beats.load() : 4;
			Add(menu, "One bar", kMsgSync, item.id, bar);
			Add(menu, "Two bars", kMsgSync, item.id, 2 * bar);
			Add(menu, "Four bars", kMsgSync, item.id, 4 * bar);
			Add(menu, "Eight bars", kMsgSync, item.id, 8 * bar);
		}
		Open(menu, Box(item));
	}

	// The drawing.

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
	}

	// The rest works in places for the plain size.
	BPoint At(float x, float y) const { return BPoint(x * fS, y * fS); }
	BRect Grown(BRect box) const
	{
		return BRect(roundf(box.left * fS), roundf(box.top * fS),
			roundf(box.right * fS), roundf(box.bottom * fS));
	}
	// Lines that run straight look best a whole number of dots wide.
	float Line(float width) const { return std::max(1.0f, roundf(width * fS)); }

	void Start(BView* view)
	{
		fS = Scale();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	}

	void SetFont(BView* view, float size, bool bold)
	{
		BFont font(bold ? be_bold_font : be_plain_font);
		font.SetSize(size * fS);
		view->SetFont(&font);
	}

	// Smaller when it does not fit in the width. Gives how wide it is.
	float Text(BView* view, const char* text, float x, float y, float size,
		rgb_color color, alignment side = B_ALIGN_CENTER, float width = 1000,
		bool bold = false)
	{
		SetFont(view, size, bold);
		float wide = view->StringWidth(text);
		if (wide > width * fS) {
			SetFont(view, size * width * fS / wide, bold);
			wide = view->StringWidth(text);
		}
		view->SetHighColor(color);
		BPoint at = At(x, y);
		if (side == B_ALIGN_CENTER)
			at.x -= wide / 2;
		else if (side == B_ALIGN_RIGHT)
			at.x -= wide;
		view->DrawString(text, BPoint(roundf(at.x), roundf(at.y)));
		return wide / fS;
	}

	// Whether the keyboard works on it.
	bool Marked(const Stop& stop) const { return IsFocus() && fChosen == stop; }

	void Mark(BView* view, BRect box, float round = 5)
	{
		view->SetHighColor(kWhite);
		view->SetPenSize(Line(1));
		view->StrokeRoundRect(Grown(box), round * fS, round * fS);
	}

	void Paint(BView* view)
	{
		Start(view);
		view->SetHighColor(kGround);
		view->FillRect(view->Bounds());
		Text(view, "CHOW Tape Model", 14, 48, 28, kWhite, B_ALIGN_LEFT, 285, true);
		float x = 14 + Text(view, "Kanso, VST3, ", 14, 82, 12, kAccent, B_ALIGN_LEFT);
		x += Text(view, "v" CHOW_TAPE_VERSION, x, 82, 12, kWhite, B_ALIGN_LEFT);
		x += Text(view, " ~ DSP by ", x, 82, 12, kAccent, B_ALIGN_LEFT);
		Text(view, "chowdsp", x, 82, 12, kWhite, B_ALIGN_LEFT, 100, true);
		PaintScope(view);

		for (int i = 0; i < kPanelCount; i++)
			PaintPanel(view, i);
		PaintWords(view);
		PaintBar(view);
		if (fHelp)
			PaintCredits(view);
	}

	void PaintScope(BView* view)
	{
		const BRect box = Grown(kScope);
		view->SetHighColor(kScopeGround);
		view->FillRoundRect(box, 5 * fS, 5 * fS);
		const auto show = fTape->Shown();
		if (!show)
			return;

		// From where it goes up through the middle, so that a tone stands still.
		const unsigned last = show->at;
		const int count = (int)kScopeSamples;
		unsigned from = last - count + 1;
		auto wave = [&show](unsigned at) {
			return show->wave[at % ::Show::kWave].load(std::memory_order_relaxed);
		};
		for (int back = 0; back < ::Show::kWave / 2; back++) {
			const unsigned at = last - count + 1 - back;
			if (wave(at - 1) < 0 && wave(at) >= 0) {
				from = at;
				break;
			}
		}
		const float middle = box.top + box.Height() * 0.55f;
		const float high = box.Height() * 0.4f;
		std::vector<BPoint> points(count);
		for (int i = 0; i < count; i++)
			points[i] = BPoint(box.left + box.Width() * i / (count - 1),
				middle - high * std::clamp(wave(from + i), -1.0f, 1.0f));
		view->SetHighColor(kAccent);
		view->SetPenSize(1.5 * fS);
		view->StrokePolygon(points.data(), count, false);

		char text[32];
		snprintf(text, sizeof(text), "IN: %.1f dB", Loudness(show->in));
		Text(view, text, kScope.left + 5, kScope.top + 15, 12, kWhite, B_ALIGN_LEFT);
		snprintf(text, sizeof(text), "OUT: %.1f dB", Loudness(show->out));
		Text(view, text, kScope.right - 5, kScope.top + 15, 12, kWhite,
			B_ALIGN_RIGHT);
	}

	static double Loudness(float gain)
	{
		return 20 * std::log10(std::max(1e-4f, gain));
	}

	void PaintPanel(BView* view, int which)
	{
		const Panel& panel = kPanels[which];
		const BRect box(panel.left, kPanelTop, panel.right, kPanelBottom);
		view->SetHighColor(kPanel);
		view->FillRoundRect(Grown(box), 5 * fS, 5 * fS);
		view->SetHighColor(kLine);
		view->SetPenSize(Line(1));
		const float line = kPanelTop + kTabHeight;
		view->StrokeLine(Grown(BRect(panel.left, line, panel.right, line)).LeftTop(),
			Grown(BRect(panel.left, line, panel.right, line)).RightTop());

		const float wide = TabWidth(panel);
		for (int i = 0; i < panel.pages; i++) {
			const Page& page = kPages[which][i];
			const bool shown = i == fPage[which];
			const float x = panel.left + wide * (i + 0.5f);
			Text(view, page.name, x, kPanelTop + 24, 13, shown ? kWhite : kGrey,
				B_ALIGN_CENTER, wide - 8, true);
			// A light under the ones that are on.
			if (page.power >= 0 && IsOn(page.power)) {
				view->SetHighColor(kAccent);
				view->FillEllipse(At(x, kPanelTop + 32), 1.8 * fS, 1.8 * fS);
			}
			if (shown && Marked({ Stop::kTabs, which, nullptr }))
				Mark(view, BRect(panel.left + wide * i + 3, kPanelTop + 5,
					panel.left + wide * (i + 1) - 3, line - 3));
		}

		const Page& page = kPages[which][fPage[which]];
		const bool on = IsOn(page.power);
		for (int i = 0; i < page.count; i++) {
			const Item& item = page.items[i];
			const bool marked = Marked({ Stop::kItem, which, &item });
			switch (item.kind) {
				case kKnob:
					PaintKnob(view, item, on, marked);
					break;
				case kSlider:
					PaintSlider(view, item, on, marked);
					break;
				case kPower:
					PaintPower(view, item, marked);
					break;
				case kLamp:
					PaintLamp(view, item);
					break;
				default:
					PaintButton(view, item, on, marked);
					break;
			}
		}
	}

	std::string Value(int id) const
	{
		char text[64];
		ValueText(id, fShown[id], text, sizeof(text));
		return text;
	}

	void PaintKnob(BView* view, const Item& item, bool on, bool marked)
	{
		const BPoint middle = At(item.x, item.y);
		const float ring = item.size * fS;
		const float knob = item.size * 0.76f * fS;
		view->SetPenSize(std::max(1.0f, item.size * 0.1f * fS));
		view->SetHighColor(kLine);
		view->StrokeArc(middle, ring, ring, 235, -290);
		const float part = fShown[item.id];
		if (part > 0) {
			view->SetHighColor(on ? kTrack : kGrey);
			view->StrokeArc(middle, ring, ring, 235, -290 * part);
		}
		BGradientLinear shade(BPoint(middle.x, middle.y - knob),
			BPoint(middle.x, middle.y + knob));
		const uint8 light = on ? 172 : 120;
		shade.AddColor((rgb_color){ light, light, (uint8)(light + 6), 255 }, 0);
		shade.AddColor((rgb_color){ 84, 84, 92, 255 }, 255);
		view->FillEllipse(middle, knob, knob, shade);
		if (marked) {
			view->SetHighColor(kWhite);
			view->SetPenSize(1.2 * fS);
			view->StrokeEllipse(middle, ring + 4 * fS, ring + 4 * fS);
		}
		const float angle = (-145 + 290 * part) * M_PI / 180;
		view->SetHighColor(on ? kWhite : kGrey);
		view->SetPenSize(std::max(1.0f, item.size * 0.075f * fS));
		view->StrokeLine(BPoint(middle.x + sinf(angle) * knob * 0.1f,
				middle.y - cosf(angle) * knob * 0.1f),
			BPoint(middle.x + sinf(angle) * knob * 0.86f,
				middle.y - cosf(angle) * knob * 0.86f));

		const float size = item.size < 25 ? 11 : 13;
		const float width = item.size < 25 ? 55 : 88;
		Text(view, item.label, item.x, item.y - item.size - 9, size,
			on ? kWhite : kGrey, B_ALIGN_CENTER, width, true);
		Text(view, Value(item.id).c_str(), item.x, item.y + item.size + 13, size,
			on ? kWhite : kGrey, B_ALIGN_CENTER, width);
	}

	void PaintSlider(BView* view, const Item& item, bool on, bool marked)
	{
		const float x = item.x + item.size * fShown[item.id];
		view->SetPenSize(Line(4));
		view->SetHighColor(kLine);
		view->StrokeLine(At(item.x, item.y), At(item.x + item.size, item.y));
		view->SetHighColor(on ? kTrack : kGrey);
		if (fShown[item.id] > 0)
			view->StrokeLine(At(item.x, item.y), At(x, item.y));
		view->SetHighColor(on ? (rgb_color){ 176, 176, 182, 255 } : kGrey);
		view->FillEllipse(At(x, item.y), 7 * fS, 7 * fS);
		if (marked) {
			view->SetHighColor(kWhite);
			view->SetPenSize(1.2 * fS);
			view->StrokeEllipse(At(x, item.y), 9.5 * fS, 9.5 * fS);
		}
		Text(view, item.label, item.x - 9, item.y - 14, 13, on ? kWhite : kGrey,
			B_ALIGN_LEFT, item.size + 18, true);
		// The label has the unit.
		char text[32];
		snprintf(text, sizeof(text), "%.*f", kSettings[item.id].digits,
			Plain(item.id, fShown[item.id]));
		Text(view, text, item.x + 7, item.y + 19, 12, on ? kWhite : kGrey,
			B_ALIGN_LEFT);
	}

	void PaintButton(BView* view, const Item& item, bool on, bool marked)
	{
		const bool lit = item.kind == kToggle ? IsOn(item.id)
			: item.kind == kSpeedButton
				&& std::fabs(Plain(item.id, fShown[item.id]) - item.value) < 0.005;
		const BRect box = Grown(Box(item));
		view->SetPenSize(Line(1));
		if (lit) {
			view->SetHighColor(on ? kAccent : kGrey);
			view->FillRoundRect(box, 6 * fS, 6 * fS);
		} else {
			view->SetHighColor(kLine);
			view->StrokeRoundRect(box, 6 * fS, 6 * fS);
		}
		if (marked)
			Mark(view, Box(item).InsetByCopy(-3, -3), 8);
		Text(view, item.label, item.x + item.size / 2, item.y + 17.5, 12,
			lit ? kDark : on ? kWhite : kGrey, B_ALIGN_CENTER, item.size - 8, true);
	}

	void PaintPower(BView* view, const Item& item, bool marked)
	{
		const BPoint middle = At(item.x, item.y);
		view->SetHighColor(IsOn(item.id) ? kAccent : kGrey);
		view->SetPenSize(1.8 * fS);
		view->StrokeArc(middle, 8 * fS, 8 * fS, 125, 290);
		view->StrokeLine(At(item.x, item.y - 9), At(item.x, item.y - 1));
		if (marked) {
			view->SetHighColor(kWhite);
			view->SetPenSize(1.2 * fS);
			view->StrokeEllipse(middle, 13 * fS, 13 * fS);
		}
	}

	// As big as the tape is off its speed.
	void PaintLamp(BView* view, const Item& item)
	{
		const BRect box = Box(item);
		view->SetHighColor(kDark);
		view->FillRoundRect(Grown(box), 4 * fS, 4 * fS);
		const auto show = fTape->Shown();
		if (!show)
			return;
		const float part = item.id == kWowDepth ? show->wow : show->flutter;
		const float radius = part * (kLampHeight / 2 - 4);
		if (radius < 0.5)
			return;
		view->SetHighColor(kAccent);
		view->FillEllipse(At((box.left + box.right) / 2, (box.top + box.bottom) / 2),
			radius * fS, radius * fS);
	}

	// What the control under the mouse is for, or else the one of the keyboard.
	void PaintWords(BView* view)
	{
		const Stop& stop = fDrag >= 0 || fHover.kind == Stop::kNone ? fChosen
			: fHover;
		if (fHover.kind == Stop::kNone && !IsFocus())
			return;
		std::string head;
		const char* tip = "";
		switch (stop.kind) {
			case Stop::kItem:
				head = kSettings[stop.item->id].name;
				if (stop.item->kind == kSync || stop.item->kind == kSpeedButton)
					head = stop.item->kind == kSync ? stop.item->label
						: std::string(stop.item->label) + " ips";
				else
					head += ": " + Value(stop.item->id);
				tip = stop.item->tip;
				break;
			case Stop::kMenu:
				head = kMenus[stop.which].label;
				if (kMenus[stop.which].id >= 0)
					head += " " + Value(kMenus[stop.which].id);
				tip = kMenus[stop.which].tip;
				break;
			case Stop::kHelp:
				head = "Who made this";
				break;
			default:
				return;
		}
		Text(view, head.c_str(), 14, 536, 12, kWhite, B_ALIGN_LEFT, 690, true);
		SetFont(view, 12, false);
		view->SetHighColor(kWhite);
		std::string line;
		float y = 552;
		for (const char* at = tip; *at != '\0';) {
			const char* end = at + strcspn(at, " ");
			const std::string word(at, end);
			if (!line.empty()
				&& view->StringWidth((line + " " + word).c_str()) > 692 * fS) {
				view->DrawString(line.c_str(), At(14, y));
				line.clear();
				y += 15;
			}
			line += (line.empty() ? "" : " ") + word;
			at = *end == ' ' ? end + 1 : end;
		}
		view->DrawString(line.c_str(), At(14, y));
	}

	void PaintBar(BView* view)
	{
		view->SetHighColor(kPanel);
		view->FillRoundRect(Grown(BRect(5, kBarTop, 715, kBarBottom)), 5 * fS,
			5 * fS);
		for (int i = 0; i < kMenuCount; i++) {
			const Menu& menu = kMenus[i];
			if (i == kPresetMenu) {
				view->SetHighColor((rgb_color){ 129, 129, 131, 255 });
				view->FillRoundRect(Grown(Box(menu)), 4 * fS, 4 * fS);
				const int preset = fTape->Preset();
				std::string name = preset < 0 ? "Own settings"
					: kPresets[preset].name;
				if (preset >= 0 && !fClean)
					name += " *";
				Text(view, name.c_str(), (menu.left + menu.right) / 2,
					kBarMiddle + 4.5, 12, kWhite, B_ALIGN_CENTER,
					menu.right - menu.left - 12, true);
			} else {
				const float wide = Text(view, menu.label, menu.left + 6,
					kBarMiddle + 4.5, 12, kWhite, B_ALIGN_LEFT, 90, true);
				std::string value = Value(menu.id);
				if (i == kOsMenu && IsOn(kOsMode))
					value += " lin";
				Text(view, value.c_str(), menu.left + 11 + wide, kBarMiddle + 4.5,
					12, kAccent, B_ALIGN_LEFT, menu.right - menu.left - wide - 13,
					true);
			}
			if (Marked({ Stop::kMenu, i, nullptr }))
				Mark(view, Box(menu).InsetByCopy(-2, -2));
		}
		view->SetHighColor(kWhite);
		view->FillTriangle(At(kPreviousX + 5, kBarMiddle - 6),
			At(kPreviousX + 5, kBarMiddle + 6), At(kPreviousX - 5, kBarMiddle));
		view->FillTriangle(At(kNextX - 5, kBarMiddle - 6),
			At(kNextX - 5, kBarMiddle + 6), At(kNextX + 5, kBarMiddle));

		view->SetHighColor(kGrey);
		view->SetPenSize(Line(1.5));
		view->StrokeEllipse(At(kHelpX, kBarMiddle), (kHelpRadius - 1) * fS,
			(kHelpRadius - 1) * fS);
		if (Marked({ Stop::kHelp, 0, nullptr })) {
			view->SetHighColor(kWhite);
			view->StrokeEllipse(At(kHelpX, kBarMiddle), (kHelpRadius + 2) * fS,
				(kHelpRadius + 2) * fS);
		}
		Text(view, fHelp ? "×" : "?", kHelpX, kBarMiddle + 5, 14, kWhite);
	}

	void PaintCredits(BView* view)
	{
		static const char* const kLines[] = {
			"An analog tape machine, modelled after the Sony TC-260.",
			"", "Jatin Chowdhury (chowdsp): the model and the plug-in",
			"Margus Mets: the design of the original window",
			"Presets by Sink, AEIOU, Carter, Cool WAV and RK",
			"Native window for Kanso OS",
			"", "Version " CHOW_TAPE_VERSION ", license: GPL 3",
			"https://github.com/jatinchowdhury18/AnalogTapeModel"
		};
		const BRect box(120, 190, 600, 410);
		view->SetHighColor(kDark);
		view->FillRoundRect(Grown(box), 8 * fS, 8 * fS);
		view->SetHighColor(kAccent);
		view->SetPenSize(Line(1.5));
		view->StrokeRoundRect(Grown(box), 8 * fS, 8 * fS);
		Text(view, "CHOW Tape Model", 360, 222, 18, kWhite, B_ALIGN_CENTER, 440,
			true);
		float y = 248;
		for (const char* line : kLines) {
			Text(view, line, 360, y, 13, kWhite, B_ALIGN_CENTER, 440);
			y += line[0] == '\0' ? 10 : 19;
		}
	}

	TapeController*				fTape;
	std::unique_ptr<BBitmap>	fBuffer;
	// Belongs to fBuffer.
	BView*						fCanvas = NULL;
	BMessageRunner*				fTick = NULL;
	double						fShown[kSettingCount];
	int							fPage[kPanelCount] = {};
	int							fPresetShown = -2;
	bool						fClean = true;
	unsigned					fWaveAt = 0;
	bool						fStill = false;
	int							fDrag = -1;
	BPoint						fDragAt;
	double						fDragValue = 0;
	Stop						fChosen;	// that the keyboard works on
	Stop						fHover;		// under the mouse
	bool						fHelp = false;
	bool						fStale = true;
	float						fS = 1;
};

TapeView::TapeView(TapeController* controller)
	:
	EditorView(controller),
	fTape(controller)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

TapeView::~TapeView()
{
	Close();
}

void
TapeView::Close()
{
	if (fView == nullptr)
		return;
	BLooper* looper = fView->Looper();
	bool locked = looper != NULL && looper->Lock();
	fView->RemoveSelf();
	delete fView;
	fView = nullptr;
	if (locked)
		looper->Unlock();
}

tresult PLUGIN_API
TapeView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
TapeView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new PanelView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		fTape);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
TapeView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
TapeView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
TapeView::checkSizeConstraint(ViewRect* size)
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
TapeView::onSize(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	rect = *size;
	checkSizeConstraint(&rect);
	if (fView != nullptr && fView->LockLooper()) {
		fView->ResizeTo(rect.getWidth() - 1, rect.getHeight() - 1);
		fView->UnlockLooper();
	}
	return kResultTrue;
}
