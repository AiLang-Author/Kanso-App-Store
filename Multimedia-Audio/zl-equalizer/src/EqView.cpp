// The window of ZL Equalizer, drawn with the Interface Kit. The graph grows with the
// window, everything else keeps its size.

#include "EqView.h"

#include "Layout.h"

#include <Bitmap.h>
#include <Font.h>
#include <GradientLinear.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <Region.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const rgb_color kGround = { 24, 25, 29, 255 };
static const rgb_color kPanel = { 38, 39, 46, 255 };
static const rgb_color kLine = { 62, 64, 74, 255 };
static const rgb_color kGrid = { 40, 42, 49, 255 };
static const rgb_color kWhite = { 240, 240, 244, 255 };
static const rgb_color kGrey = { 150, 152, 162, 255 };
static const rgb_color kDim = { 92, 94, 104, 255 };
static const rgb_color kAccent = { 92, 178, 214, 255 };
static const rgb_color kDark = { 20, 21, 24, 255 };
static const rgb_color kSum = { 250, 206, 92, 255 };
static const rgb_color kPreColor = { 120, 124, 140, 70 };
static const rgb_color kPostColor = { 92, 178, 214, 60 };
static const rgb_color kSideColor = { 214, 120, 150, 70 };
static const rgb_color kBandColors[] = {
	{ 236, 112, 99, 255 }, { 245, 176, 65, 255 }, { 130, 204, 110, 255 },
	{ 72, 201, 176, 255 }, { 93, 173, 226, 255 }, { 165, 135, 232, 255 },
	{ 228, 125, 196, 255 }, { 200, 190, 120, 255 }
};
// Of the curves of left, right, mid and side.
static const rgb_color kPlaceColors[] = { kSum, { 236, 112, 99, 255 },
	{ 93, 173, 226, 255 }, { 130, 204, 110, 255 }, { 165, 135, 232, 255 } };

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgSet = 'tset';
static const uint32 kMsgLook = 'tlok';
static const uint32 kMsgDo = 'tdo ';
static const uint32 kMsgAdd = 'tadd';
static const bigtime_t kTick = 40000;	// microseconds

static const float kDot = 9;			// the radius of a band in the graph
static const float kEdge = 16;			// from the ends of the graph to its scale
static const float kDragLength = 200;	// dots from end to end

// What the Tab key goes through.
struct Stop {
	enum Kind { kNone, kGraph, kItem, kRangeMenu };

	Kind		kind = kNone;
	const Item*	item = nullptr;

	bool operator==(const Stop& other) const
	{
		return kind == other.kind && item == other.item;
	}
};

class PanelView : public BView {
public:
	PanelView(BRect frame, EqController* controller)
		:
		BView(frame, "ZL Equalizer", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fEq(controller)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fChosen.kind = Stop::kGraph;
		for (int i = 0; i < kSettingCount; i++)
			fShown[i] = fEq->Value(i);
		for (int band = kBandCount; band-- > 0;)
			if (Used(band))
				fBand = band;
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
		if (fSound) {
			fSound->Solo(-1, false);
			fSound->Watch(false);
			fSound.reset();
		}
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

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		Refresh();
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
					Set(id, value);
				return;
			case kMsgLook:
				if (message->FindInt32("id", &id) == B_OK
					&& message->FindFloat("value", &value) == B_OK
					&& id >= 0 && id < kLookCount) {
					fEq->Look()[id] = (int)value;
					fCurvesStale = true;
					Refresh();
				}
				return;
			case kMsgDo:
				if (message->FindInt32("id", &id) == B_OK)
					Do(id);
				return;
			case kMsgAdd:
			{
				BPoint where;
				if (message->FindPoint("where", &where) == B_OK)
					Add(where);
				return;
			}
			case B_MOUSE_WHEEL_CHANGED:
			{
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				if (fDrag != kNoDrag
					|| message->FindFloat("be:wheel_delta_y", &delta) != B_OK
					|| delta == 0)
					return;
				const int way = delta > 0 ? -1 : 1;
				const Stop stop = StopAt(where);
				if (stop.kind != Stop::kGraph) {
					Move(stop, way);
					return;
				}
				const int over = BandAt(where);
				if (over >= 0)
					fBand = over;
				if (fBand < 0)
					return;
				const bool steep = (modifiers() & (B_CONTROL_KEY | B_COMMAND_KEY)) != 0;
				Step(Of(fBand, steep ? kOrder : kQ), way);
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
				fChosen = stops[(at + (Fine() ? size - 1 : 1)) % size];
				// Until the mouse moves again.
				fHover = Stop();
				Refresh();
				return;
			}
			case B_SPACE:
			case B_ENTER:
				if (fChosen.kind == Stop::kGraph) {
					if (bytes[0] == B_ENTER)
						Add(BPoint(Graph().left + Graph().Width() / 2, YOf(0)));
					else if (fBand >= 0)
						Set(Of(fBand, kStatus), IsOn(fBand) ? kSkipped : kOn);
				} else
					Press(fChosen);
				return;
			case B_ESCAPE:
				if (!fCredits)
					break;
				fCredits = false;
				Refresh();
				return;
			case B_DELETE:
				if (fChosen.kind != Stop::kGraph)
					break;
				Do(kDoRemove);
				return;
			case B_PAGE_UP:
				Do(kDoPrevious);
				return;
			case B_PAGE_DOWN:
				Do(kDoNext);
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
			{
				const bool up = bytes[0] == B_UP_ARROW;
				const bool upright = up || bytes[0] == B_DOWN_ARROW;
				const int way = up || bytes[0] == B_RIGHT_ARROW ? 1 : -1;
				if (fChosen.kind != Stop::kGraph) {
					Move(fChosen, way);
					return;
				}
				if (fBand < 0)
					return;
				// Half a dB, or a semitone.
				const int id = Of(fBand, upright ? kGain : kFreq);
				if (!upright)
					Set(id, fShown[id] * std::pow(2, way / (Fine() ? 120.0 : 12.0)));
				else if (HasGain(TypeOf(fBand)))
					Set(id, fShown[id] + way * (Fine() ? 0.05 : 0.5));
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
		const Stop stop = StopAt(where);
		if (fCredits) {
			fCredits = false;
			Refresh();
			return;
		}
		if (stop.kind == Stop::kNone)
			return;
		fChosen = stop;
		Refresh();
		if (stop.kind == Stop::kGraph) {
			const bool target = OverTarget(where);
			const int band = target ? fBand : BandAt(where);
			if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
				if (band >= 0) {
					fBand = band;
					OpenBand(where);
				} else
					OpenGraph(where);
				return;
			}
			if (band < 0) {
				if (clicks == 2)
					Add(where);
				else
					fBand = -1;
				return;
			}
			if (clicks == 2) {
				Set(Of(band, target ? kTargetGain : kGain), 0);
				return;
			}
			fBand = band;
			StartDrag(target ? kDragTarget : kDragBand, where);
			return;
		}
		if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0)
			return;
		if (stop.kind == Stop::kItem && Turns(*stop.item)) {
			const int id = IdOf(*stop.item);
			if (!Enabled(*stop.item))
				return;
			if (clicks == 2)
				Set(id, About(id).normal);
			else {
				fDragId = id;
				StartDrag(kDragItem, where);
			}
			return;
		}
		Press(stop);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		if (fDrag == kNoDrag) {
			fMouse = where;
			const bool away = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW;
			const Stop now = away ? Stop() : StopAt(where);
			const int over = now.kind == Stop::kGraph ? BandAt(where) : -1;
			if (now == fHover && over == fOver && now.kind != Stop::kGraph)
				return;
			fHover = now;
			fOver = over;
			Refresh();
			return;
		}
		const double fine = Fine() ? 0.1 : 1;
		if (fDrag == kDragItem) {
			fDragValue = std::clamp(fDragValue
				+ (fDragAt.y - where.y) / kDragLength * fine, 0.0, 1.0);
			fDragAt = where;
			Turn(fDragId, Plain(fDragId, fDragValue));
			return;
		}
		// The band goes where the mouse goes.
		const double perDot = 2 * CurveRange(fEq->Look()[kCurveRange])
			/ (Graph().Height() - 2 * kEdge);
		fDragGain += (fDragAt.y - where.y) * perDot * fine / GainPart(TypeOf(fBand));
		fDragPart += (where.x - fDragAt.x) / Graph().Width() * fine;
		fDragAt = where;
		fDragGain = std::clamp(fDragGain, -30.0, 30.0);
		fDragPart = std::clamp(fDragPart, 0.0, 1.0);
		if (fDrag == kDragBand)
			Turn(Of(fBand, kFreq), FrequencyAt(fDragPart, fRate));
		if (HasGain(TypeOf(fBand)))
			Turn(Of(fBand, fDrag == kDragBand ? kGain : kTargetGain), fDragGain);
	}

	void MouseUp(BPoint) override { EndDrag(); }

private:
	enum Drag { kNoDrag, kDragItem, kDragBand, kDragTarget };

	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }
	static float Distance(BPoint a, BPoint b)
	{
		return hypotf(a.x - b.x, a.y - b.y);
	}

	// The bands.

	bool Used(int band) const { return fShown[Of(band, kStatus)] > 0.5; }
	bool IsOn(int band) const { return fShown[Of(band, kStatus)] > 1.5; }
	int TypeOf(int band) const { return (int)std::lround(fShown[Of(band, kType)]); }
	bool IsDynamic(int band) const
	{
		return fShown[Of(band, kDynamic)] > 0.5 && HasGain(TypeOf(band));
	}
	static rgb_color ColorOf(int band)
	{
		return kBandColors[band % (int)(sizeof(kBandColors) / sizeof(rgb_color))];
	}
	// A shelf crosses its frequency at half of its gain.
	static double GainPart(int type)
	{
		return type == kLowShelf || type == kHighShelf || type == kTiltShelf ? 0.5 : 1;
	}

	// Where things are.

	BRect Graph() const
	{
		return BRect(0, kBarHeight, Bounds().right,
			Bounds().bottom - kPanelHeight - kTipHeight);
	}
	BRect RangeBox() const
	{
		const BRect graph = Graph();
		return BRect(graph.right - 98, graph.top + 6, graph.right - 36, graph.top + 28);
	}
	float XOf(double frequency) const
	{
		return Graph().left + Graph().Width() * PartAt(frequency, fRate);
	}
	float YOf(double level) const
	{
		const BRect graph = Graph();
		return (graph.top + graph.bottom) / 2 - level * (graph.Height() / 2 - kEdge)
			/ CurveRange(fEq->Look()[kCurveRange]);
	}
	BPoint DotOf(int band, bool target = false) const
	{
		const BRect graph = Graph();
		const int type = TypeOf(band);
		double level = 0;
		if (HasGain(type))
			level = fShown[Of(band, target ? kTargetGain : kGain)] * GainPart(type);
		return BPoint(std::clamp(XOf(fShown[Of(band, kFreq)]), graph.left, graph.right),
			std::clamp(YOf(level), graph.top + 4, graph.bottom - 4));
	}
	int BandAt(BPoint where) const
	{
		if (fBand >= 0 && Used(fBand) && Distance(where, DotOf(fBand)) <= kDot + 2)
			return fBand;
		int best = -1;
		float near = kDot + 2;
		for (int band = 0; band < kBandCount; band++) {
			if (!Used(band) || Distance(where, DotOf(band)) > near)
				continue;
			near = Distance(where, DotOf(band));
			best = band;
		}
		return best;
	}
	bool OverTarget(BPoint where) const
	{
		return fBand >= 0 && Used(fBand) && IsDynamic(fBand)
			&& Distance(where, DotOf(fBand, true)) <= kDot
			&& Distance(where, DotOf(fBand)) > kDot;
	}

	bool InBar(const Item& item) const
	{
		return &item >= kBarItems && &item < std::end(kBarItems);
	}
	BPoint PlaceOf(const Item& item) const
	{
		const float more = Bounds().Width() + 1 - kLeastWidth;
		if (InBar(item))
			return BPoint(item.x + (item.x >= 350 ? more : 0), item.y);
		return BPoint(item.x + floorf(more / 2),
			item.y + Bounds().bottom - kPanelHeight - kTipHeight);
	}
	BRect BoxOf(const Item& item) const
	{
		const BPoint at = PlaceOf(item);
		if (item.kind == kKnob)
			return BRect(at.x - item.size - 4, at.y - item.size - 4,
				at.x + item.size + 4, at.y + item.size + 4);
		const bool cell = item.kind == kCell || item.kind == kCellMenu
			|| item.kind == kCellToggle;
		return BRect(at.x, at.y, at.x + item.size - 1,
			at.y + (cell ? kBarHeight : kButtonHeight) - 1);
	}
	int IdOf(const Item& item) const
	{
		if (item.id >= kDoPrevious || InBar(item))
			return item.id;
		return fBand < 0 ? -1 : Of(fBand, item.id);
	}
	bool Turns(const Item& item) const { return item.kind == kKnob || item.kind == kCell; }

	bool Enabled(const Item& item) const
	{
		if (InBar(item))
			return true;
		if (fBand < 0)
			return false;
		const int type = TypeOf(fBand);
		if (item.dynamic)
			return IsDynamic(fBand);
		if (item.id == kGain || item.id == kDoDynamic)
			return HasGain(type);
		if (item.id == kQ || item.id == kOrder)
			return HasQ(type);
		return true;
	}

	std::vector<Stop> Stops() const
	{
		std::vector<Stop> stops;
		for (const Item& item : kBarItems)
			stops.push_back({ Stop::kItem, &item });
		stops.push_back({ Stop::kRangeMenu, nullptr });
		stops.push_back({ Stop::kGraph, nullptr });
		for (const Item& item : kBandItems)
			if (Enabled(item))
				stops.push_back({ Stop::kItem, &item });
		return stops;
	}

	Stop StopAt(BPoint at) const
	{
		if (RangeBox().Contains(at))
			return { Stop::kRangeMenu, nullptr };
		if (Graph().Contains(at))
			return { Stop::kGraph, nullptr };
		for (const Item& item : kBarItems)
			if (BoxOf(item).Contains(at))
				return { Stop::kItem, &item };
		if (fBand >= 0)
			for (const Item& item : kBandItems)
				if (BoxOf(item).Contains(at))
					return { Stop::kItem, &item };
		return Stop();
	}

	// Turning.

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void Turn(int id, double plain)
	{
		fEq->Turn(id, plain);
		ReadAll();
	}

	void Set(int id, double plain)
	{
		fEq->Begin(id);
		Turn(id, plain);
		fEq->End(id);
	}

	// One step of the wheel or an arrow key.
	void Step(int id, int way)
	{
		const Setting& about = About(id);
		if (!about.choices.empty()) {
			const int least = id >= kGlobalCount && InBand(id) == kOrder
				? LeastOrder(TypeOf(BandOf(id))) : 0;
			Set(id, std::clamp((int)std::lround(fShown[id]) + way, least,
				(int)about.choices.size() - 1));
			return;
		}
		Set(id, Plain(id, std::clamp(Normalized(id, fShown[id])
			+ way * (Fine() ? 0.002 : 0.02), 0.0, 1.0)));
	}

	void Move(const Stop& stop, int way)
	{
		if (stop.kind == Stop::kRangeMenu) {
			int& range = fEq->Look()[kCurveRange];
			range = std::clamp(range - way, 0, 2);
			fCurvesStale = true;
			Refresh();
			return;
		}
		if (stop.kind != Stop::kItem || !Enabled(*stop.item))
			return;
		const Item& item = *stop.item;
		if (item.id >= kDoPrevious)
			return;
		if (Turns(item))
			Step(IdOf(item), way);
		else if (item.kind == kMenu || item.kind == kCellMenu)
			Step(IdOf(item), -way);
	}

	// A click or the space bar.
	void Press(const Stop& stop)
	{
		if (stop.kind == Stop::kRangeMenu) {
			BPopUpMenu* menu = new BPopUpMenu("range", false, false);
			AddLook(menu, kCurveRange);
			Open(menu, RangeBox());
			return;
		}
		if (stop.kind != Stop::kItem || !Enabled(*stop.item))
			return;
		const Item& item = *stop.item;
		const int id = IdOf(item);
		if (item.kind == kToggle || item.kind == kCellToggle) {
			if (!InBar(item) && item.id == kStatus)
				Set(id, IsOn(fBand) ? kSkipped : kOn);
			else
				Set(id, fShown[id] > 0.5 ? 0 : 1);
		} else if (id == kDoSpectrum) {
			BPopUpMenu* menu = new BPopUpMenu("spectrum", false, false);
			AddSpectrum(menu);
			Open(menu, BoxOf(item));
		} else if (item.kind == kMenu || item.kind == kCellMenu) {
			BPopUpMenu* menu = new BPopUpMenu(item.label, false, false);
			AddChoices(menu, id);
			Open(menu, BoxOf(item));
		} else if (item.kind == kAction)
			Do(id);
	}

	void Do(int what)
	{
		const int band = fBand;
		switch (what) {
			case kDoPrevious:
			case kDoNext:
				fBand = Neighbor(what == kDoNext);
				break;
			case kDoCredits:
				fCredits = !fCredits;
				break;
			case kDoSolo:
			case kDoSideSolo:
				if (band < 0)
					return;
				if (fSolo == band && fSideSolo == (what == kDoSideSolo))
					fSolo = -1;
				else {
					fSolo = band;
					fSideSolo = what == kDoSideSolo;
				}
				break;
			case kDoRemove:
				if (band < 0)
					return;
				fBand = Neighbor(true);
				if (fBand == band)
					fBand = -1;
				fEq->RemoveBand(band);
				break;
			case kDoDynamic:
				if (band >= 0)
					fEq->SetDynamic(band, !IsDynamic(band));
				break;
			case kDoLearn:
				if (band >= 0)
					fEq->SetLearn(band, fShown[Of(band, kLearn)] < 0.5);
				break;
		}
		ReadAll();
		UpdateSolo();
		Refresh();
	}

	// The next band to the right or left in the graph, around the end.
	int Neighbor(bool right) const
	{
		std::vector<int> bands;
		for (int band = 0; band < kBandCount; band++)
			if (Used(band))
				bands.push_back(band);
		if (bands.empty())
			return -1;
		std::stable_sort(bands.begin(), bands.end(), [this](int a, int b) {
			return fShown[Of(a, kFreq)] < fShown[Of(b, kFreq)];
		});
		const int size = (int)bands.size();
		const int at = (int)(std::find(bands.begin(), bands.end(), fBand)
			- bands.begin());
		if (at == size)
			return right ? bands.front() : bands.back();
		return bands[(at + (right ? 1 : size - 1)) % size];
	}

	// As upstream: what fits the place in the graph.
	void Add(BPoint where)
	{
		const BRect graph = Graph();
		const double frequency = std::clamp(FrequencyAt((where.x - graph.left)
			/ graph.Width(), fRate), kLowest, Highest(fRate));
		const double range = CurveRange(fEq->Look()[kCurveRange]);
		const double high = (YOf(0) - where.y) / (graph.Height() / 2 - kEdge);
		int type = kPeak;
		if (where.y > graph.bottom - kEdge)
			type = kNotch;
		else if (frequency < 20 && std::fabs(high) < 0.2)
			type = kHighPass;
		else if (frequency > 10000 && std::fabs(high) < 0.2)
			type = kLowPass;
		else if (frequency < 40)
			type = kLowShelf;
		else if (frequency > 6250)
			type = kHighShelf;
		const int band = fEq->AddBand(type, frequency,
			std::clamp(high / GainPart(type), -1.0, 1.0) * range);
		if (band >= 0)
			fBand = band;
		ReadAll();
		Refresh();
	}

	void StartDrag(Drag what, BPoint where)
	{
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = what;
		fDragAt = where;
		if (what == kDragItem) {
			fDragValue = Normalized(fDragId, fShown[fDragId]);
			fEq->Begin(fDragId);
			return;
		}
		fDragPart = PartAt(fShown[Of(fBand, kFreq)], fRate);
		fDragGain = fShown[Of(fBand, what == kDragBand ? kGain : kTargetGain)];
		if (what == kDragBand)
			fEq->Begin(Of(fBand, kFreq));
		fEq->Begin(Of(fBand, what == kDragBand ? kGain : kTargetGain));
	}

	void EndDrag()
	{
		if (fDrag == kDragItem)
			fEq->End(fDragId);
		else if (fDrag == kDragBand) {
			fEq->End(Of(fBand, kFreq));
			fEq->End(Of(fBand, kGain));
		} else if (fDrag == kDragTarget)
			fEq->End(Of(fBand, kTargetGain));
		fDrag = kNoDrag;
	}

	void ReadAll()
	{
		bool changed = false;
		for (int i = 0; i < kSettingCount; i++) {
			const double now = fEq->Value(i);
			changed |= now != fShown[i];
			fShown[i] = now;
		}
		// The host may have taken the band away.
		if (fBand >= 0 && !Used(fBand) && fDrag == kNoDrag) {
			fBand = -1;
			changed = true;
		}
		if (!changed)
			return;
		fCurvesStale = true;
		UpdateSolo();
		Refresh();
	}

	void UpdateSolo()
	{
		if (fSolo >= 0 && (!Used(fSolo) || (fSideSolo && !IsDynamic(fSolo))))
			fSolo = -1;
		if (fSound)
			fSound->Solo(fSolo, fSideSolo);
	}

	void Tick()
	{
		const std::shared_ptr<Equalizer> sound = fEq->Sound();
		if (sound != fSound) {
			fSound = sound;
			if (fSound) {
				fSound->Watch(true);
				UpdateSolo();
			}
		}
		// The host or another program may have turned something.
		ReadAll();
		fEq->CheckLatency();
		if (!fSound)
			return;
		if (fSound->Rate() != fRate) {
			fRate = fSound->Rate();
			fCurves.SetRate(fRate);
			fCurvesStale = true;
			Refresh();
		}
		fSpectrum.Update(*fSound, fEq->Look(), 1e6 / kTick);
		Live();
	}

	// The graph moves by itself with the sound.
	void Live()
	{
		bool moved = false;
		for (int i = 0; i < Spectrum::kSources; i++) {
			if (!fEq->Look()[kShowPre + i])
				continue;
			const float* level = fSpectrum.Level(i);
			for (int k = 0; k < kPoints; k++)
				if (std::fabs(level[k] - fDrawn[i][k]) > 0.2f)
					moved = moved || level[k] > -110 || fDrawn[i][k] > -110;
		}
		for (int band = 0; band < kBandCount; band++) {
			if (!Used(band) || !IsDynamic(band))
				continue;
			const float gain = fSound->GainNow(band);
			if (std::fabs(gain - fGainNow[band]) > 0.02f) {
				fGainNow[band] = gain;
				fCurvesStale = moved = true;
			}
		}
		if (!moved || fStale || !fBuffer || fCredits || !fBuffer->Lock())
			return;
		Start(fCanvas);
		PaintGraph(fCanvas);
		Invalidate(Graph());
		if (fBand >= 0 && IsDynamic(fBand)) {
			const BRect box = NowBox();
			fCanvas->SetHighColor(kPanel);
			fCanvas->FillRect(box);
			PaintNow(fCanvas);
			Invalidate(box);
		}
		fCanvas->Sync();
		fBuffer->Unlock();
	}

	// The menus.

	static int LeastOrder(int type)
	{
		return type == kPeak || type == kBandPass || type == kNotch ? 1 : 0;
	}

	static void AddItem(BMenu* menu, const char* label, uint32 what, int32 id,
		float value = 0, bool marked = false)
	{
		BMessage* message = new BMessage(what);
		message->AddInt32("id", id);
		message->AddFloat("value", value);
		BMenuItem* item = new BMenuItem(label, message);
		item->SetMarked(marked);
		menu->AddItem(item);
	}

	void AddChoices(BMenu* menu, int id)
	{
		const std::vector<std::string>& choices = About(id).choices;
		const int least = id >= kGlobalCount && InBand(id) == kOrder
			? LeastOrder(TypeOf(BandOf(id))) : 0;
		for (int i = least; i < (int)choices.size(); i++)
			AddItem(menu, ChoiceText(id, i).c_str(), kMsgSet, id, i,
				std::lround(fShown[id]) == i);
	}

	void AddLook(BMenu* menu, int which)
	{
		const LookChoice& about = AboutLook(which);
		for (int i = 0; i < (int)about.choices.size(); i++)
			AddItem(menu, about.choices[i], kMsgLook, which, i,
				fEq->Look()[which] == i);
	}

	void AddSpectrum(BMenu* menu)
	{
		for (int which : { (int)kShowPre, (int)kShowPost, (int)kShowSide,
				(int)kFreeze }) {
			const bool on = fEq->Look()[which] != 0;
			AddItem(menu, AboutLook(which).name, kMsgLook, which, !on, on);
		}
		menu->AddSeparatorItem();
		for (int which = kSpectrumPlace; which <= kRange; which++) {
			BMenu* more = new BMenu(AboutLook(which).name);
			AddLook(more, which);
			menu->AddItem(more);
		}
	}

	void OpenBand(BPoint where)
	{
		BPopUpMenu* menu = new BPopUpMenu("band", false, false);
		static const struct { const char* name; int id; } kMenus[] = {
			{ "Type", kType }, { "Slope", kOrder }, { "Channels", kPlace } };
		for (const auto& each : kMenus) {
			if (each.id == kOrder && !HasQ(TypeOf(fBand)))
				continue;
			BMenu* more = new BMenu(each.name);
			AddChoices(more, Of(fBand, each.id));
			menu->AddItem(more);
		}
		menu->AddSeparatorItem();
		AddItem(menu, "On", kMsgSet, Of(fBand, kStatus), IsOn(fBand) ? kSkipped : kOn,
			IsOn(fBand));
		if (HasGain(TypeOf(fBand)))
			AddItem(menu, "Dynamic", kMsgDo, kDoDynamic, 0, IsDynamic(fBand));
		AddItem(menu, "Solo", kMsgDo, kDoSolo, 0, fSolo == fBand && !fSideSolo);
		menu->AddSeparatorItem();
		AddItem(menu, "Remove", kMsgDo, kDoRemove);
		Open(menu, BRect(where, where));
	}

	void OpenGraph(BPoint where)
	{
		BPopUpMenu* menu = new BPopUpMenu("graph", false, false);
		BMessage* add = new BMessage(kMsgAdd);
		add->AddPoint("where", where);
		menu->AddItem(new BMenuItem("Add a band here", add));
		menu->AddSeparatorItem();
		AddSpectrum(menu);
		Open(menu, BRect(where, where));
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

	// Upstream shortens these for its icons.
	static std::string ChoiceText(int id, int choice)
	{
		static const char* const kSides[] = { "Band pass", "Low pass", "High pass",
			"All" };
		if (id >= kGlobalCount && InBand(id) == kSideType)
			return kSides[choice];
		return About(id).choices[choice];
	}

	std::string TextOf(int id) const
	{
		if (!About(id).choices.empty())
			return ChoiceText(id, std::lround(fShown[id]));
		return ValueText(id, fShown[id]);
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

	void Start(BView* view)
	{
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	}

	void SetFont(BView* view, float size, bool bold)
	{
		BFont font(bold ? be_bold_font : be_plain_font);
		font.SetSize(size);
		view->SetFont(&font);
	}

	// Smaller when it does not fit in the width.
	void Text(BView* view, const std::string& text, float x, float y, float size,
		rgb_color color, alignment side = B_ALIGN_CENTER, float width = 2000,
		bool bold = false)
	{
		SetFont(view, size, bold);
		float wide = view->StringWidth(text.c_str());
		if (wide > width) {
			SetFont(view, size * width / wide, bold);
			wide = view->StringWidth(text.c_str());
		}
		view->SetHighColor(color);
		if (side == B_ALIGN_CENTER)
			x -= wide / 2;
		else if (side == B_ALIGN_RIGHT)
			x -= wide;
		view->DrawString(text.c_str(), BPoint(roundf(x), roundf(y)));
	}

	// Whether the keyboard works on it.
	bool Marked(const Stop& stop) const { return IsFocus() && fChosen == stop; }

	void Mark(BView* view, BRect box)
	{
		view->SetHighColor(kWhite);
		view->SetPenSize(1);
		view->StrokeRoundRect(box, 5, 5);
	}

	void Paint(BView* view)
	{
		Start(view);
		view->SetHighColor(kPanel);
		view->FillRect(view->Bounds());
		PaintGraph(view);
		for (const Item& item : kBarItems)
			PaintItem(view, item);
		const BPoint name = PlaceOf(kBarItems[0]);
		Text(view, "ZL Equalizer", name.x + 48, 29, 13,
			fShown[kBypass] > 0.5 ? kGrey : kWhite, B_ALIGN_LEFT, 94, true);
		PaintBand(view);
		PaintTip(view);
		if (fCredits)
			PaintCredits(view);
	}

	void UpdateCurves()
	{
		if (!fCurvesStale && fBand == fTargetOf)
			return;
		fCurvesStale = false;
		fTargetOf = fBand;
		fTarget.assign(kPoints, 0);
		fSums.assign(5, std::vector<float>());
		fBands.assign(kBandCount, std::vector<float>());
		const double scale = fShown[kGainScale] / 100;
		for (int band = 0; band < kBandCount; band++) {
			if (!Used(band))
				continue;
			const bool dynamic = IsDynamic(band);
			auto curve = [&](double gain, std::vector<float>& out) {
				out.resize(kPoints);
				fCurves.Band(TypeOf(band), (int)std::lround(fShown[Of(band, kOrder)]),
					fShown[Of(band, kFreq)], gain, fShown[Of(band, kQ)], out.data());
			};
			const double base = std::clamp(fShown[Of(band, kGain)] * scale, -30.0, 30.0);
			curve(base, fBands[band]);
			if (band == fBand && dynamic)
				curve(std::clamp(fShown[Of(band, kTargetGain)] * scale, -30.0, 30.0),
					fTarget);
			if (!IsOn(band))
				continue;
			std::vector<float> now;
			if (dynamic)
				curve(fGainNow[band], now);
			std::vector<float>& sum = fSums[std::lround(fShown[Of(band, kPlace)])];
			sum.resize(kPoints);
			for (int i = 0; i < kPoints; i++)
				sum[i] += dynamic ? now[i] : fBands[band][i];
		}
		if (fSums[0].empty())
			fSums[0].assign(kPoints, 0);
	}

	// The points of a curve, and with an end the corners below or beside it.
	std::vector<BPoint> Points(const float* level, float zero, float perLevel) const
	{
		const BRect graph = Graph();
		std::vector<BPoint> points(kPoints);
		for (int i = 0; i < kPoints; i++)
			points[i] = BPoint(graph.left + graph.Width() * i / (kPoints - 1),
				std::clamp(zero - level[i] * perLevel, graph.top - 4,
					graph.bottom + 4));
		return points;
	}

	void PaintGraph(BView* view)
	{
		UpdateCurves();
		const BRect graph = Graph();
		const int* look = fEq->Look();
		BRegion clip(graph);
		view->ConstrainClippingRegion(&clip);
		view->SetHighColor(kGround);
		view->FillRect(graph);

		// The scales.
		view->SetPenSize(1);
		for (double decade = 10; decade < Highest(fRate); decade *= 10)
			for (int i = 1; i < 10; i++) {
				const double frequency = decade * i;
				if (frequency <= kLowest || frequency >= Highest(fRate))
					continue;
				const float x = roundf(XOf(frequency));
				view->SetHighColor(kGrid);
				view->StrokeLine(BPoint(x, graph.top), BPoint(x, graph.bottom));
				if (i != 1 && i != 2 && i != 5)
					continue;
				char text[16];
				snprintf(text, sizeof(text), frequency < 1000 ? "%.0f" : "%.0fk",
					frequency < 1000 ? frequency : frequency / 1000);
				Text(view, text, x, graph.bottom - 4, 10, kDim);
			}
		const double range = CurveRange(look[kCurveRange]);
		const double top = SpectrumTop(look[kTop]);
		const double depth = -SpectrumRange(look[kRange]);
		const float high = graph.Height() - 2 * kEdge;
		for (int i = -2; i <= 2; i++) {
			const float y = roundf(YOf(range * i / 2));
			view->SetHighColor(i == 0 ? kLine : kGrid);
			view->StrokeLine(BPoint(graph.left, y), BPoint(graph.right, y));
			char text[16];
			snprintf(text, sizeof(text), "%+.0f", range * i / 2);
			Text(view, i == 0 ? "0" : text, graph.right - 6, y - 3, 10, kSum,
				B_ALIGN_RIGHT);
			snprintf(text, sizeof(text), "%.0f", top - depth * (2 - i) / 4);
			Text(view, text, graph.left + 6, y - 3, 10, kDim, B_ALIGN_LEFT);
		}

		static const rgb_color kColors[] = { kPreColor, kPostColor, kSideColor };
		const float zero = graph.top + kEdge + top * high / depth;
		for (int i = 0; i < Spectrum::kSources; i++) {
			if (!look[kShowPre + i])
				continue;
			const float* level = fSpectrum.Level(i);
			std::copy_n(level, kPoints, fDrawn[i]);
			std::vector<BPoint> points = Points(level, zero, high / depth);
			if (i == Spectrum::kPost) {
				rgb_color line = kColors[i];
				line.alpha = 200;
				view->SetHighColor(line);
				view->StrokePolygon(points.data(), kPoints, false);
			}
			points.push_back(BPoint(graph.right, graph.bottom + 4));
			points.push_back(BPoint(graph.left, graph.bottom + 4));
			view->SetHighColor(kColors[i]);
			view->FillPolygon(points.data(), (int32)points.size());
		}

		const float middle = YOf(0);
		const float perLevel = middle - YOf(1);
		if (fBand >= 0 && Used(fBand)) {
			std::vector<BPoint> points = Points(fBands[fBand].data(), middle, perLevel);
			rgb_color color = ColorOf(fBand);
			if (IsDynamic(fBand)) {
				// Where the gain may go.
				std::vector<BPoint> area = Points(fTarget.data(), middle, perLevel);
				area.insert(area.end(), points.rbegin(), points.rend());
				color.alpha = 50;
				view->SetHighColor(color);
				view->FillPolygon(area.data(), (int32)area.size());
			} else {
				std::vector<BPoint> area = points;
				area.push_back(BPoint(graph.right, middle));
				area.push_back(BPoint(graph.left, middle));
				color.alpha = 40;
				view->SetHighColor(color);
				view->FillPolygon(area.data(), (int32)area.size());
			}
			color.alpha = 220;
			view->SetHighColor(color);
			view->SetPenSize(1.2);
			view->StrokePolygon(points.data(), kPoints, false);
		}
		for (int place = 4; place >= 0; place--) {
			if (fSums[place].empty())
				continue;
			view->SetHighColor(fShown[kBypass] > 0.5 ? kGrey : kPlaceColors[place]);
			view->SetPenSize(place == 0 ? 2 : 1.6);
			view->StrokePolygon(Points(fSums[place].data(), middle, perLevel).data(),
				kPoints, false);
		}

		if (fBand >= 0 && Used(fBand) && IsDynamic(fBand)) {
			const BPoint from = DotOf(fBand);
			const BPoint to = DotOf(fBand, true);
			view->SetHighColor(ColorOf(fBand));
			// Between two pixels it would get coloured edges.
			view->SetPenSize(1);
			view->StrokeLine(BPoint(roundf(from.x), roundf(from.y)),
				BPoint(roundf(to.x), roundf(to.y)));
			view->SetHighColor(kGround);
			view->FillEllipse(to, 6, 6);
			view->SetHighColor(ColorOf(fBand));
			view->SetPenSize(1.5);
			view->StrokeEllipse(to, 6, 6);
		}
		for (int band = 0; band < kBandCount; band++)
			if (band != fBand && Used(band))
				PaintDot(view, band);
		if (fBand >= 0 && Used(fBand))
			PaintDot(view, fBand);
		else if (std::none_of(fBands.begin(), fBands.end(),
				[](const std::vector<float>& curve) { return !curve.empty(); }))
			Text(view, "Double-click to add a band", (graph.left + graph.right) / 2,
				middle - 14, 13, kGrey);

		const BRect box = RangeBox();
		view->SetHighColor(kPanel);
		view->FillRoundRect(box, 5, 5);
		Text(view, AboutLook(kCurveRange).choices[look[kCurveRange]],
			(box.left + box.right) / 2, box.top + 15.5, 11, kWhite);
		if (Marked({ Stop::kRangeMenu, nullptr }))
			Mark(view, box);
		if (Marked({ Stop::kGraph, nullptr })) {
			view->SetHighColor(kDim);
			view->SetPenSize(1);
			view->StrokeRect(graph);
		}
		view->ConstrainClippingRegion(NULL);
	}

	void PaintDot(BView* view, int band)
	{
		const BPoint at = DotOf(band);
		rgb_color color = IsOn(band) ? ColorOf(band) : kDim;
		if (fSolo >= 0 && fSolo != band)
			color = kDim;
		view->SetHighColor(color);
		view->FillEllipse(at, kDot, kDot);
		if (band == fBand || band == fOver) {
			view->SetHighColor(kWhite);
			view->SetPenSize(band == fBand ? 1.8 : 1);
			view->StrokeEllipse(at, kDot + 1, kDot + 1);
		}
		Text(view, std::to_string(band + 1), at.x, at.y + 4, 11, kDark, B_ALIGN_CENTER,
			14, true);
	}

	void PaintBand(BView* view)
	{
		const float top = Bounds().bottom - kPanelHeight - kTipHeight;
		if (fBand < 0) {
			Text(view, "No band is chosen. Click one in the graph, or double-click where "
				"there is none to add it.", Bounds().Width() / 2,
				top + kPanelHeight / 2, 13, kGrey);
			if (fSolo >= 0)
				Text(view, "Only band " + std::to_string(fSolo + 1) + " is heard. Choose "
					"it and press Solo to hear everything.", Bounds().Width() / 2,
					top + kPanelHeight / 2 + 24, 13, ColorOf(fSolo));
			return;
		}
		const float left = PlaceOf(kBandItems[0]).x - kBandItems[0].x;
		Text(view, "Band " + std::to_string(fBand + 1), left + 66, top + 30, 13,
			ColorOf(fBand), B_ALIGN_CENTER, 58, true);
		view->SetHighColor(kLine);
		view->SetPenSize(1);
		view->StrokeLine(BPoint(left + 219, top + 12), BPoint(left + 219, top + 176));
		view->StrokeLine(BPoint(left + 450, top + 12), BPoint(left + 450, top + 82));
		view->StrokeLine(BPoint(left + 226, top + 89), BPoint(left + 886, top + 89));
		for (const Item& item : kBandItems)
			PaintItem(view, item);
		if (IsDynamic(fBand))
			PaintNow(view);
	}

	BRect NowBox() const
	{
		const float top = Bounds().bottom - kPanelHeight - kTipHeight;
		const float left = PlaceOf(kBandItems[0]).x - kBandItems[0].x;
		return BRect(left + 768, top + 108, left + 890, top + 176);
	}

	// What the dynamics of the band do right now.
	void PaintNow(BView* view)
	{
		if (!fSound)
			return;
		const BRect box = NowBox();
		char text[48];
		snprintf(text, sizeof(text), "%.1f dB", fSound->GainNow(fBand));
		Text(view, "Gain now", box.left + 4, box.top + 14, 11, kGrey, B_ALIGN_LEFT);
		Text(view, text, box.right - 4, box.top + 14, 12, kWhite, B_ALIGN_RIGHT);
		const bool learns = fShown[Of(fBand, kLearn)] > 0.5;
		snprintf(text, sizeof(text), "%.1f dB", std::max(-99.9, learns
			? fSound->LearnedThreshold(fBand) : fSound->SideLoudness(fBand)));
		Text(view, learns ? "Learned" : "Hears", box.left + 4, box.top + 36, 11, kGrey,
			B_ALIGN_LEFT);
		Text(view, text, box.right - 4, box.top + 36, 12, kWhite, B_ALIGN_RIGHT);

		// From the gain to the target.
		const double from = fShown[Of(fBand, kGain)];
		const double to = fShown[Of(fBand, kTargetGain)];
		const double scale = fShown[kGainScale] / 100;
		const double way = (to - from) * scale;
		const double part = std::fabs(way) < 0.01 ? 0 : std::clamp(
			(fSound->GainNow(fBand) - from * scale) / way, 0.0, 1.0);
		const BRect bar(box.left + 4, box.top + 50, box.right - 4, box.top + 55);
		view->SetHighColor(kDark);
		view->FillRoundRect(bar, 2, 2);
		if (part > 0.01) {
			view->SetHighColor(ColorOf(fBand));
			view->FillRoundRect(BRect(bar.left, bar.top,
				bar.left + bar.Width() * part, bar.bottom), 2, 2);
		}
	}

	bool Lit(const Item& item) const
	{
		const int id = IdOf(item);
		switch (item.id) {
			case kDoSolo:
				return fSolo == fBand && fBand >= 0 && !fSideSolo;
			case kDoSideSolo:
				return fSolo == fBand && fBand >= 0 && fSideSolo;
			case kDoDynamic:
				return fBand >= 0 && IsDynamic(fBand);
			case kDoLearn:
				return fBand >= 0 && fShown[Of(fBand, kLearn)] > 0.5;
			case kDoCredits:
				return fCredits;
		}
		if (item.id >= kDoPrevious || id < 0)
			return false;
		if (InBar(item) && id == kBypass)
			return fShown[id] < 0.5;
		if (!InBar(item) && item.id == kStatus)
			return IsOn(fBand);
		return fShown[id] > 0.5;
	}

	void PaintItem(BView* view, const Item& item)
	{
		const bool marked = Marked({ Stop::kItem, &item });
		const bool enabled = Enabled(item);
		const BRect box = BoxOf(item);
		const float middle = (box.left + box.right) / 2;
		const rgb_color ink = enabled ? kWhite : kDim;
		switch (item.kind) {
			case kKnob:
				PaintKnob(view, item, enabled, marked);
				return;
			case kCellToggle:
				if (item.id == kBypass) {
					view->SetHighColor(Lit(item) ? kAccent : kDim);
					view->SetPenSize(2);
					const BPoint at(middle, 24);
					view->StrokeArc(at, 9, 9, 125, 290);
					view->StrokeLine(BPoint(at.x, at.y - 11), BPoint(at.x, at.y - 2));
				} else {
					Text(view, item.label, middle, 17, 10, kGrey, B_ALIGN_CENTER,
						item.size - 6);
					Text(view, Lit(item) ? "On" : "Off", middle, 34, 12,
						Lit(item) ? kAccent : kGrey, B_ALIGN_CENTER, item.size - 6, true);
				}
				break;
			case kCell:
			case kCellMenu:
			{
				Text(view, item.label, middle, 17, 10, kGrey, B_ALIGN_CENTER,
					item.size - 6);
				const std::string value = item.id == kDoSpectrum ? SpectrumText()
					: TextOf(item.id);
				Text(view, value, middle, 34, 12, kWhite, B_ALIGN_CENTER, item.size - 8,
					true);
				break;
			}
			case kMenu:
				view->SetHighColor(kDark);
				view->FillRoundRect(box, 5, 5);
				Text(view, IdOf(item) < 0 ? "" : TextOf(IdOf(item)), middle - 5,
					box.top + 17, 11, ink, B_ALIGN_CENTER, item.size - 24);
				view->SetHighColor(enabled ? kGrey : kDim);
				view->FillTriangle(BPoint(box.right - 13, box.top + 11),
					BPoint(box.right - 6, box.top + 11),
					BPoint(box.right - 9.5, box.top + 15));
				break;
			case kToggle:
			case kAction:
			{
				const bool lit = enabled && Lit(item);
				view->SetPenSize(1);
				view->SetHighColor(lit ? kAccent : kLine);
				if (lit)
					view->FillRoundRect(box, 5, 5);
				else
					view->StrokeRoundRect(box, 5, 5);
				if (item.id == kDoPrevious || item.id == kDoNext) {
					const float way = item.id == kDoNext ? 1 : -1;
					const float y = (box.top + box.bottom) / 2;
					view->SetHighColor(ink);
					view->FillTriangle(BPoint(middle - 3 * way, y - 5),
						BPoint(middle - 3 * way, y + 5), BPoint(middle + 4 * way, y));
				} else
					Text(view, item.label, middle, box.top + 17, 11, lit ? kDark : ink,
						B_ALIGN_CENTER, item.size - 8, true);
				break;
			}
		}
		if (marked)
			Mark(view, box.InsetByCopy(-1, -1));
	}

	std::string SpectrumText() const
	{
		static const char* const kNames[] = { "In", "Out", "Side" };
		std::string text;
		for (int i = 0; i < 3; i++)
			if (fEq->Look()[kShowPre + i])
				text += (text.empty() ? "" : " ") + std::string(kNames[i]);
		return text.empty() ? "Off" : text;
	}

	void PaintKnob(BView* view, const Item& item, bool enabled, bool marked)
	{
		const BPoint middle = PlaceOf(item);
		const int id = IdOf(item);
		const float ring = item.size;
		const float knob = ring * 0.74f;
		const rgb_color ink = enabled ? kWhite : kDim;
		const Setting& about = About(id);
		const float part = Normalized(id, fShown[id]);
		// A gain grows from the middle.
		const float from = about.least < 0 && about.most > 0
			? Normalized(id, 0) : 0;
		view->SetPenSize(3);
		view->SetHighColor(kLine);
		view->StrokeArc(middle, ring, ring, 235, -290);
		if (enabled && std::fabs(part - from) > 0.002) {
			view->SetHighColor(ColorOf(fBand));
			view->StrokeArc(middle, ring, ring, 235 - 290 * from, -290 * (part - from));
		}
		BGradientLinear shade(BPoint(middle.x, middle.y - knob),
			BPoint(middle.x, middle.y + knob));
		shade.AddColor((rgb_color){ 98, 100, 112, 255 }, 0);
		shade.AddColor((rgb_color){ 58, 60, 69, 255 }, 255);
		view->FillEllipse(middle, knob, knob, shade);
		if (marked) {
			view->SetHighColor(kWhite);
			view->SetPenSize(1);
			view->StrokeEllipse(middle, ring + 4, ring + 4);
		}
		const float angle = (-145 + 290 * part) * M_PI / 180;
		view->SetHighColor(ink);
		view->SetPenSize(2);
		view->StrokeLine(BPoint(middle.x + sinf(angle) * knob * 0.25f,
				middle.y - cosf(angle) * knob * 0.25f),
			BPoint(middle.x + sinf(angle) * knob * 0.85f,
				middle.y - cosf(angle) * knob * 0.85f));
		Text(view, item.label, middle.x, middle.y - ring - 7, 11, enabled ? kGrey : kDim,
			B_ALIGN_CENTER, 74);
		Text(view, TextOf(id), middle.x, middle.y + ring + 12, 11, ink, B_ALIGN_CENTER,
			74, true);
	}

	void PaintTip(BView* view)
	{
		const BRect box(0, Bounds().bottom - kTipHeight + 1, Bounds().right,
			Bounds().bottom);
		view->SetHighColor(kDark);
		view->FillRect(box);
		const bool hover = fDrag == kNoDrag && fHover.kind != Stop::kNone;
		const Stop& stop = hover ? fHover : fChosen;
		if (!hover && !IsFocus())
			return;
		std::string text;
		switch (stop.kind) {
			case Stop::kItem:
			{
				const Item& item = *stop.item;
				const int id = IdOf(item);
				if (id >= 0 && id < kSettingCount && item.kind != kToggle
					&& item.kind != kCellToggle)
					text = (InBar(item) || item.label[0] == '\0'
						? About(id).name : std::string(item.label)) + ": " + TextOf(id)
						+ ". ";
				text += item.tip;
				break;
			}
			case Stop::kRangeMenu:
				text = "How many dB the graph shows for the curves.";
				break;
			case Stop::kGraph:
			{
				const int band = fDrag != kNoDrag ? fBand : hover ? fOver : fBand;
				if (band >= 0) {
					text = "Band " + std::to_string(band + 1) + ": "
						+ TextOf(Of(band, kType)) + ", " + TextOf(Of(band, kFreq));
					if (HasGain(TypeOf(band)))
						text += ", " + TextOf(Of(band, kGain));
					if (HasQ(TypeOf(band)))
						text += ", Q " + TextOf(Of(band, kQ));
					text += ". Drag to move it, the wheel is for Q, a right click for "
						"more.";
				} else if (hover) {
					text = ValueText(Of(0, kFreq), FrequencyAt((fMouse.x - Graph().left)
						/ Graph().Width(), fRate)) + ". Double-click to add a band.";
				} else
					text = "Enter adds a band, Page Up and Page Down choose one.";
				break;
			}
			default:
				return;
		}
		Text(view, text, 10, box.top + 15, 11, kGrey, B_ALIGN_LEFT, box.Width() - 20);
	}

	void PaintCredits(BView* view)
	{
		static const char* const kLines[] = {
			"An equalizer with 24 bands that may follow the sound.",
			"", "zsliu98 (ZL Audio): the sound and the plug-in",
			"Google: Highway", "Native window for Kanso OS",
			"", "Version " ZL_EQUALIZER_VERSION ", license: AGPL 3",
			"https://github.com/ZL-Audio/ZLEqualizer"
		};
		const float middle = Bounds().Width() / 2;
		const float top = Bounds().Height() / 2 - 110;
		const BRect box(middle - 230, top, middle + 230, top + 200);
		view->SetHighColor(kDark);
		view->FillRoundRect(box, 8, 8);
		view->SetHighColor(kAccent);
		view->SetPenSize(1);
		view->StrokeRoundRect(box, 8, 8);
		Text(view, "ZL Equalizer", middle, top + 32, 18, kWhite, B_ALIGN_CENTER, 440,
			true);
		float y = top + 58;
		for (const char* line : kLines) {
			Text(view, line, middle, y, 13, kWhite, B_ALIGN_CENTER, 440);
			y += line[0] == '\0' ? 10 : 19;
		}
	}

	EqController*				fEq;
	std::shared_ptr<Equalizer>	fSound;
	std::unique_ptr<BBitmap>	fBuffer;
	// Belongs to fBuffer.
	BView*						fCanvas = NULL;
	BMessageRunner*				fTick = NULL;
	double						fRate = 48000;
	double						fShown[kSettingCount];

	Curves						fCurves;
	Spectrum					fSpectrum;
	bool						fCurvesStale = true;
	std::vector<std::vector<float>> fBands;		// the curve of each one that is used
	std::vector<std::vector<float>> fSums;		// for each place
	std::vector<float>			fTarget;		// of the band in fTargetOf
	int							fTargetOf = -1;
	float						fGainNow[kBandCount] = {};
	float						fDrawn[Spectrum::kSources][kPoints] = {};

	int							fBand = -1;		// the chosen one
	int							fOver = -1;		// the one under the mouse
	int							fSolo = -1;
	bool						fSideSolo = false;
	Drag						fDrag = kNoDrag;
	int							fDragId = 0;
	BPoint						fDragAt;
	double						fDragValue = 0;
	double						fDragPart = 0;
	double						fDragGain = 0;
	BPoint						fMouse;
	Stop						fChosen;	// that the keyboard works on
	Stop						fHover;		// under the mouse
	bool						fCredits = false;
	bool						fStale = true;
};

EqView::EqView(EqController* controller)
	:
	EditorView(controller),
	fEq(controller)
{
	rect = ViewRect(0, 0, (int32)kLeastWidth, (int32)kFirstHeight);
}

EqView::~EqView()
{
	Close();
}

void
EqView::Close()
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
EqView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
EqView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new PanelView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1), fEq);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
EqView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
EqView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
EqView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	size->right = std::max(size->right, size->left + (int32)kLeastWidth);
	size->bottom = std::max(size->bottom, size->top + (int32)kLeastHeight);
	return kResultTrue;
}

tresult PLUGIN_API
EqView::onSize(ViewRect* size)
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
