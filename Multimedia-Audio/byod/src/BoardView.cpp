// The window of BYOD, drawn with the Interface Kit: a board with pedals and the cables
// between them.

#include "BoardView.h"

#include "Layout.h"

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GradientLinear.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Region.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <strings.h>
#include <vector>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const rgb_color kGround = { 30, 31, 35, 255 };
static const rgb_color kPanel = { 44, 45, 52, 255 };
static const rgb_color kLine = { 66, 68, 78, 255 };
static const rgb_color kGrid = { 38, 39, 44, 255 };
static const rgb_color kWhite = { 240, 240, 244, 255 };
static const rgb_color kGrey = { 160, 162, 172, 255 };
static const rgb_color kDim = { 96, 98, 108, 255 };
static const rgb_color kDark = { 18, 19, 22, 255 };
static const rgb_color kAccent = { 208, 118, 66, 255 };
static const rgb_color kWrong = { 240, 120, 104, 255 };
static const rgb_color kGood = { 118, 210, 120, 255 };
static const rgb_color kPortColors[] = { { 240, 196, 100, 255 }, { 110, 188, 236, 255 },
	{ 232, 122, 170, 255 } };	// as Port::Kind

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgDo = 'tdo ';
static const uint32 kMsgChoose = 'tcho';
static const uint32 kMsgSwitch = 'tswi';	// of the whole board
static const uint32 kMsgAdd = 'tadd';
static const uint32 kMsgInsert = 'tins';
static const uint32 kMsgReplace = 'trep';
static const uint32 kMsgPick = 'tpik';
static const uint32 kMsgCut = 'tcut';
static const uint32 kMsgJoin = 'tjoi';
static const uint32 kMsgPreset = 'tpre';
static const bigtime_t kTick = 40000;			// microseconds
static const bigtime_t kMessageTime = 9000000;

static const float kDragLength = 200;	// dots from end to end of a knob
static const float kPortSize = 7;
static const float kPortReach = 12;
static const float kCableReach = 6;
static const float kPartWidth = 92;
static const float kPartHeight = 84;
static const int kQualities = 5;		// the first of the board's settings, in one menu
static const int kCurve = 32;			// lines that a cable is drawn with

// What the buttons and the menus do.
enum {
	kDoBypass, kDoPreset, kDoUndo, kDoRedo, kDoAdd, kDoQuality, kDoCredits, kDoGlobal,
	kDoTurnOn, kDoDuplicate, kDoRemove, kDoTakeOut, kDoAbout, kDoOpenPreset,
	kDoSavePreset, kDoClear
};

struct Cell {
	int			what;
	const char*	label;
	const char*	tip;
	float		left;
	float		right;
	int			global;		// in Picture::globals
};

// What is under the mouse, or what the keyboard works on.
struct Stop {
	enum Kind {
		kNone, kBar, kBoard, kPedal, kPower, kMore, kLearn, kControl, kIn, kOut, kCable,
		kClose, kNormal, kSheet
	};

	Kind		kind = kNone;
	uint64_t	pedal = 0;
	int			number = 0;		// of the cell, the control, the port or the cable

	bool operator==(const Stop&) const = default;
};

class KindFilter : public BRefFilter {
public:
	// As "*.wav;*.aif".
	explicit KindFilter(const std::string& patterns)
	{
		for (size_t at = 0; at < patterns.size();) {
			size_t end = patterns.find_first_of(";,", at);
			if (end == std::string::npos)
				end = patterns.size();
			const size_t dot = patterns.find('.', at);
			if (dot < end)
				fKinds.push_back(patterns.substr(dot, end - dot));
			at = end + 1;
		}
	}

	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos*,
		const char*) override
	{
		if (node->IsDirectory())
			return true;
		if (node->IsSymLink()) {
			BEntry entry(ref, true);
			return entry.IsDirectory() || Fits(ref->name);
		}
		return Fits(ref->name);
	}

private:
	bool Fits(const char* name) const
	{
		const size_t length = strlen(name);
		for (const std::string& kind : fKinds)
			if (length > kind.size()
				&& strcasecmp(name + length - kind.size(), kind.c_str()) == 0)
				return true;
		return fKinds.empty();
	}

	std::vector<std::string>	fKinds;
};

static rgb_color
ToRGB(const Color& color)
{
	return { color.red, color.green, color.blue, 255 };
}

static rgb_color
Mix(rgb_color a, rgb_color b, float part)
{
	const auto mix = [part](uint8 from, uint8 to) {
		return (uint8)lroundf(from + (to - from) * part);
	};
	return { mix(a.red, b.red), mix(a.green, b.green), mix(a.blue, b.blue), 255 };
}

static float
Brightness(rgb_color color)
{
	return (0.3f * color.red + 0.59f * color.green + 0.11f * color.blue) / 255;
}

static float
Distance(BPoint a, BPoint b)
{
	return hypotf(a.x - b.x, a.y - b.y);
}

class BenchView : public BView {
public:
	BenchView(BRect frame, BoardController* host)
		:
		BView(frame, "BYOD", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fHost(host),
		fDesk(host->TheDesk()),
		fPicture(std::make_shared<Picture>())
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fBypass = fHost->Bypassed();
		fChosen.kind = Stop::kBoard;
		MakeBuffer();
	}

	~BenchView() override
	{
		delete fTick;
	}

	void AttachedToWindow() override
	{
		fDesk->Watch(true);
		BMessage tick(kMsgTick);
		fTick = new BMessageRunner(BMessenger(this), &tick, kTick);
	}

	void DetachedFromWindow() override
	{
		EndDrag(fMouse, false);
		delete fTick;
		fTick = NULL;
		fOpenPanel.reset();
		fSavePanel.reset();
		fDesk->Watch(false);
	}

	void FrameResized(float, float) override { MakeBuffer(); Refresh(); }

	void Draw(BRect update) override
	{
		if (!fBuffer)
			return;
		if ((fStale || !fStaleParts.empty()) && fBuffer->Lock()) {
			BRegion region;
			if (fStale)
				region.Set(Bounds());
			else
				for (const BRect& part : fStaleParts)
					region.Include(part);
			fClip = region.Frame();
			fCanvas->ConstrainClippingRegion(&region);
			Paint(fCanvas);
			fCanvas->ConstrainClippingRegion(NULL);
			fCanvas->Sync();
			fBuffer->Unlock();
			fStale = false;
			fStaleParts.clear();
		}
		DrawBitmap(fBuffer.get(), update, update);
	}

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		Refresh();
	}

	void MessageReceived(BMessage* message) override
	{
		int32 id = 0;
		int64 pedal = 0;
		const char* name = "";
		float x = 0;
		float y = 0;
		switch (message->what) {
			case kMsgTick:
				Tick();
				return;
			case kMsgDo:
				if (message->FindInt32("id", &id) == B_OK
					&& message->FindInt64("pedal", &pedal) == B_OK)
					Do(id, (uint64_t)pedal);
				return;
			case kMsgChoose:
			{
				int32 choice = 0;
				if (message->FindInt64("pedal", &pedal) == B_OK
					&& message->FindInt32("id", &id) == B_OK
					&& message->FindInt32("choice", &choice) == B_OK)
					Choose({ (uint64_t)pedal, id }, choice);
				return;
			}
			case kMsgSwitch:
				if (message->FindInt32("id", &id) == B_OK)
					if (const Control* control = FindControl({ 0, id }))
						Set(*control, control->value > 0.5f ? 0 : 1);
				return;
			case kMsgAdd:
				if (message->FindString("name", &name) == B_OK
					&& message->FindFloat("x", &x) == B_OK
					&& message->FindFloat("y", &y) == B_OK) {
					if (message->FindInt32("id", &id) == B_OK && id != 0)
						fDesk->AddToEnd(name, x, y);
					else
						fDesk->Add(name, x, y);
				}
				return;
			case kMsgInsert:
				if (message->FindString("name", &name) == B_OK
					&& message->FindFloat("x", &x) == B_OK
					&& message->FindFloat("y", &y) == B_OK)
					fDesk->Insert(CableIn(message), name, x, y);
				return;
			case kMsgReplace:
				if (message->FindString("name", &name) == B_OK
					&& message->FindInt64("pedal", &pedal) == B_OK)
					fDesk->Replace((uint64_t)pedal, name);
				return;
			case kMsgPick:
				if (message->FindInt32("id", &id) == B_OK
					&& message->FindInt64("pedal", &pedal) == B_OK) {
					fDesk->PickMenu((uint64_t)pedal, id);
					fSheet = kNoSheet;
					ReadLater();
				}
				return;
			case kMsgCut:
				fDesk->Disconnect(CableIn(message));
				fHost->MakeDirty();
				return;
			case kMsgJoin:
				fDesk->Connect(CableIn(message));
				fHost->MakeDirty();
				return;
			case kMsgPreset:
				if (message->FindString("path", &name) == B_OK)
					fDesk->OpenPreset(std::string(name));
				else if (message->FindInt32("id", &id) == B_OK)
					fDesk->OpenPreset(id);
				fPicked.clear();
				return;
			case B_REFS_RECEIVED:
			{
				entry_ref ref;
				if (message->FindRef("refs", &ref) != B_OK)
					return;
				Opened(BPath(&ref).Path());
				return;
			}
			case B_SAVE_REQUESTED:
			{
				entry_ref folder;
				if (message->FindRef("directory", &folder) != B_OK
					|| message->FindString("name", &name) != B_OK)
					return;
				BPath path(&folder);
				if (path.Append(name) == B_OK)
					fDesk->SavePreset(path.Path());
				return;
			}
			case B_CANCEL:
				if (fPedalAsks)
					Opened("");
				return;
			case B_MOUSE_WHEEL_CHANGED:
			{
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				if (fDrag == kNoDrag
					&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
					&& delta != 0)
					Move(StopAt(where), delta > 0 ? -1 : 1);
				return;
			}
		}
		BView::MessageReceived(message);
	}

	void KeyDown(const char* bytes, int32 count) override
	{
		switch (bytes[0]) {
			case B_TAB:
			{
				const std::vector<Stop> stops = Stops();
				const int size = (int)stops.size();
				int at = (int)(std::find(stops.begin(), stops.end(), fChosen)
					- stops.begin());
				if (at == size)
					at = size - 1;
				ChooseStop(stops[(size_t)((at + (Fine() ? size - 1 : 1)) % size)]);
				return;
			}
			case B_PAGE_UP:
			case B_PAGE_DOWN:
				if (!SheetIsOpen())
					NextPedal(bytes[0] == B_PAGE_DOWN);
				return;
			case B_ENTER:
				if (fChosen.kind == Stop::kPedal) {
					const Pedal* pedal = Find(fChosen.pedal);
					if (pedal != nullptr)
						OpenPedal(*pedal, FrameOf(*pedal));
					return;
				}
				Press(fChosen);
				return;
			case B_SPACE:
				if (fChosen.kind == Stop::kPedal) {
					TurnOn(fChosen.pedal);
					return;
				}
				Press(fChosen);
				return;
			case B_ESCAPE:
				if (!SheetIsOpen())
					break;
				CloseSheet();
				return;
			case B_DELETE:
				if (SheetIsOpen() || fPicked.empty())
					break;
				Do(kDoRemove, *fPicked.begin());
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
			{
				const char key = bytes[0];
				if (fChosen.kind != Stop::kPedal) {
					Move(fChosen, key == B_UP_ARROW || key == B_RIGHT_ARROW ? 1 : -1);
					return;
				}
				const float step = Fine() ? 1 : 10;
				Carry(key == B_RIGHT_ARROW ? step : key == B_LEFT_ARROW ? -step : 0,
					key == B_DOWN_ARROW ? step : key == B_UP_ARROW ? -step : 0);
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
		if (fDrag != kNoDrag)
			return;
		if (!IsFocus())
			MakeFocus(true);
		fMouse = where;
		const Stop stop = StopAt(where);
		const bool second = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
		if (SheetIsOpen() && (stop.kind == Stop::kNone || fSheet != kNoSheet)) {
			CloseSheet();
			return;
		}
		if (stop.kind == Stop::kNone || stop.kind == Stop::kSheet)
			return;
		if (stop.kind != Stop::kCable && stop.kind != Stop::kIn
			&& stop.kind != Stop::kOut)
			fChosen = stop;
		Refresh();

		const Pedal* pedal = Find(stop.pedal);
		if (second) {
			if (stop.kind == Stop::kBoard)
				OpenAdd(BRect(where, where), where, false);
			else if (stop.kind == Stop::kCable)
				OpenCable(stop.number, where);
			else if (pedal != nullptr && !SheetIsOpen()) {
				if (!fPicked.contains(pedal->id))
					fPicked = { pedal->id };
				OpenPedal(*pedal, BRect(where, where));
			}
			return;
		}
		if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0)
			return;

		switch (stop.kind) {
			case Stop::kBoard:
				fPicked.clear();
				if (clicks == 2)
					OpenAdd(BRect(where, where), where, false);
				else
					StartDrag(kDragLasso);
				return;
			case Stop::kCable:
				OpenCable(stop.number, where);
				return;
			case Stop::kPedal:
				if (Fine()) {
					if (!fPicked.erase(stop.pedal))
						fPicked.insert(stop.pedal);
				} else if (!fPicked.contains(stop.pedal))
					fPicked = { stop.pedal };
				if (fPicked.contains(stop.pedal))
					StartDrag(kDragPedals);
				return;
			case Stop::kIn:
			case Stop::kOut:
				StartCable(stop);
				return;
			case Stop::kBar:
			case Stop::kControl:
			{
				const Control* control = ControlAt(stop);
				if (control == nullptr || control->kind != Control::kKnob)
					break;
				if (!control->enabled)
					return;
				if (clicks == 2) {
					Set(*control, control->normal);
					return;
				}
				fDragKey = control->key;
				fDragHost = control->host;
				fDragValue = ValueOf(*control);
				fDesk->Begin(fDragKey);
				fHost->Begin(fDragHost);
				StartDrag(kDragKnob);
				return;
			}
			default:
				break;
		}
		Press(stop);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		if (fDrag == kNoDrag) {
			fMouse = where;
			const bool away = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW;
			const Stop now = away ? Stop() : StopAt(where);
			if (now == fHover)
				return;
			fHover = now;
			Refresh();
			return;
		}
		const BPoint way(where.x - fMouse.x, where.y - fMouse.y);
		fMouse = where;
		switch (fDrag) {
			case kDragKnob:
				fDragValue = std::clamp(fDragValue - way.y / kDragLength
					* (Fine() ? 0.1f : 1), 0.0f, 1.0f);
				Turn(fDragKey, fDragHost, fDragValue);
				break;
			case kDragPedals:
				if (!fMoved && Distance(where, fDragFrom) < 3) {
					fMouse = fDragFrom;
					return;
				}
				fMoved = true;
				Carry(way.x / fScale, way.y / fScale);
				break;
			default:
				Refresh();
		}
	}

	void MouseUp(BPoint where) override { EndDrag(where, true); }

private:
	enum Drag { kNoDrag, kDragKnob, kDragPedals, kDragCable, kDragLasso };
	enum Sheet { kNoSheet, kCredits, kAbout };

	// What the window has asked for and is not in the picture yet.
	struct Echo {
		ControlKey	key;
		float		value;
		uint64_t	asked;
	};
	struct Moving {
		uint64_t	pedal;
		float		x;
		float		y;
		uint64_t	asked;
	};

	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }

	// The picture.

	const Pedal* Find(uint64_t id) const
	{
		for (const Pedal& pedal : fPicture->pedals)
			if (pedal.id == id && id != 0)
				return &pedal;
		return nullptr;
	}

	const Control* FindControl(const ControlKey& key) const
	{
		if (key.pedal == 0) {
			for (const Control& control : fPicture->globals)
				if (control.key == key)
					return &control;
			return nullptr;
		}
		if (key.pedal == fPicture->partsOf)
			for (const Control& control : fPicture->parts)
				if (control.key == key)
					return &control;
		if (const Pedal* pedal = Find(key.pedal))
			for (const Control& control : pedal->controls)
				if (control.key == key)
					return &control;
		return nullptr;
	}

	const Control* ControlAt(const Stop& stop) const
	{
		if (stop.kind == Stop::kControl)
			return FindControl({ stop.pedal, stop.number });
		if (stop.kind != Stop::kBar)
			return nullptr;
		const std::vector<Cell> cells = Cells();
		if (stop.number >= (int)cells.size())
			return nullptr;
		const int global = cells[(size_t)stop.number].global;
		return global < 0 ? nullptr : &fPicture->globals[(size_t)global];
	}

	float ValueOf(const Control& control) const
	{
		for (const Echo& echo : fEchos)
			if (echo.key == control.key)
				return echo.value;
		return control.value;
	}

	bool SheetIsOpen() const { return fSheet != kNoSheet || fPicture->partsOf != 0; }

	// Where things are.

	BRect Bench() const
	{
		return BRect(0, kBarHeight, Bounds().right, Bounds().bottom - kTipHeight);
	}

	BRect FrameOf(const Pedal& pedal) const
	{
		float x = pedal.x;
		float y = pedal.y;
		for (const Moving& moving : fMoving)
			if (moving.pedal == pedal.id) {
				x = moving.x;
				y = moving.y;
			}
		const BRect bench = Bench();
		const float width = (pedal.fixed ? kEndWidth : kPedalWidth) * fScale;
		const float height = kPedalHeight * fScale;
		const float left = roundf(std::clamp(bench.left + x * bench.Width(),
			bench.left + 2, std::max(bench.right - width - 2, bench.left + 2)));
		const float top = roundf(std::clamp(bench.top + y * bench.Height(),
			bench.top + 2, std::max(bench.bottom - height - 2, bench.top + 2)));
		return BRect(left, top, left + roundf(width), top + roundf(height));
	}

	static BPoint PortAt(BRect frame, int number, int count, bool in)
	{
		return BPoint(in ? frame.left : frame.right, roundf(frame.top
			+ frame.Height() * (float)(number + 1) / (float)(count + 1)));
	}

	bool EndsOf(const Cable& cable, BPoint& from, BPoint& to) const
	{
		const Pedal* start = Find(cable.from);
		const Pedal* end = Find(cable.to);
		if (start == nullptr || end == nullptr)
			return false;
		from = PortAt(FrameOf(*start), cable.out, (int)start->out.size(), false);
		to = PortAt(FrameOf(*end), cable.in, (int)end->in.size(), true);
		return true;
	}

	// A cable hangs, and leaves and arrives sideways.
	std::vector<BPoint> CurveOf(BPoint from, BPoint to) const
	{
		const float reach = std::clamp(fabsf(to.x - from.x) * 0.5f, 28 * fScale,
			110 * fScale);
		const float hang = std::min(Distance(from, to) * 0.12f, 30 * fScale);
		const BPoint a(from.x + reach, from.y + hang);
		const BPoint b(to.x - reach, to.y + hang);
		std::vector<BPoint> points;
		for (int i = 0; i <= kCurve; i++) {
			const float t = (float)i / kCurve;
			const float s = 1 - t;
			points.push_back(BPoint(
				s * s * s * from.x + 3 * s * s * t * a.x + 3 * s * t * t * b.x
					+ t * t * t * to.x,
				s * s * s * from.y + 3 * s * s * t * a.y + 3 * s * t * t * b.y
					+ t * t * t * to.y));
		}
		return points;
	}

	int CableAt(BPoint where) const
	{
		for (size_t i = 0; i < fPicture->cables.size(); i++) {
			BPoint from;
			BPoint to;
			if (!EndsOf(fPicture->cables[i], from, to))
				continue;
			const std::vector<BPoint> points = CurveOf(from, to);
			for (size_t k = 1; k < points.size(); k++) {
				const BPoint line(points[k].x - points[k - 1].x,
					points[k].y - points[k - 1].y);
				const float length = line.x * line.x + line.y * line.y;
				const float at = length < 0.01f ? 0 : std::clamp(
					((where.x - points[k - 1].x) * line.x
						+ (where.y - points[k - 1].y) * line.y) / length, 0.0f, 1.0f);
				if (Distance(where, BPoint(points[k - 1].x + line.x * at,
						points[k - 1].y + line.y * at)) <= kCableReach)
					return (int)i;
			}
		}
		return -1;
	}

	std::vector<Cell> Cells() const
	{
		std::vector<Cell> cells;
		float x = 6;
		const auto add = [&](int what, const char* label, float width, const char* tip) {
			cells.push_back({ what, label, tip, x, x + width - 2, -1 });
			x += width;
		};
		add(kDoBypass, "Power", 44, "Turns the whole board on or off.");
		add(kDoPreset, "Preset", 166, "Opens or saves a board.");
		add(kDoUndo, "Undo", 48, "Takes back what was done last.");
		add(kDoRedo, "Redo", 48, "Does again what was taken back.");
		add(kDoAdd, "Add pedal", 82, "Puts a pedal at the end of the chain, before the "
			"output. A right click on the board puts one there without cables.");
		if (fPicture->globals.size() >= kQualities)
			add(kDoQuality, "Oversampling", 88, "More of it makes distortion cleaner, "
				"and takes more of the processor. A mixdown can have its own.");
		const float end = Bounds().right - 38;
		const float width = (end - x)
			/ std::max((float)fPicture->globals.size() - kQualities, 1.0f);
		for (size_t i = kQualities; i < fPicture->globals.size(); i++) {
			cells.push_back({ kDoGlobal, fPicture->globals[i].name.c_str(), "",
				roundf(x), roundf(x + width) - 2, (int)i });
			x += width;
		}
		x = end;
		add(kDoCredits, "i", 32, "Who made this.");
		return cells;
	}

	BRect PowerOf(BRect frame) const
	{
		return BRect(frame.left + 9 * fScale, frame.top + 7 * fScale,
			frame.left + 27 * fScale, frame.top + 25 * fScale);
	}
	BRect MoreOf(BRect frame) const
	{
		return BRect(frame.right - 29 * fScale, frame.top + 6 * fScale,
			frame.right - 9 * fScale, frame.top + 26 * fScale);
	}
	BRect LearnOf(BRect face) const
	{
		return BRect(face.right - 54 * fScale, face.top + 5 * fScale,
			face.right - 6 * fScale, face.top + 23 * fScale);
	}

	// The circuit parts, over the board.
	int PartsInRow() const
	{
		const int most = (int)((Bounds().Width() - 60) / kPartWidth);
		const int count = (int)fPicture->parts.size();
		return std::clamp(count, 1, std::min(most, count > 18 ? 9 : 6));
	}
	BRect SheetBox() const
	{
		const int across = PartsInRow();
		const int rows = ((int)fPicture->parts.size() + across - 1) / across;
		const float width = std::max(across * kPartWidth + 24, 430.0f);
		const float height = rows * kPartHeight + 72;
		const BRect bench = Bench();
		const float left = roundf((bench.left + bench.right - width) / 2);
		const float top = roundf(std::max(bench.top + 2,
			(bench.top + bench.bottom - height) / 2));
		return BRect(left, top, left + width, top + height);
	}
	BRect PartBox(int number) const
	{
		const BRect sheet = SheetBox();
		const int across = PartsInRow();
		const float left = (sheet.left + sheet.right - across * kPartWidth) / 2
			+ (number % across) * kPartWidth;
		const float top = sheet.top + 62 + (number / across) * kPartHeight;
		return BRect(left, top, left + kPartWidth, top + kPartHeight);
	}
	BRect CloseBox() const
	{
		const BRect sheet = SheetBox();
		return BRect(sheet.right - 72, sheet.top + 10, sheet.right - 12, sheet.top + 34);
	}
	BRect NormalBox() const
	{
		const BRect sheet = SheetBox();
		return BRect(sheet.right - 172, sheet.top + 10, sheet.right - 80,
			sheet.top + 34);
	}

	std::vector<Stop> Stops() const
	{
		std::vector<Stop> stops;
		if (SheetIsOpen()) {
			for (const Control& part : fPicture->parts)
				stops.push_back({ Stop::kControl, part.key.pedal, part.key.number });
			stops.push_back({ Stop::kNormal, 0, 0 });
			stops.push_back({ Stop::kClose, 0, 0 });
			return stops;
		}
		const std::vector<Cell> cells = Cells();
		for (int i = 0; i < (int)cells.size(); i++)
			stops.push_back({ Stop::kBar, 0, i });
		stops.push_back({ Stop::kBoard, 0, 0 });
		for (const Pedal& pedal : fPicture->pedals) {
			stops.push_back({ Stop::kPedal, pedal.id, 0 });
			if (pedal.face == Pedal::kMidi)
				stops.push_back({ Stop::kLearn, pedal.id, 0 });
			for (const Control& control : pedal.controls)
				if (control.enabled)
					stops.push_back({ Stop::kControl, pedal.id, control.key.number });
		}
		return stops;
	}

	Stop StopAt(BPoint at) const
	{
		if (fSheet != kNoSheet)
			return Stop();
		if (fPicture->partsOf != 0) {
			if (CloseBox().Contains(at))
				return { Stop::kClose, 0, 0 };
			if (NormalBox().Contains(at))
				return { Stop::kNormal, 0, 0 };
			for (int i = 0; i < (int)fPicture->parts.size(); i++)
				if (PartBox(i).Contains(at))
					return { Stop::kControl, fPicture->partsOf,
						fPicture->parts[(size_t)i].key.number };
			return SheetBox().Contains(at) ? Stop { Stop::kSheet, 0, 0 } : Stop();
		}
		if (at.y < kBarHeight) {
			const std::vector<Cell> cells = Cells();
			for (int i = 0; i < (int)cells.size(); i++)
				if (at.x >= cells[(size_t)i].left && at.x <= cells[(size_t)i].right)
					return { Stop::kBar, 0, i };
			return Stop();
		}
		if (!Bench().Contains(at))
			return Stop();
		for (auto it = fPicture->pedals.rbegin(); it != fPicture->pedals.rend(); ++it) {
			const Pedal& pedal = *it;
			const BRect frame = FrameOf(pedal);
			for (const bool in : { true, false }) {
				const int count = (int)(in ? pedal.in : pedal.out).size();
				for (int i = 0; i < count; i++)
					if (Distance(at, PortAt(frame, i, count, in)) <= kPortReach * fScale)
						return { in ? Stop::kIn : Stop::kOut, pedal.id, i };
			}
			if (!frame.Contains(at))
				continue;
			if (!pedal.fixed && PowerOf(frame).Contains(at))
				return { Stop::kPower, pedal.id, 0 };
			if (!pedal.fixed && MoreOf(frame).Contains(at))
				return { Stop::kMore, pedal.id, 0 };
			BRect face;
			for (const Place& place : PlaceControls(pedal, frame, fScale, face))
				if (place.box.Contains(at))
					return { Stop::kControl, pedal.id, place.control->key.number };
			if (pedal.face == Pedal::kMidi && LearnOf(face).Contains(at))
				return { Stop::kLearn, pedal.id, 0 };
			return { Stop::kPedal, pedal.id, 0 };
		}
		const int cable = CableAt(at);
		if (cable >= 0)
			return { Stop::kCable, 0, cable };
		return { Stop::kBoard, 0, 0 };
	}

	// Where a new pedal hides least, close to a place.
	BPoint FreePlace(BPoint middle) const
	{
		const BRect bench = Bench();
		const float width = kPedalWidth * fScale;
		const float height = kPedalHeight * fScale;
		const BPoint wish(std::clamp(middle.x - width / 2, bench.left,
				bench.right - width),
			std::clamp(middle.y - height / 2, bench.top, bench.bottom - height));
		BPoint best = wish;
		float least = INFINITY;
		// The place itself is the row before the first.
		for (int row = -1; row <= 16; row++)
			for (int column = 0; column <= (row < 0 ? 0 : 24); column++) {
				const BPoint at = row < 0 ? wish
					: BPoint(bench.left + (bench.Width() - width) * column / 24,
						bench.top + (bench.Height() - height) * row / 16);
				const BRect box(at.x, at.y, at.x + width, at.y + height);
				float cost = Distance(BPoint(at.x + width / 2, at.y + height / 2),
					middle);
				for (const Pedal& pedal : fPicture->pedals) {
					const BRect both = box & FrameOf(pedal).InsetByCopy(-10, -4);
					if (both.IsValid())
						cost += both.Width() * both.Height() * 0.1f;
				}
				if (cost < least) {
					least = cost;
					best = at;
				}
			}
		return Part(best);
	}

	// To the right of the last pedal, or in a new row below it.
	BPoint NextPlace() const
	{
		const BRect bench = Bench();
		const float width = kPedalWidth * fScale;
		const float height = kPedalHeight * fScale;
		const float gap = 24 * fScale;
		const Pedal* last = nullptr;
		for (const Cable& cable : fPicture->cables)
			if (fPicture->pedals.size() > 1 && cable.to == fPicture->pedals[1].id)
				last = Find(cable.from);
		if (last == nullptr)
			return FreePlace(BPoint((bench.left + bench.right) / 2,
				(bench.top + bench.bottom) / 2));
		const float start = kEndWidth * fScale + gap;
		const BRect frame = FrameOf(*last);
		BPoint middle(frame.right + gap + width / 2, (frame.top + frame.bottom) / 2);
		if (middle.x + width / 2 > bench.right - start + gap) {
			middle.x = bench.left + start + width / 2;
			middle.y += height + 6 * fScale;
			if (middle.y + height / 2 > bench.bottom)
				middle.y = bench.top + height / 2;
		}
		return FreePlace(middle);
	}

	// Of a pedal's left top corner, as the board keeps it.
	BPoint Part(BPoint corner) const
	{
		const BRect bench = Bench();
		return BPoint(std::clamp((corner.x - bench.left) / bench.Width(), 0.0f, 0.9f),
			std::clamp((corner.y - bench.top) / bench.Height(), 0.0f, 0.9f));
	}

	// Doing.

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void ChooseStop(const Stop& stop)
	{
		fChosen = stop;
		fPicked.clear();
		if (stop.kind == Stop::kPedal)
			fPicked.insert(stop.pedal);
		// Until the mouse moves again.
		fHover = Stop();
		Refresh();
	}

	// From the left to the right.
	void NextPedal(bool forward)
	{
		std::vector<const Pedal*> pedals;
		for (const Pedal& pedal : fPicture->pedals)
			pedals.push_back(&pedal);
		if (pedals.empty())
			return;
		std::stable_sort(pedals.begin(), pedals.end(),
			[this](const Pedal* a, const Pedal* b) {
				return FrameOf(*a).left < FrameOf(*b).left;
			});
		const int size = (int)pedals.size();
		int at = forward ? -1 : size;
		for (int i = 0; i < size; i++)
			if (pedals[(size_t)i]->id == fChosen.pedal)
				at = i;
		ChooseStop({ Stop::kPedal,
			pedals[(size_t)((at + (forward ? 1 : -1) + size) % size)]->id, 0 });
	}

	void Remember(const ControlKey& key, float value)
	{
		std::erase_if(fEchos, [&key](const Echo& echo) { return echo.key == key; });
		fEchos.push_back({ key, value, fDesk->Asked() });
		Refresh();
	}

	// The board and the host both get to know it.
	void Turn(const ControlKey& key, int host, float value)
	{
		fDesk->Turn(key, value);
		fHost->Turn(host, value);
		if (host < 0)
			fHost->MakeDirty();
		Remember(key, value);
	}

	void Set(const Control& control, float value)
	{
		const ControlKey key = control.key;
		const int host = control.host;
		fDesk->Begin(key);
		fHost->Begin(host);
		Turn(key, host, value);
		fDesk->End(key);
		fHost->End(host);
	}

	void Choose(const ControlKey& key, int choice)
	{
		const Control* control = FindControl(key);
		if (control == nullptr || choice < 0 || choice >= (int)control->choices.size())
			return;
		fDesk->Choose(key, choice);
		if (control->host >= 0 && control->choices.size() > 1)
			fHost->Set(control->host, (float)choice
				/ (float)(control->choices.size() - 1));
		else
			fHost->MakeDirty();
	}

	void TurnOn(uint64_t id)
	{
		const Pedal* pedal = Find(id);
		if (pedal == nullptr || pedal->fixed)
			return;
		fDesk->TurnOn(id, !pedal->on);
		fHost->Set(pedal->host, pedal->on ? 0 : 1);
	}

	// One step of the wheel or an arrow key.
	void Move(const Stop& stop, int way)
	{
		const Control* control = ControlAt(stop);
		if (control == nullptr || !control->enabled)
			return;
		if (control->kind == Control::kKnob)
			Set(*control, std::clamp(ValueOf(*control) + way * (Fine() ? 0.002f : 0.02f),
				0.0f, 1.0f));
		else if (control->kind == Control::kMenu) {
			const int choice = control->choice - way;
			// The last one of these asks for a file.
			const int most = (int)control->choices.size()
				- (control->choices.back().ends_with("\u2026") ? 1 : 0);
			if (choice >= 0 && choice < most)
				Choose(control->key, choice);
		}
	}

	// A click, or the space bar.
	void Press(const Stop& stop)
	{
		switch (stop.kind) {
			case Stop::kBar:
			{
				const std::vector<Cell> cells = Cells();
				if (stop.number >= (int)cells.size())
					return;
				const Cell& cell = cells[(size_t)stop.number];
				const BRect box(cell.left, 4, cell.right, kBarHeight - 4);
				if (cell.global >= 0)
					PressControl(fPicture->globals[(size_t)cell.global], box);
				else if (cell.what == kDoPreset)
					OpenPresets(box);
				else if (cell.what == kDoAdd)
					OpenAdd(box, BPoint(), true);
				else if (cell.what == kDoQuality)
					OpenQuality(box);
				else
					Do(cell.what, 0);
				return;
			}
			case Stop::kBoard:
			{
				const BRect bench = Bench();
				const BPoint middle((bench.left + bench.right) / 2,
					(bench.top + bench.bottom) / 2);
				OpenAdd(BRect(middle, middle), middle, false);
				return;
			}
			case Stop::kPower:
				TurnOn(stop.pedal);
				return;
			case Stop::kMore:
				if (const Pedal* pedal = Find(stop.pedal)) {
					if (!fPicked.contains(pedal->id))
						fPicked = { pedal->id };
					OpenPedal(*pedal, MoreOf(FrameOf(*pedal)));
				}
				return;
			case Stop::kLearn:
				if (const Pedal* pedal = Find(stop.pedal))
					fDesk->Learn(stop.pedal, !pedal->faceOn);
				return;
			case Stop::kControl:
			{
				const Control* control = ControlAt(stop);
				const Pedal* pedal = Find(stop.pedal);
				if (control == nullptr || pedal == nullptr || SheetIsOpen())
					return;
				BRect face;
				for (const Place& place : PlaceControls(*pedal, FrameOf(*pedal), fScale,
						face))
					if (place.control->key == control->key)
						PressControl(*control, place.box);
				return;
			}
			case Stop::kNormal:
				for (const Control& part : fPicture->parts)
					if (part.value != part.normal)
						Set(part, part.normal);
				return;
			case Stop::kClose:
				CloseSheet();
				return;
			default:
				return;
		}
	}

	void PressControl(const Control& control, BRect box)
	{
		if (!control.enabled)
			return;
		if (control.kind == Control::kSwitch)
			Set(control, control.value > 0.5f ? 0 : 1);
		else if (control.kind == Control::kMenu) {
			BPopUpMenu* menu = new BPopUpMenu(control.name.c_str(), false, false);
			AddChoices(menu, control);
			Open(menu, box);
		}
	}

	void Do(int what, uint64_t id)
	{
		const Pedal* pedal = Find(id);
		switch (what) {
			case kDoBypass:
				fHost->Set(0, fBypass ? 0 : 1);
				fBypass = !fBypass;
				break;
			case kDoUndo:
				fDesk->Undo();
				ReadLater();
				break;
			case kDoRedo:
				fDesk->Redo();
				ReadLater();
				break;
			case kDoCredits:
				fSheet = kCredits;
				break;
			case kDoAbout:
				fInfo = fDesk->InfoOf(id);
				fSheet = kAbout;
				break;
			case kDoTurnOn:
				TurnOn(id);
				break;
			case kDoDuplicate:
				fDesk->Duplicate(id);
				break;
			case kDoTakeOut:
				fDesk->Replace(id, "");
				fPicked.clear();
				break;
			case kDoRemove:
			{
				std::vector<uint64_t> gone;
				if (!fPicked.contains(id))
					fPicked = { id };
				for (const uint64_t one : fPicked)
					if (const Pedal* other = Find(one); other != nullptr && !other->fixed)
						gone.push_back(one);
				fDesk->Remove(gone);
				fPicked.clear();
				fChosen = { Stop::kBoard, 0, 0 };
				break;
			}
			case kDoClear:
			{
				std::vector<uint64_t> gone;
				for (const Pedal& one : fPicture->pedals)
					if (!one.fixed)
						gone.push_back(one.id);
				fDesk->Remove(gone);
				if (fPicture->pedals.size() > 1)
					fDesk->Connect({ fPicture->pedals[0].id, 0,
						fPicture->pedals[1].id, 0 });
				fPicked.clear();
				break;
			}
			case kDoOpenPreset:
				AskFile("*.chowpreset", false);
				break;
			case kDoSavePreset:
				AskSave();
				break;
		}
		(void)pedal;
		Refresh();
	}

	void CloseSheet()
	{
		if (fSheet != kNoSheet)
			fSheet = kNoSheet;
		else {
			if (const Pedal* pedal = Find(fPicture->partsOf))
				fChosen = { Stop::kPedal, pedal->id, 0 };
			fDesk->HideParts();
		}
		Refresh();
	}

	// The host's copy of the values, after something that changes many of them.
	void ReadLater()
	{
		fReadAfter = fDesk->Asked();
		fHost->MakeDirty();
	}

	// By dots of a board that is 1000 wide.
	void Carry(float right, float down)
	{
		if (fPicked.empty() && fChosen.kind == Stop::kPedal)
			fPicked.insert(fChosen.pedal);
		const BRect bench = Bench();
		for (const uint64_t id : fPicked) {
			const Pedal* pedal = Find(id);
			if (pedal == nullptr)
				continue;
			Moving now = { id, pedal->x, pedal->y, 0 };
			for (const Moving& moving : fMoving)
				if (moving.pedal == id)
					now = moving;
			now.x = std::clamp(now.x + right * fScale / bench.Width(), 0.0f,
				1 - (pedal->fixed ? kEndWidth : kPedalWidth) * fScale / bench.Width());
			now.y = std::clamp(now.y + down * fScale / bench.Height(), 0.0f,
				1 - kPedalHeight * fScale / bench.Height());
			fDesk->Place(id, now.x, now.y);
			now.asked = fDesk->Asked();
			std::erase_if(fMoving, [id](const Moving& one) { return one.pedal == id; });
			fMoving.push_back(now);
		}
		fHost->MakeDirty();
		Refresh();
	}

	void StartDrag(Drag what)
	{
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = what;
		fDragFrom = fMouse;
		fMoved = false;
	}

	// From a port. An input that has a cable already gives its end away.
	void StartCable(const Stop& port)
	{
		fLoose = port;
		fOld = Cable();
		if (port.kind == Stop::kIn)
			for (const Cable& cable : fPicture->cables)
				if (cable.to == port.pedal && cable.in == port.number) {
					fOld = cable;
					fLoose = { Stop::kOut, cable.from, cable.out };
				}
		StartDrag(kDragCable);
	}

	// What a cable would be if it ended here.
	bool CableTo(const Stop& stop, Cable& cable) const
	{
		if (fLoose.kind == Stop::kOut && stop.kind == Stop::kIn)
			cable = { fLoose.pedal, fLoose.number, stop.pedal, stop.number };
		else if (fLoose.kind == Stop::kIn && stop.kind == Stop::kOut)
			cable = { stop.pedal, stop.number, fLoose.pedal, fLoose.number };
		else
			return false;
		if (cable == fOld)
			return true;
		Picture without = *fPicture;
		std::erase(without.cables, fOld);
		return Desk::Fits(without, cable);
	}

	BRect Lasso() const
	{
		return BRect(std::min(fDragFrom.x, fMouse.x), std::min(fDragFrom.y, fMouse.y),
			std::max(fDragFrom.x, fMouse.x), std::max(fDragFrom.y, fMouse.y));
	}

	void EndDrag(BPoint where, bool good)
	{
		const Drag drag = fDrag;
		fDrag = kNoDrag;
		if (drag == kDragKnob) {
			fDesk->End(fDragKey);
			fHost->End(fDragHost);
		} else if (drag == kDragLasso && good) {
			for (const Pedal& pedal : fPicture->pedals)
				if (Lasso().Intersects(FrameOf(pedal)) && Distance(fDragFrom, where) > 3)
					fPicked.insert(pedal.id);
		} else if (drag == kDragCable && good) {
			const Stop stop = StopAt(where);
			Cable cable;
			const bool fits = CableTo(stop, cable);
			if (fits && cable == fOld)
				;
			else if (stop.kind == Stop::kIn && !fits) {
				Say(Find(stop.pedal) != nullptr
					&& Find(stop.pedal)->in[(size_t)stop.number].used
					? "This input has a cable already. Take that one off first, or use a "
						"Mixer."
					: "The sound would go around in a circle this way.");
			} else {
				if (fOld.from != 0)
					fDesk->Disconnect(fOld);
				if (fits)
					fDesk->Connect(cable);
				if (fits || fOld.from != 0)
					fHost->MakeDirty();
			}
		} else if (drag == kDragPedals && good && fMoved && fPicked.size() == 1)
			DropOnCable(*fPicked.begin());
		if (drag != kNoDrag)
			Refresh();
	}

	// A pedal without cables that is put on a cable goes into it.
	void DropOnCable(uint64_t id)
	{
		const Pedal* pedal = Find(id);
		if (pedal == nullptr || pedal->fixed || pedal->in.empty() || pedal->out.empty())
			return;
		for (const std::vector<Port>* ports : { &pedal->in, &pedal->out })
			for (const Port& port : *ports)
				if (port.used)
					return;
		const BRect middle = FrameOf(*pedal).InsetByCopy(60 * fScale, 30 * fScale);
		for (const Cable& cable : fPicture->cables) {
			BPoint from;
			BPoint to;
			if (!EndsOf(cable, from, to))
				continue;
			for (const BPoint& point : CurveOf(from, to))
				if (middle.Contains(point)) {
					fDesk->PutInto(cable, id);
					fHost->MakeDirty();
					return;
				}
		}
	}

	void Say(const std::string& text)
	{
		fMessage = text;
		fMessageEnd = system_time() + kMessageTime;
		Refresh();
	}

	void Tick()
	{
		const std::string message = fDesk->Message();
		if (!message.empty())
			Say(message);
		if (!fMessage.empty() && system_time() > fMessageEnd) {
			fMessage.clear();
			Refresh();
		}
		const std::string question = fDesk->Question();
		if (!question.empty())
			AskFile(question, true);
		if (fHost->Bypassed() != fBypass) {
			fBypass = !fBypass;
			Refresh();
		}

		const std::shared_ptr<const Picture> now = fDesk->Look();
		if (now == nullptr || now == fPicture)
			return;
		const std::shared_ptr<const Picture> before = fPicture;
		fPicture = now;
		std::erase_if(fEchos, [&](const Echo& echo) {
			return echo.asked <= now->done
				&& !(fDrag == kDragKnob && echo.key == fDragKey);
		});
		std::erase_if(fMoving, [&](const Moving& moving) {
			return moving.asked <= now->done && fDrag != kDragPedals;
		});
		std::erase_if(fPicked, [this](uint64_t id) { return Find(id) == nullptr; });
		if (before->partsOf != now->partsOf) {
			if (now->partsOf != 0)
				fChosen = { Stop::kControl, now->partsOf,
					now->parts.empty() ? 0 : now->parts[0].key.number };
			else if (fChosen.pedal != 0 && Find(fChosen.pedal) == nullptr)
				fChosen = { Stop::kBoard, 0, 0 };
		}
		if (fChosen.pedal != 0 && Find(fChosen.pedal) == nullptr)
			fChosen = { Stop::kBoard, 0, 0 };
		if (fDrag == kDragCable && Find(fLoose.pedal) == nullptr)
			fDrag = kNoDrag;

		fHost->Check();
		if (fReadAfter != 0 && now->done >= fReadAfter) {
			fReadAfter = 0;
			fHost->ReadBoard();
		}
		Compare(*before, *now);
	}

	// A meter or a curve that moves draws only its own pedal again.
	void Compare(const Picture& before, const Picture& now)
	{
		if (before.pedals.size() != now.pedals.size() || before.cables != now.cables
			|| before.globals != now.globals || before.preset != now.preset
			|| before.changed != now.changed || before.undo != now.undo
			|| before.redo != now.redo || before.parts != now.parts
			|| before.partsOf != now.partsOf) {
			Refresh();
			return;
		}
		for (size_t i = 0; i < now.pedals.size(); i++) {
			if (before.pedals[i] == now.pedals[i])
				continue;
			Pedal same = before.pedals[i];
			const Pedal& pedal = now.pedals[i];
			same.faceText = pedal.faceText;
			same.faceValue = pedal.faceValue;
			same.faceOn = pedal.faceOn;
			same.facePoints = pedal.facePoints;
			if (same != pedal || SheetIsOpen()) {
				Refresh();
				return;
			}
			const BRect frame = FrameOf(pedal).InsetByCopy(-12, -12) & Bench();
			fStaleParts.push_back(frame);
			Invalidate(frame);
		}
	}

	// Menus.

	static void AddItem(BMenu* menu, const std::string& label, BMessage* message,
		bool marked = false, bool enabled = true)
	{
		BMenuItem* item = new BMenuItem(label.c_str(), message);
		item->SetMarked(marked);
		item->SetEnabled(enabled);
		menu->AddItem(item);
	}

	static BMessage* DoMessage(int what, uint64_t pedal = 0)
	{
		BMessage* message = new BMessage(kMsgDo);
		message->AddInt32("id", what);
		message->AddInt64("pedal", (int64)pedal);
		return message;
	}

	static void PutCable(BMessage* message, const Cable& cable)
	{
		message->AddInt64("from", (int64)cable.from);
		message->AddInt32("out", cable.out);
		message->AddInt64("to", (int64)cable.to);
		message->AddInt32("in", cable.in);
	}

	static Cable CableIn(const BMessage* message)
	{
		int64 from = 0;
		int64 to = 0;
		int32 out = 0;
		int32 in = 0;
		message->FindInt64("from", &from);
		message->FindInt32("out", &out);
		message->FindInt64("to", &to);
		message->FindInt32("in", &in);
		return { (uint64_t)from, out, (uint64_t)to, in };
	}

	// All pedals that fit, in their groups. The message gets the name.
	template<typename Filter>
	static void AddTypes(BMenu* menu, const BMessage& message, Filter fits)
	{
		BMenu* group = NULL;
		for (const PedalType& type : Desk::Types()) {
			if (!fits(type))
				continue;
			if (group == NULL || type.group != group->Name()) {
				group = new BMenu(type.group.c_str());
				menu->AddItem(group);
			}
			BMessage* add = new BMessage(message);
			add->AddString("name", type.name.c_str());
			AddItem(group, type.name, add);
		}
	}

	void Open(BPopUpMenu* menu, BRect box)
	{
		for (int i = 0; i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
		menu->SetAsyncAutoDestruct(true);
		const BRect place = ConvertToScreen(box);
		menu->Go(place.LeftBottom(), true, true, place, true);
	}

	void Aim(BMenuItem* item)
	{
		item->SetTarget(this);
		BMenu* menu = item->Submenu();
		for (int i = 0; menu != NULL && i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
	}

	static void AddChoices(BMenu* menu, const Control& control)
	{
		const int count = (int)control.choices.size();
		// A long list in pieces.
		const int piece = count > 24 ? 12 : std::max(count, 1);
		for (int first = 0; first < count; first += piece) {
			const int last = std::min(first + piece, count) - 1;
			BMenu* in = menu;
			if (piece < count) {
				in = new BMenu((control.choices[(size_t)first] + " - "
					+ control.choices[(size_t)last]).c_str());
				menu->AddItem(in);
			}
			for (int i = first; i <= last; i++) {
				BMessage* message = new BMessage(kMsgChoose);
				message->AddInt64("pedal", (int64)control.key.pedal);
				message->AddInt32("id", control.key.number);
				message->AddInt32("choice", i);
				AddItem(in, control.choices[(size_t)i], message, i == control.choice);
			}
		}
	}

	// In upstream's order: how much and which filter, the same for a mixdown, and
	// whether a mixdown takes the first two.
	void OpenQuality(BRect box)
	{
		static const char* const kNames[] = { "Playing", "Filter", "Mixdown",
			"Mixdown filter" };
		const std::vector<Control>& all = fPicture->globals;
		BPopUpMenu* menu = new BPopUpMenu("oversampling", false, false);
		const Control& same = all[kQualities - 1];
		for (int i = 0; i < kQualities - 1; i++) {
			BMenu* choices = new BMenu(kNames[i]);
			AddChoices(choices, all[(size_t)i]);
			menu->AddItem(choices);
			choices->Superitem()->SetEnabled(i < 2 || same.value < 0.5f);
		}
		BMessage* message = new BMessage(kMsgSwitch);
		message->AddInt32("id", same.key.number);
		AddItem(menu, "Mixdown as playing", message, same.value > 0.5f);
		Open(menu, box);
	}

	void OpenAdd(BRect box, BPoint middle, bool toEnd)
	{
		BPopUpMenu* menu = new BPopUpMenu("add", false, false);
		BMessage message(kMsgAdd);
		const BPoint at = toEnd ? NextPlace()
			: Part(BPoint(middle.x - kPedalWidth * fScale / 2,
				middle.y - kPedalHeight * fScale / 2));
		message.AddFloat("x", at.x);
		message.AddFloat("y", at.y);
		message.AddInt32("id", toEnd);
		AddTypes(menu, message, [](const PedalType&) { return true; });
		if (!toEnd && fPicture->pedals.size() > 2) {
			menu->AddSeparatorItem();
			AddItem(menu, "Remove all pedals", DoMessage(kDoClear));
		}
		Open(menu, box);
	}

	void OpenCable(int number, BPoint where)
	{
		if (number < 0 || number >= (int)fPicture->cables.size())
			return;
		const Cable& cable = fPicture->cables[(size_t)number];
		BPopUpMenu* menu = new BPopUpMenu("cable", false, false);
		BMenu* insert = new BMenu("Insert pedal");
		BMessage message(kMsgInsert);
		PutCable(&message, cable);
		const BPoint at = FreePlace(where);
		message.AddFloat("x", at.x);
		message.AddFloat("y", at.y);
		AddTypes(insert, message, [](const PedalType& type) {
			return type.in > 0 && type.out > 0;
		});
		menu->AddItem(insert);
		BMessage* cut = new BMessage(kMsgCut);
		PutCable(cut, cable);
		AddItem(menu, "Remove cable", cut);
		Open(menu, BRect(where, where));
	}

	static void AddOptions(BMenu* menu, const std::vector<MenuItem>& items,
		uint64_t pedal)
	{
		for (const MenuItem& item : items) {
			if (!item.items.empty()) {
				BMenu* more = new BMenu(item.name.c_str());
				AddOptions(more, item.items, pedal);
				menu->AddItem(more);
			} else if (item.id == 0 && item.name.empty()) {
				menu->AddSeparatorItem();
			} else {
				BMessage* message = new BMessage(kMsgPick);
				message->AddInt64("pedal", (int64)pedal);
				message->AddInt32("id", item.id);
				AddItem(menu, item.name, message, item.marked,
					item.enabled && item.id != 0);
			}
		}
	}

	std::string PortName(const Pedal& pedal, bool in, int number) const
	{
		const std::vector<Port>& ports = in ? pedal.in : pedal.out;
		return ports.size() < 2 ? pedal.name
			: pedal.name + ": " + ports[(size_t)number].about;
	}

	void OpenPedal(const Pedal& pedal, BRect box)
	{
		BPopUpMenu* menu = new BPopUpMenu("pedal", false, false);
		if (!pedal.fixed) {
			AddOptions(menu, fDesk->MenuOf(pedal.id), pedal.id);
			AddItem(menu, "On", DoMessage(kDoTurnOn, pedal.id), pedal.on);
		}

		// The cables without a mouse.
		BMenu* join = new BMenu("Connect to");
		for (int out = 0; out < (int)pedal.out.size(); out++) {
			BMenu* in = join;
			if (pedal.out.size() > 1) {
				in = new BMenu(pedal.out[(size_t)out].about.c_str());
				join->AddItem(in);
			}
			for (const Pedal& other : fPicture->pedals)
				for (int port = 0; port < (int)other.in.size(); port++) {
					const Cable cable = { pedal.id, out, other.id, port };
					if (!Desk::Fits(*fPicture, cable))
						continue;
					BMessage* message = new BMessage(kMsgJoin);
					PutCable(message, cable);
					AddItem(in, PortName(other, true, port), message);
				}
		}
		BMenu* cut = new BMenu("Disconnect from");
		for (const Cable& cable : fPicture->cables) {
			if (cable.from != pedal.id && cable.to != pedal.id)
				continue;
			const bool out = cable.from == pedal.id;
			const Pedal* other = Find(out ? cable.to : cable.from);
			if (other == nullptr)
				continue;
			BMessage* message = new BMessage(kMsgCut);
			PutCable(message, cable);
			AddItem(cut, PortName(*other, out, out ? cable.in : cable.out), message);
		}
		for (BMenu* cables : { join, cut }) {
			const bool any = cables->CountItems() > 0;
			menu->AddItem(cables);
			cables->Superitem()->SetEnabled(any);
		}

		if (!pedal.fixed) {
			BMenu* replace = new BMenu("Replace with");
			BMessage message(kMsgReplace);
			message.AddInt64("pedal", (int64)pedal.id);
			AddTypes(replace, message, [&pedal](const PedalType& type) {
				return type.in == (int)pedal.in.size() && type.name != pedal.name
					&& type.out == (int)pedal.out.size();
			});
			const bool any = replace->CountItems() > 0;
			menu->AddItem(replace);
			replace->Superitem()->SetEnabled(any);
			menu->AddSeparatorItem();
			AddItem(menu, "Duplicate", DoMessage(kDoDuplicate, pedal.id));
			if (!pedal.in.empty() && !pedal.out.empty()
				&& pedal.in[0].kind == Port::kAudio && pedal.out[0].kind == Port::kAudio
				&& (pedal.out.size() == 1 || pedal.out[1].kind != Port::kAudio))
				AddItem(menu, "Take out of the chain", DoMessage(kDoTakeOut, pedal.id));
			AddItem(menu, fPicked.size() > 1 ? "Remove the chosen pedals" : "Remove",
				DoMessage(kDoRemove, pedal.id));
			menu->AddSeparatorItem();
			AddItem(menu, "About this pedal", DoMessage(kDoAbout, pedal.id));
		}
		Open(menu, box);
	}

	void OpenPresets(BRect box)
	{
		BPopUpMenu* menu = new BPopUpMenu("preset", false, false);
		const std::vector<PresetName> presets = fDesk->Presets();
		std::vector<BMenu*> groups;
		for (size_t i = 0; i < presets.size(); i++) {
			BMenu* in = menu;
			if (!presets[i].group.empty()) {
				const auto it = std::find_if(groups.begin(), groups.end(),
					[&](BMenu* group) { return presets[i].group == group->Name(); });
				if (it != groups.end())
					in = *it;
				else {
					in = new BMenu(presets[i].group.c_str());
					menu->AddItem(in);
					groups.push_back(in);
				}
			}
			BMessage* message = new BMessage(kMsgPreset);
			message->AddInt32("id", (int32)i);
			AddItem(in, presets[i].name, message, presets[i].name == fPicture->preset);
		}
		AddSaved(menu);
		menu->AddSeparatorItem();
		AddItem(menu, "Open preset\u2026", DoMessage(kDoOpenPreset));
		AddItem(menu, "Save preset\u2026", DoMessage(kDoSavePreset));
		Open(menu, box);
	}

	void AddSaved(BMenu* menu)
	{
		entry_ref folder;
		if (!PresetFolder(folder))
			return;
		const std::string ending = ".chowpreset";
		std::vector<std::pair<std::string, std::string>> saved;	// name, path
		BDirectory directory(&folder);
		BEntry entry;
		while (directory.GetNextEntry(&entry) == B_OK) {
			const BPath path(&entry);
			if (path.InitCheck() != B_OK)
				continue;
			const std::string leaf = path.Leaf();
			if (leaf.size() > ending.size()
				&& leaf.compare(leaf.size() - ending.size(), ending.size(), ending) == 0)
				saved.push_back({ leaf.substr(0, leaf.size() - ending.size()),
					path.Path() });
		}
		if (saved.empty())
			return;
		std::sort(saved.begin(), saved.end());
		BMenu* group = new BMenu("My presets");
		menu->AddItem(group);
		for (const auto& [name, path] : saved) {
			BMessage* message = new BMessage(kMsgPreset);
			message->AddString("path", path.c_str());
			AddItem(group, name, message, name == fPicture->preset);
		}
	}

	// Files.

	static bool PresetFolder(entry_ref& ref)
	{
		BPath path;
		if (find_directory(B_USER_DIRECTORY, &path) != B_OK
			|| path.Append("MediaWerks/Presets/BYOD") != B_OK
			|| create_directory(path.Path(), 0755) != B_OK)
			return false;
		return get_ref_for_path(path.Path(), &ref) == B_OK;
	}

	void AskFile(const std::string& kinds, bool forPedal)
	{
		// The one before gets no file.
		if (fPedalAsks && !forPedal)
			fDesk->Answer("");
		fOpenPanel.reset();
		fFilter.reset(new KindFilter(kinds));
		entry_ref folder;
		const bool known = !forPedal && PresetFolder(folder);
		BMessenger self(this);
		fOpenPanel.reset(new BFilePanel(B_OPEN_PANEL, &self, known ? &folder : NULL,
			B_FILE_NODE, false, NULL, fFilter.get(), false, true));
		fPedalAsks = forPedal;
		fOpenPanel->Show();
	}

	void AskSave()
	{
		entry_ref folder;
		const bool known = PresetFolder(folder);
		BMessenger self(this);
		fSavePanel.reset(new BFilePanel(B_SAVE_PANEL, &self, known ? &folder : NULL,
			B_FILE_NODE, false, NULL, NULL, false, true));
		fSavePanel->SetSaveText((fPicture->preset + ".chowpreset").c_str());
		fSavePanel->Show();
	}

	void Opened(const char* path)
	{
		if (fPedalAsks) {
			fPedalAsks = false;
			fDesk->Answer(path == NULL ? "" : path);
			fHost->MakeDirty();
		} else if (path != NULL && path[0] != '\0')
			fDesk->OpenPreset(std::string(path));
	}

	// Drawing.

	void MakeBuffer()
	{
		fScale = std::clamp(std::min(Bench().Width() / kFirstWidth,
			Bench().Height() / 550), 0.7f, 2.0f);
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

	static void SetFont(BView* view, float size, bool bold)
	{
		BFont font(bold ? be_bold_font : be_plain_font);
		font.SetSize(size);
		view->SetFont(&font);
	}

	void Text(BView* view, const std::string& text, float x, float y, float size,
		rgb_color color, alignment side = B_ALIGN_CENTER, float width = 2000,
		bool bold = false)
	{
		SetFont(view, size, bold);
		float wide = view->StringWidth(text.c_str());
		std::string shown = text;
		if (wide > width) {
			// Without the bold, then a little smaller, then cut.
			SetFont(view, size, false);
			wide = view->StringWidth(text.c_str());
			SetFont(view, std::clamp(size * width / std::max(wide, 1.0f), size * 0.75f,
				size), false);
			BString cut(text.c_str());
			view->TruncateString(&cut, B_TRUNCATE_END, width + 1);
			shown = cut.String();
			wide = view->StringWidth(shown.c_str());
		}
		view->SetHighColor(color);
		if (side == B_ALIGN_CENTER)
			x -= wide / 2;
		else if (side == B_ALIGN_RIGHT)
			x -= wide;
		view->DrawString(shown.c_str(), BPoint(roundf(x), roundf(y)));
	}

	// The size of small letters on a pedal.
	float Small(float size = 10.5f) const { return std::max(9.0f, size * fScale); }

	bool Marked(const Stop& stop) const { return IsFocus() && fChosen == stop; }
	bool Under(const Stop& stop) const { return fDrag == kNoDrag && fHover == stop; }

	void Mark(BView* view, BRect box, rgb_color color = kWhite)
	{
		view->SetHighColor(color);
		view->SetPenSize(1);
		view->StrokeRoundRect(box, 5, 5);
	}

	void Paint(BView* view)
	{
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetFlags(view->Flags() | B_SUBPIXEL_PRECISE);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		const BRect bench = Bench();
		view->SetHighColor(kGround);
		view->FillRect(bench);
		view->SetHighColor(kGrid);
		view->SetPenSize(1);
		for (float y = bench.top + 28; y < bench.bottom; y += 28)
			view->StrokeLine(BPoint(bench.left, y), BPoint(bench.right, y));

		for (int i = 0; i < (int)fPicture->cables.size(); i++)
			PaintCable(view, i);
		for (const Pedal& pedal : fPicture->pedals)
			if (FrameOf(pedal).InsetByCopy(-10, -10).Intersects(fClip))
				PaintPedal(view, pedal);
		if (fPicture->pedals.size() == 2)
			Text(view, "Add pedal puts the first pedal between the input and the output.",
				(bench.left + bench.right) / 2, bench.bottom - 24, 13, kGrey);
		PaintDrag(view);

		if (fClip.top < kBarHeight)
			PaintBar(view);
		if (fPicture->partsOf != 0)
			PaintParts(view);
		if (fSheet == kCredits)
			PaintCredits(view);
		else if (fSheet == kAbout)
			PaintAbout(view);
		if (fClip.bottom > bench.bottom)
			PaintTip(view);
	}

	void PaintLine(BView* view, const std::vector<BPoint>& points, rgb_color color,
		float size)
	{
		view->SetPenSize(size);
		view->SetHighColor(color);
		view->StrokePolygon(points.data(), (int32)points.size(), false);
	}

	rgb_color CableColor(const Cable& cable) const
	{
		const Pedal* pedal = Find(cable.from);
		if (pedal == nullptr || cable.out >= (int)pedal->out.size())
			return kGrey;
		return kPortColors[pedal->out[(size_t)cable.out].kind];
	}

	void PaintCable(BView* view, int number)
	{
		const Cable& cable = fPicture->cables[(size_t)number];
		BPoint from;
		BPoint to;
		if ((fDrag == kDragCable && cable == fOld) || !EndsOf(cable, from, to))
			return;
		const std::vector<BPoint> points = CurveOf(from, to);
		const rgb_color color = CableColor(cable);
		const bool under = Under({ Stop::kCable, 0, number });
		PaintLine(view, points, kDark, 6.5f * fScale);
		PaintLine(view, points, under ? Mix(color, kWhite, 0.5f) : color, 3.5f * fScale);
	}

	void PaintDrag(BView* view)
	{
		if (fDrag == kDragLasso) {
			rgb_color color = kAccent;
			color.alpha = 40;
			view->SetHighColor(color);
			view->FillRect(Lasso());
			view->SetHighColor(kAccent);
			view->SetPenSize(1);
			view->StrokeRect(Lasso());
		}
		if (fDrag != kDragCable)
			return;
		const Pedal* pedal = Find(fLoose.pedal);
		if (pedal == nullptr)
			return;
		const bool out = fLoose.kind == Stop::kOut;
		const std::vector<Port>& ports = out ? pedal->out : pedal->in;
		if (fLoose.number >= (int)ports.size())
			return;
		const BPoint start = PortAt(FrameOf(*pedal), fLoose.number, (int)ports.size(),
			!out);
		const rgb_color color = kPortColors[ports[(size_t)fLoose.number].kind];
		const std::vector<BPoint> points = out ? CurveOf(start, fMouse)
			: CurveOf(fMouse, start);
		PaintLine(view, points, kDark, 6.5f * fScale);
		PaintLine(view, points, color, 3.5f * fScale);
		Cable cable;
		const bool fits = CableTo(StopAt(fMouse), cable);
		view->SetHighColor(fits ? kGood : color);
		view->FillEllipse(fMouse, (fits ? 9 : 6) * fScale, (fits ? 9 : 6) * fScale);
	}

	void PaintPedal(BView* view, const Pedal& pedal)
	{
		const BRect frame = FrameOf(pedal);
		rgb_color back = ToRGB(pedal.color);
		rgb_color light = ToRGB(pedal.light);
		if (!pedal.on)
			back = Mix(back, kPanel, 0.65f);
		const rgb_color ink = Brightness(back) > 0.5f ? kDark : kWhite;
		const float round = 9 * fScale;

		rgb_color shadow = { 0, 0, 0, 90 };
		view->SetHighColor(shadow);
		view->FillRoundRect(frame.OffsetByCopy(2, 4), round, round);
		BGradientLinear shade(frame.LeftTop(), frame.LeftBottom());
		shade.AddColor(Mix(back, kWhite, 0.10f), 0);
		shade.AddColor(Mix(back, kDark, 0.14f), 255);
		view->FillRoundRect(frame, round, round, shade);
		const bool picked = fPicked.contains(pedal.id)
			|| Marked({ Stop::kPedal, pedal.id, 0 })
			|| (fDrag == kDragLasso && Lasso().Intersects(frame));
		view->SetPenSize(picked ? 2 : 1);
		view->SetHighColor(picked ? kWhite : Mix(back, kDark, 0.55f));
		view->StrokeRoundRect(frame, round, round);

		if (pedal.fixed)
			Text(view, pedal.name, (frame.left + frame.right) / 2,
				frame.top + 21 * fScale, 13 * fScale, ink, B_ALIGN_CENTER,
				frame.Width() - 12, true);
		else {
			const BRect power = PowerOf(frame);
			const BPoint middle((power.left + power.right) / 2,
				(power.top + power.bottom) / 2);
			if (pedal.on) {
				rgb_color glow = light;
				glow.alpha = 90;
				view->SetHighColor(glow);
				view->FillEllipse(middle, 9 * fScale, 9 * fScale);
			}
			view->SetHighColor(pedal.on ? light : Mix(kDark, light, 0.2f));
			view->FillEllipse(middle, 6 * fScale, 6 * fScale);
			view->SetPenSize(1);
			view->SetHighColor(Under({ Stop::kPower, pedal.id, 0 }) ? kWhite : kDark);
			view->StrokeEllipse(middle, 6 * fScale, 6 * fScale);
			Text(view, pedal.name, frame.left + 34 * fScale, frame.top + 21 * fScale,
				14 * fScale, ink, B_ALIGN_LEFT, frame.Width() - 72 * fScale, true);
			const BRect more = MoreOf(frame);
			if (Under({ Stop::kMore, pedal.id, 0 }))
				Mark(view, more, ink);
			view->SetHighColor(ink);
			view->SetPenSize(1);
			for (int i = -1; i <= 1; i++) {
				const float y = roundf((more.top + more.bottom) / 2 + i * 4 * fScale);
				view->StrokeLine(BPoint(roundf(more.left + 4 * fScale), y),
					BPoint(roundf(more.right - 4 * fScale), y));
			}
		}

		BRect face;
		for (const Place& place : PlaceControls(pedal, frame, fScale, face))
			PaintControl(view, *place.control, place.box, fScale, back, light, ink,
				Marked({ Stop::kControl, pedal.id, place.control->key.number }));
		if (pedal.face != Pedal::kPlain)
			PaintFace(view, pedal, face, light);

		for (const bool in : { true, false }) {
			const std::vector<Port>& ports = in ? pedal.in : pedal.out;
			for (int i = 0; i < (int)ports.size(); i++) {
				const BPoint at = PortAt(frame, i, (int)ports.size(), in);
				const Stop stop = { in ? Stop::kIn : Stop::kOut, pedal.id, i };
				const float size = (Under(stop) ? kPortSize + 2 : kPortSize) * fScale;
				view->SetHighColor(kDark);
				view->FillEllipse(at, size + 1.5f, size + 1.5f);
				view->SetHighColor(kPortColors[ports[(size_t)i].kind]);
				view->FillEllipse(at, size, size);
				if (!ports[(size_t)i].used) {
					view->SetHighColor(kDark);
					view->FillEllipse(at, size * 0.5f, size * 0.5f);
				}
			}
		}
	}

	void PaintControl(BView* view, const Control& control, BRect box, float scale,
		rgb_color back, rgb_color light, rgb_color ink, bool marked)
	{
		if (!control.enabled)
			ink = Mix(ink, back, 0.6f);
		const float size = std::max(9.0f, 10.5f * scale);
		const float middle = (box.left + box.right) / 2;
		if (control.kind == Control::kKnob) {
			const float names = (kNameHeight + 2) * scale;
			const float ring = std::min({ (box.Height() - 2 * names) / 2 - 2 * scale,
				box.Width() / 2 - 5 * scale, kMostRing * scale });
			const BPoint at(roundf(middle), roundf((box.top + box.bottom) / 2));
			Text(view, control.name, middle, at.y - ring - 5 * scale, size, ink,
				B_ALIGN_CENTER, box.Width() - 4, true);
			PaintKnob(view, control, at, ring, back, light, marked);
			Text(view, control.text, middle, at.y + ring + 11 * scale, size, ink,
				B_ALIGN_CENTER, box.Width() - 2);
			return;
		}
		const float top = box.top + kNameHeight * scale;
		const BRect button(roundf(box.left + 3 * scale), roundf(top + 1),
			roundf(box.right - 3 * scale), roundf(top + 21 * scale));
		const float line = (button.top + button.bottom) / 2 + size * 0.36f;
		if (control.kind == Control::kSwitch) {
			const bool on = control.value > 0.5f;
			view->SetPenSize(1);
			view->SetHighColor(on && control.enabled ? light : Mix(back, kDark, 0.45f));
			view->FillRoundRect(button, 4, 4);
			const rgb_color word = on && control.enabled
				? Brightness(light) > 0.5f ? kDark : kWhite
				: control.enabled ? kWhite : kGrey;
			Text(view, control.name, middle, line, size, word, B_ALIGN_CENTER,
				button.Width() - 6, on);
		} else {
			Text(view, control.name, middle, top - 2 * scale, size, ink, B_ALIGN_CENTER,
				box.Width() - 4, true);
			view->SetHighColor(Mix(back, kDark, 0.72f));
			view->FillRoundRect(button, 4, 4);
			Text(view, control.text, middle - 5 * scale, line, size,
				control.enabled ? kWhite : kGrey, B_ALIGN_CENTER,
				button.Width() - 22 * scale);
			const float y = (button.top + button.bottom) / 2;
			view->SetHighColor(control.enabled ? kWhite : kGrey);
			view->FillTriangle(BPoint(button.right - 12 * scale, y - 2 * scale),
				BPoint(button.right - 5 * scale, y - 2 * scale),
				BPoint(button.right - 8.5f * scale, y + 2.5f * scale));
		}
		if (marked)
			Mark(view, button.InsetByCopy(-2, -2));
	}

	void PaintKnob(BView* view, const Control& control, BPoint at, float ring,
		rgb_color back, rgb_color light, bool marked)
	{
		const float value = ValueOf(control);
		const float knob = ring * 0.72f;
		view->SetPenSize(std::max(2.0f, ring * 0.14f));
		view->SetHighColor(Mix(back, kDark, 0.62f));
		view->StrokeArc(at, ring - 1, ring - 1, 235, -290);
		if (control.enabled && fabsf(value - control.middle) > 0.003f) {
			view->SetHighColor(light);
			view->StrokeArc(at, ring - 1, ring - 1, 235 - 290 * control.middle,
				-290 * (value - control.middle));
		}
		BGradientLinear shade(BPoint(at.x, at.y - knob), BPoint(at.x, at.y + knob));
		shade.AddColor((rgb_color){ 86, 88, 98, 255 }, 0);
		shade.AddColor((rgb_color){ 36, 37, 43, 255 }, 255);
		view->FillEllipse(at, knob, knob, shade);
		view->SetPenSize(1);
		view->SetHighColor(kDark);
		view->StrokeEllipse(at, knob, knob);
		const float angle = (float)((-145 + 290 * value) * M_PI / 180);
		view->SetHighColor(control.enabled ? kWhite : kDim);
		view->SetPenSize(std::max(1.5f, ring * 0.09f));
		view->StrokeLine(BPoint(at.x + sinf(angle) * knob * 0.3f,
				at.y - cosf(angle) * knob * 0.3f),
			BPoint(at.x + sinf(angle) * knob * 0.86f,
				at.y - cosf(angle) * knob * 0.86f));
		if (marked) {
			view->SetHighColor(kWhite);
			view->SetPenSize(1);
			view->StrokeEllipse(at, ring + 3, ring + 3);
		}
	}

	// A needle over a scale, for the tuner and the MIDI controller.
	void PaintNeedle(BView* view, BRect box, float value, rgb_color color, bool shown)
	{
		const BPoint foot((box.left + box.right) / 2, box.bottom - 6 * fScale);
		const float length = std::min(box.Height() - 14 * fScale, box.Width() / 2);
		const auto point = [&](float at, float part) {
			const float angle = (float)(at * 60 * M_PI / 180);
			return BPoint(foot.x + sinf(angle) * length * part,
				foot.y - cosf(angle) * length * part);
		};
		for (int i = -10; i <= 10; i++) {
			const bool main = i % 5 == 0;
			view->SetPenSize(main ? 2 : 1);
			view->SetHighColor(main ? kGrey : kDim);
			view->StrokeLine(point(i / 10.0f, main ? 0.84f : 0.92f),
				point(i / 10.0f, 1));
		}
		if (!shown)
			return;
		view->SetHighColor(color);
		view->SetPenSize(2.5f * fScale);
		view->StrokeLine(foot, point(value, 0.94f));
	}

	void PaintFace(BView* view, const Pedal& pedal, BRect box, rgb_color light)
	{
		view->SetHighColor(kDark);
		view->FillRoundRect(box, 7 * fScale, 7 * fScale);
		const float middle = (box.left + box.right) / 2;
		switch (pedal.face) {
			case Pedal::kMeter:
				PaintMeter(view, pedal, box);
				break;
			case Pedal::kTuner:
			{
				const float off = fabsf(pedal.faceValue);
				const rgb_color color = off > 20 ? kWrong
					: off > 5 ? kPortColors[0] : kGood;
				char cents[16];
				snprintf(cents, sizeof(cents), "%+.0f", pedal.faceValue);
				Text(view, pedal.faceOn ? pedal.faceText + "  " + cents
					: pedal.in[0].used ? "Play a note" : "Nothing is connected", middle,
					box.top + 24 * fScale, 14 * fScale, pedal.faceOn ? kWhite : kGrey,
					B_ALIGN_CENTER, box.Width() - 10, true);
				BRect scale = box;
				scale.top += 34 * fScale;
				PaintNeedle(view, scale, std::clamp(pedal.faceValue / 50, -1.0f, 1.0f),
					color, pedal.faceOn);
				break;
			}
			case Pedal::kMidi:
			{
				const bool bipolar = !pedal.controls.empty()
					&& pedal.controls[0].value > 0.5f;
				Text(view, pedal.faceText, box.left + 8 * fScale, box.top + 18 * fScale,
					12 * fScale, light, B_ALIGN_LEFT, box.Width() / 2, true);
				BRect scale = box;
				scale.top += 16 * fScale;
				PaintNeedle(view, scale, pedal.faceValue * 2 - 1, light, true);
				Text(view, bipolar ? "-1" : "0", box.left + 14 * fScale,
					box.bottom - 6 * fScale, Small(), kGrey);
				Text(view, "1", box.right - 14 * fScale, box.bottom - 6 * fScale,
					Small(), kGrey);
				const BRect learn = LearnOf(box);
				const bool marked = Marked({ Stop::kLearn, pedal.id, 0 });
				view->SetHighColor(pedal.faceOn ? kPortColors[0] : kPanel);
				view->FillRoundRect(learn, 4, 4);
				Text(view, "Learn", (learn.left + learn.right) / 2,
					learn.top + 13 * fScale, Small(), pedal.faceOn ? kDark : kWhite);
				if (marked)
					Mark(view, learn.InsetByCopy(-2, -2));
				break;
			}
			case Pedal::kScope:
			{
				const float y = (box.top + box.bottom) / 2;
				view->SetHighColor(kLine);
				view->SetPenSize(1);
				view->StrokeLine(BPoint(box.left + 4, roundf(y)),
					BPoint(box.right - 4, roundf(y)));
				const size_t count = pedal.facePoints.size();
				if (count < 2)
					break;
				std::vector<BPoint> points;
				for (size_t i = 0; i < count; i++)
					points.push_back(BPoint(box.left + 4
							+ (box.Width() - 8) * (float)i / (float)(count - 1),
						y - std::clamp(pedal.facePoints[i], -1.0f, 1.0f)
							* (box.Height() / 2 - 4)));
				PaintLine(view, points, kWrong, 1.5f);
				break;
			}
			case Pedal::kLevels:
			{
				// The sound, and over it what the pedal makes of it.
				const size_t count = pedal.facePoints.size() / 2;
				std::vector<BPoint> points[2];
				for (size_t i = 0; i < 2 * count; i++)
					points[i / count].push_back(BPoint(box.left + 3
							+ (box.Width() - 6) * (float)(i % count)
								/ (float)std::max<size_t>(count - 1, 1),
						box.bottom - 3 - std::clamp(pedal.facePoints[i], 0.0f, 1.0f)
							* (box.Height() - 6)));
				if (count < 2)
					break;
				points[0].push_back(BPoint(box.right - 3, box.bottom - 3));
				points[0].push_back(BPoint(box.left + 3, box.bottom - 3));
				view->SetHighColor(Mix(kDark, light, 0.55f));
				view->FillPolygon(points[0].data(), (int32)points[0].size());
				PaintLine(view, points[1], kWhite, 1.5f);
				break;
			}
			default:
				break;
		}
	}

	void PaintMeter(BView* view, const Pedal& pedal, BRect box)
	{
		const float top = box.top + 10 * fScale;
		const float bottom = box.bottom - 10 * fScale;
		const float width = 14 * fScale;
		const float middle = (box.left + box.right) / 2;
		const auto place = [&](float level) {
			return roundf(bottom - (bottom - top)
				* std::clamp((level + 60) / 66, 0.0f, 1.0f));
		};
		for (int i = 0; i < 2 && i < (int)pedal.facePoints.size(); i++) {
			const float left = roundf(middle + (i == 0 ? -width - 11 * fScale
				: 11 * fScale));
			const BRect bar(left, top, left + width, bottom);
			view->SetHighColor(kPanel);
			view->FillRect(bar);
			const float level = pedal.facePoints[(size_t)i];
			const struct { float from, to; rgb_color color; } kSteps[] = {
				{ -60, -12, kGood }, { -12, 0, kPortColors[0] }, { 0, 6, kWrong } };
			for (const auto& step : kSteps)
				if (level > step.from) {
					view->SetHighColor(step.color);
					view->FillRect(BRect(bar.left, place(std::min(level, step.to)),
						bar.right, place(step.from)));
				}
		}
		for (const int mark : { 0, -20, -40 })
			Text(view, std::to_string(mark), middle, place((float)mark) + 4 * fScale,
				std::max(8.0f, 9 * fScale), kGrey, B_ALIGN_CENTER, 22 * fScale);
	}

	void PaintBar(BView* view)
	{
		view->SetHighColor(kPanel);
		view->FillRect(BRect(0, 0, Bounds().right, kBarHeight - 1));
		const std::vector<Cell> cells = Cells();
		for (int i = 0; i < (int)cells.size(); i++) {
			const Cell& cell = cells[(size_t)i];
			const BRect box(cell.left, 4, cell.right, kBarHeight - 5);
			const float middle = (cell.left + cell.right) / 2;
			const float width = box.Width() - 6;
			if (Under({ Stop::kBar, 0, i })) {
				view->SetHighColor(kLine);
				view->FillRoundRect(box, 5, 5);
			}
			if (cell.global >= 0) {
				const Control& control = fPicture->globals[(size_t)cell.global];
				Text(view, control.name, middle, 17, 10, kGrey, B_ALIGN_CENTER, width);
				if (control.kind == Control::kSwitch)
					Text(view, control.value > 0.5f ? "On" : "Off", middle, 34, 12,
						control.value > 0.5f ? kAccent : kGrey, B_ALIGN_CENTER, width,
						true);
				else
					Text(view, control.text, middle, 34, 12,
						control.enabled ? kWhite : kDim, B_ALIGN_CENTER, width, true);
			} else if (cell.what == kDoBypass) {
				const BPoint at(roundf(middle), 24);
				view->SetHighColor(fBypass ? kDim : kAccent);
				view->SetPenSize(2);
				view->StrokeArc(at, 9, 9, 125, 290);
				view->StrokeLine(BPoint(at.x, at.y - 11), BPoint(at.x, at.y - 2));
			} else if (cell.what == kDoQuality) {
				Text(view, cell.label, middle, 17, 10, kGrey);
				Text(view, fPicture->globals[0].text, middle, 34, 12, kWhite,
					B_ALIGN_CENTER, width, true);
			} else if (cell.what == kDoPreset) {
				Text(view, "Preset", middle, 17, 10, kGrey);
				Text(view, fPicture->preset + (fPicture->changed ? " *" : ""), middle, 34,
					12, kWhite, B_ALIGN_CENTER, width, true);
			} else {
				const bool can = (cell.what != kDoUndo || fPicture->undo)
					&& (cell.what != kDoRedo || fPicture->redo);
				Text(view, cell.label, middle, 28, 12,
					cell.what == kDoAdd ? kAccent : can ? kWhite : kDim,
					B_ALIGN_CENTER, width, true);
			}
			if (Marked({ Stop::kBar, 0, i }))
				Mark(view, box);
		}
	}

	void PaintTip(BView* view)
	{
		const BRect box(0, Bounds().bottom - kTipHeight + 1, Bounds().right,
			Bounds().bottom);
		view->SetHighColor(kDark);
		view->FillRect(box);
		if (!fMessage.empty()) {
			Text(view, fMessage, 10, box.top + 15, 11, kWrong, B_ALIGN_LEFT,
				box.Width() - 20, true);
			return;
		}
		const bool hover = fDrag == kNoDrag && fHover.kind != Stop::kNone;
		if (!hover && !IsFocus())
			return;
		Text(view, TipFor(hover ? fHover : fChosen, hover), 10, box.top + 15, 11, kGrey,
			B_ALIGN_LEFT, box.Width() - 20);
	}

	std::string TipFor(const Stop& stop, bool hover) const
	{
		if (fDrag == kDragCable)
			return fLoose.kind == Stop::kOut
				? "Let go over an input. Anywhere else, there will be no cable."
				: "Let go over an output.";
		const Pedal* pedal = Find(stop.pedal);
		const Control* control = ControlAt(stop);
		if (control != nullptr) {
			std::string text = control->name + ": " + control->text + ". ";
			if (!control->enabled)
				return text + (pedal != nullptr && pedal->name == "Laser Trem"
					? "Works in the mode Spread." : "Does nothing right now, because of "
						"another control or a cable of this pedal.");
			if (control->kind == Control::kKnob)
				return text + "Drag up or down, with Shift for small steps. A double "
					"click sets it back.";
			if (control->kind == Control::kMenu)
				return text + "Click to choose.";
			return text + "Click to turn it on or off.";
		}
		switch (stop.kind) {
			case Stop::kBar:
			{
				const std::vector<Cell> cells = Cells();
				return stop.number < (int)cells.size() ? cells[(size_t)stop.number].tip
					: "";
			}
			case Stop::kBoard:
				return hover ? "Right-click to add a pedal here. Drag to choose more than "
						"one pedal."
					: "Enter adds a pedal here, Page Up and Page Down choose one.";
			case Stop::kPedal:
				if (hover)
					return "Drag to move the pedal. A pedal without cables goes into the "
						"cable that you drop it on.";
				return pedal != nullptr && pedal->fixed ? "The arrow keys move it, Enter "
						"opens its menu with the cables."
					: "The arrow keys move the pedal, Space turns it on or off, Enter "
						"opens its menu, Delete removes it.";
			case Stop::kPower:
				return "Turns the pedal on or off.";
			case Stop::kMore:
				return "More settings of the pedal, its cables, and what can be done with "
					"it.";
			case Stop::kLearn:
				return "Press it, then move the MIDI knob or pedal that this should "
					"follow.";
			case Stop::kIn:
			case Stop::kOut:
			{
				if (pedal == nullptr)
					return "";
				const std::vector<Port>& ports = stop.kind == Stop::kIn ? pedal->in
					: pedal->out;
				if (stop.number >= (int)ports.size())
					return "";
				const Port& port = ports[(size_t)stop.number];
				return port.about + (stop.kind == Stop::kOut
					? ". Drag from here to an input."
					: port.used ? ". Drag the cable off, or to another input."
						: ". Drag a cable to here.");
			}
			case Stop::kCable:
				return "Click to put a pedal into the cable, or to take the cable away.";
			case Stop::kClose:
				return "Back to the board.";
			case Stop::kNormal:
				return "Puts the parts of the original circuit back.";
			default:
				return "";
		}
	}

	void PaintButton(BView* view, BRect box, const char* label, const Stop& stop)
	{
		view->SetHighColor(Under(stop) ? kLine : kPanel);
		view->FillRoundRect(box, 5, 5);
		Text(view, label, (box.left + box.right) / 2, box.top + 16, 11, kWhite,
			B_ALIGN_CENTER, box.Width() - 6, true);
		if (Marked(stop))
			Mark(view, box);
	}

	void PaintParts(BView* view)
	{
		rgb_color veil = { 0, 0, 0, 130 };
		view->SetHighColor(veil);
		view->FillRect(Bench());
		const BRect sheet = SheetBox();
		view->SetHighColor(kGround);
		view->FillRoundRect(sheet, 8, 8);
		view->SetHighColor(kAccent);
		view->SetPenSize(1);
		view->StrokeRoundRect(sheet, 8, 8);
		const Pedal* pedal = Find(fPicture->partsOf);
		Text(view, "Circuit of " + (pedal != nullptr ? pedal->name : "the pedal"),
			sheet.left + 14, sheet.top + 27, 14, kWhite, B_ALIGN_LEFT,
			sheet.Width() - 200, true);
		Text(view, fPicture->partsNote.empty()
				? "What its resistors and capacitors are worth." : fPicture->partsNote,
			sheet.left + 14, sheet.top + 52, 11, kGrey, B_ALIGN_LEFT,
			sheet.Width() - 28);
		PaintButton(view, NormalBox(), "As original", { Stop::kNormal, 0, 0 });
		PaintButton(view, CloseBox(), "Close", { Stop::kClose, 0, 0 });
		for (int i = 0; i < (int)fPicture->parts.size(); i++) {
			const Control& part = fPicture->parts[(size_t)i];
			PaintControl(view, part, PartBox(i), 1, kGround,
				part.value == part.normal ? kGrey : kAccent, kWhite,
				Marked({ Stop::kControl, part.key.pedal, part.key.number }));
		}
	}

	BRect PaintBox(BView* view, float width, float height)
	{
		const float left = roundf((Bounds().Width() - width) / 2);
		const float top = roundf((Bounds().Height() - height) / 2);
		const BRect box(left, top, left + width, top + height);
		view->SetHighColor(kDark);
		view->FillRoundRect(box, 8, 8);
		view->SetHighColor(kAccent);
		view->SetPenSize(1);
		view->StrokeRoundRect(box, 8, 8);
		return box;
	}

	static std::vector<std::string> Lines(BView* view, const std::string& text,
		float width)
	{
		std::vector<std::string> lines;
		std::string line;
		for (size_t at = 0; at < text.size();) {
			size_t end = text.find(' ', at);
			if (end == std::string::npos)
				end = text.size();
			const std::string word = text.substr(at, end - at);
			const std::string longer = line.empty() ? word : line + " " + word;
			if (!line.empty() && view->StringWidth(longer.c_str()) > width) {
				lines.push_back(line);
				line = word;
			} else
				line = longer;
			at = end + 1;
		}
		if (!line.empty())
			lines.push_back(line);
		return lines;
	}

	void PaintAbout(BView* view)
	{
		SetFont(view, 13, false);
		const std::vector<std::string> lines = Lines(view, fInfo.about, 430);
		const float height = 96 + 18 * (float)lines.size()
			+ (fInfo.link.empty() ? 0 : 20);
		const BRect box = PaintBox(view, 470, height);
		const float middle = (box.left + box.right) / 2;
		Text(view, fInfo.name, middle, box.top + 32, 18, kWhite, B_ALIGN_CENTER, 440,
			true);
		float y = box.top + 58;
		for (const std::string& line : lines) {
			Text(view, line, middle, y, 13, kWhite, B_ALIGN_CENTER, 440);
			y += 18;
		}
		y += 8;
		Text(view, "By " + fInfo.authors, middle, y, 12, kGrey, B_ALIGN_CENTER, 440);
		if (!fInfo.link.empty())
			Text(view, fInfo.link, middle, y + 20, 12, kGrey, B_ALIGN_CENTER, 440);
	}

	void PaintCredits(BView* view)
	{
		static const char* const kLines[] = {
			"Build Your Own Distortion: a board with guitar pedals of all kinds.", "",
			"Jatin Chowdhury and the others of ChowDSP: the pedals and the sound",
			"The pedals with sounds of other people name them in their menus",
			"Raw Material Software: JUCE", "Native window for Kanso OS", "",
			"Version " BYOD_VERSION ", license: GPL 3",
			"https://github.com/Chowdhury-DSP/BYOD"
		};
		const BRect box = PaintBox(view, 500, 216);
		const float middle = (box.left + box.right) / 2;
		Text(view, "BYOD", middle, box.top + 34, 18, kWhite, B_ALIGN_CENTER, 440, true);
		float y = box.top + 60;
		for (const char* line : kLines) {
			Text(view, line, middle, y, 13, kWhite, B_ALIGN_CENTER, 480);
			y += line[0] == '\0' ? 10 : 19;
		}
	}

	BoardController*			fHost;
	std::shared_ptr<Desk>		fDesk;
	std::shared_ptr<const Picture> fPicture;
	std::unique_ptr<BBitmap>	fBuffer;
	// Belongs to fBuffer.
	BView*						fCanvas = NULL;
	BMessageRunner*				fTick = NULL;
	float						fScale = 1;
	bool						fStale = true;
	std::vector<BRect>			fStaleParts;
	BRect						fClip;
	bool						fBypass = false;

	std::vector<Echo>			fEchos;
	std::vector<Moving>			fMoving;
	uint64_t					fReadAfter = 0;
	std::set<uint64_t>			fPicked;	// pedals
	Stop						fChosen;	// that the keyboard works on
	Stop						fHover;		// under the mouse
	Drag						fDrag = kNoDrag;
	bool						fMoved = false;
	BPoint						fMouse;
	BPoint						fDragFrom;
	ControlKey					fDragKey;
	int							fDragHost = -1;
	float						fDragValue = 0;
	Stop						fLoose;		// the port that the new cable comes from
	Cable						fOld;		// that it was before

	Sheet						fSheet = kNoSheet;
	PedalInfo					fInfo;
	std::string					fMessage;
	bigtime_t					fMessageEnd = 0;
	std::unique_ptr<BRefFilter>	fFilter;
	std::unique_ptr<BFilePanel>	fOpenPanel;
	std::unique_ptr<BFilePanel>	fSavePanel;
	bool						fPedalAsks = false;
};

BoardView::BoardView(BoardController* controller)
	:
	EditorView(controller),
	fHost(controller)
{
	rect = ViewRect(0, 0, (int32)kFirstWidth, (int32)kFirstHeight);
}

BoardView::~BoardView()
{
	Close();
}

void
BoardView::Close()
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
BoardView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
BoardView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new BenchView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		fHost);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
BoardView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
BoardView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
BoardView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	size->right = std::max(size->right, size->left + (int32)kLeastWidth);
	size->bottom = std::max(size->bottom, size->top + (int32)kLeastHeight);
	return kResultTrue;
}

tresult PLUGIN_API
BoardView::onSize(ViewRect* size)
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
