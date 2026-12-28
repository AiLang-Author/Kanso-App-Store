// The window of Dexed, drawn with the Interface Kit.

#include "DexedView.h"

#include "Algorithms.h"
#include "Layout.h"
#include "Pen.h"

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageFilter.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Node.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <TextControl.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <strings.h>
#include <vector>

using namespace Steinberg;

static const char* const kPlatformBView = "HaikuBView";

static const rgb_color kGround = { 24, 25, 29, 255 };
static const rgb_color kPanel = { 38, 39, 46, 255 };
static const rgb_color kLineColor = { 62, 64, 74, 255 };
static const rgb_color kWhite = { 240, 240, 244, 255 };
static const rgb_color kGrey = { 160, 162, 172, 255 };
static const rgb_color kDim = { 96, 98, 108, 255 };
static const rgb_color kDark = { 20, 21, 24, 255 };
static const rgb_color kTeal = { 72, 201, 176, 255 };		// changes another operator
static const rgb_color kAmber = { 245, 176, 65, 255 };		// is heard
static const rgb_color kRed = { 236, 112, 99, 255 };

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgSet = 'tset';
static const uint32 kMsgVoice = 'tvoi';
static const uint32 kMsgFile = 'tfil';
static const uint32 kMsgName = 'tnam';
static const uint32 kMsgNoName = 'tnon';
static const bigtime_t kTick = 40000;	// microseconds
static const int kNoticeTicks = 200;	// 8 seconds

// What the menus do, in kMsgFile.
enum {
	kNew, kRename, kStore, kOpen, kSaveVoice, kSaveBank, kCopy, kPaste, kPasteEnvelope,
	kClear
};

static const float kDragLength = 200;	// dots from end to end
static const float kCellDrag = 150;
static const float kHold = 0.12;		// of the envelope, while the key is down
static const float kShortest = 0.02;	// of the envelope, the fastest step

static const int kLowKey = 36;			// C1
static const int kHighKey = 96;			// C6
static const int kWhiteKeys = 36;
static const float kKeysLeft = 14;
static const float kKeyWidth = 27;

static const int kMostFiles = 300;		// in the menu
static const int kMostBanks = 32;		// of one file

enum Sheet { kNoSheet, kAlgorithmSheet, kPlaySheet, kCreditSheet };

// What the Tab key goes through.
struct Stop {
	enum Kind { kNone, kItem, kAlgorithms, kKeys };

	Kind		kind = kNone;
	const Item*	item = nullptr;
	int			op = 0;		// 1 to 6 in the panel of an operator

	bool operator==(const Stop&) const = default;
};

class EndingFilter : public BRefFilter {
public:
	explicit EndingFilter(const char* ending) : fEnding(ending) {}

	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos*, const char*)
		override
	{
		if (node->IsDirectory())
			return true;
		if (node->IsSymLink())
			return BEntry(ref, true).IsDirectory() || Fits(ref->name);
		return Fits(ref->name);
	}

	bool Fits(const char* name) const
	{
		const size_t length = strlen(name);
		return length > fEnding.size()
			&& strcasecmp(name + length - fEnding.size(), fEnding.c_str()) == 0;
	}

private:
	std::string	fEnding;
};

// Escape leaves the field with the name.
class EscapeFilter : public BMessageFilter {
public:
	explicit EscapeFilter(BHandler* target)
		: BMessageFilter(B_KEY_DOWN), fTarget(target)
	{
	}

	filter_result Filter(BMessage* message, BHandler**) override
	{
		const char* bytes;
		if (message->FindString("bytes", &bytes) != B_OK || bytes[0] != B_ESCAPE)
			return B_DISPATCH_MESSAGE;
		fTarget.SendMessage(kMsgNoName);
		return B_SKIP_MESSAGE;
	}

private:
	BMessenger	fTarget;
};

static bool
ReadText(const char* path, std::string& text)
{
	std::unique_ptr<FILE, int (*)(FILE*)> file(fopen(path, "rb"), fclose);
	if (!file)
		return false;
	char part[4096];
	size_t got;
	text.clear();
	while ((got = fread(part, 1, sizeof(part), file.get())) > 0
			&& text.size() < 256 * 1024)
		text.append(part, got);
	return !text.empty();
}

// The operator that was copied last, in any window.
static uint8_t sCopied[kPerOperator];
static bool sHasCopy = false;

class PanelView : public BView {
public:
	PanelView(BRect frame, DexedController* controller)
		:
		BView(frame, "Dexed", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fDexed(controller)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fChosen = { Stop::kItem, &kBarItems[1], 0 };
		ReadAll();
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
		PressKey(-1);
		delete fTick;
		fTick = NULL;
		fSound.reset();
	}

	void FrameResized(float, float) override
	{
		EndName();
		MakeBuffer();
		Refresh();
	}

	void Draw(BRect update) override
	{
		if (!fBuffer)
			return;
		if (fStale && fBuffer->Lock()) {
			Paint();
			fCanvas->Sync();
			fBuffer->Unlock();
			fStale = false;
		}
		DrawBitmap(fBuffer.get(), update, update);
	}

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		if (!focus && !fMouseKey)
			PressKey(-1);
		Refresh();
	}

	void MessageReceived(BMessage* message) override
	{
		int32 id = 0;
		int32 op = 0;
		float value = 0;
		const char* text;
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
			case kMsgVoice:
				OpenVoice(message);
				return;
			case kMsgFile:
				if (message->FindInt32("id", &id) == B_OK) {
					message->FindInt32("op", &op);
					DoFile(id, op);
				}
				return;
			case kMsgName:
				if (fName != NULL) {
					Extra extra = GetExtra();
					extra.name = std::string(fName->Text()).substr(0, kNameLength);
					EndName();
					fDexed->Keep(extra);
					ReadAll();
				}
				return;
			case kMsgNoName:
				EndName();
				return;
			case B_REFS_RECEIVED:
			{
				entry_ref ref;
				if (message->FindRef("refs", &ref) == B_OK)
					Opened(BPath(&ref).Path());
				return;
			}
			case B_SAVE_REQUESTED:
			{
				entry_ref folder;
				if (message->FindRef("directory", &folder) != B_OK
					|| message->FindString("name", &text) != B_OK)
					return;
				BPath path(&folder);
				if (path.Append(text) == B_OK)
					Save(path.Path());
				return;
			}
			case B_MOUSE_WHEEL_CHANGED:
			{
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				if (!fDragging
					&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
					&& delta != 0)
					Move(StopAt(From(where)), delta > 0 ? -1 : 1);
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
				Choose(stops[(at + (Fine() ? size - 1 : 1)) % size]);
				return;
			}
			case B_PAGE_UP:
			case B_PAGE_DOWN:
				NextPanel(bytes[0] == B_PAGE_DOWN);
				return;
			case B_SPACE:
			case B_ENTER:
				if (fChosen.kind == Stop::kKeys) {
					if (fPressed < 0) {
						fMouseKey = false;
						PressKey(fKey);
					}
				} else
					Press(fChosen);
				return;
			case B_ESCAPE:
				if (fSheet == kNoSheet)
					break;
				OpenSheet(kNoSheet);
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
				Move(fChosen, 1, bytes[0] == B_UP_ARROW);
				return;
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
				Move(fChosen, -1, bytes[0] == B_DOWN_ARROW);
				return;
		}
		BView::KeyDown(bytes, count);
	}

	void KeyUp(const char* bytes, int32 count) override
	{
		if ((bytes[0] == B_SPACE || bytes[0] == B_ENTER) && !fMouseKey) {
			PressKey(-1);
			return;
		}
		BView::KeyUp(bytes, count);
	}

	void MouseDown(BPoint where) override
	{
		where = From(where);
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		int32 clicks = 1;
		if (Window()->CurrentMessage() != NULL) {
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
			Window()->CurrentMessage()->FindInt32("clicks", &clicks);
		}
		if (fDragging || fMouseKey)
			return;
		EndName();
		if (!IsFocus())
			MakeFocus(true);
		if (fSheet == kCreditSheet) {
			OpenSheet(kNoSheet);
			return;
		}
		const Stop stop = StopAt(where);
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
			if (const int op = OperatorAt(where))
				OpenMore(op, BRect(where, where));
			return;
		}
		if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0)
			return;
		if (stop.kind == Stop::kNone) {
			if (fSheet == kAlgorithmSheet)
				OpenSheet(kNoSheet);
			return;
		}
		if (stop.kind == Stop::kKeys) {
			Choose(stop);
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			PressKey(-1);
			fMouseKey = true;
			PressAt(where);
			return;
		}
		if (stop.kind == Stop::kAlgorithms) {
			Set(kAlgorithm, AlgorithmAt(where));
			OpenSheet(kNoSheet);
			return;
		}
		const Item& item = *stop.item;
		if (item.kind == kEnvelope) {
			fPoint = PointAt(stop, where);
			fDragStop = stop;
			fDragIds = { IdOf(stop) + fPoint, IdOf(stop) + 4 + fPoint };
			StartDrag(where);
			return;
		}
		Choose(stop);
		if (item.kind != kKnob && item.kind != kCell) {
			Press(stop);
			return;
		}
		if (clicks == 2) {
			Set(IdOf(stop), About(IdOf(stop)).normal);
			return;
		}
		fDragStop = stop;
		fDragIds = { IdOf(stop) };
		StartDrag(where);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		where = From(where);
		if (fMouseKey) {
			PressAt(where);
			return;
		}
		if (!fDragging) {
			const bool away = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW;
			const Stop now = away ? Stop() : StopAt(where);
			const int over = now.kind == Stop::kAlgorithms ? AlgorithmAt(where) : -1;
			if (now == fHover && over == fOver)
				return;
			fHover = now;
			fOver = over;
			Refresh();
			return;
		}
		const double fine = Fine() ? 0.1 : 1;
		const double up = (fDragAt.y - where.y) * fine;
		const double right = (where.x - fDragAt.x) * fine;
		fDragAt = where;
		const Item& item = *fDragStop.item;
		if (item.kind == kEnvelope) {
			// To the right takes longer.
			fDragValues[0] -= right / (item.size * (1 - kHold) / 4 * (1 - kShortest * 4));
			fDragValues[1] += up / item.height;
		} else
			fDragValues[0] += up / (item.kind == kCell ? kCellDrag : kDragLength);
		for (size_t i = 0; i < fDragIds.size(); i++) {
			fDragValues[i] = std::clamp(fDragValues[i], 0.0, 1.0);
			Turn(fDragIds[i], Plain(fDragIds[i], fDragValues[i]));
		}
	}

	void MouseUp(BPoint) override
	{
		if (fMouseKey) {
			PressKey(-1);
			fMouseKey = false;
		}
		EndDrag();
	}

private:
	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }

	BPoint From(BPoint at) const { return BPoint(at.x / fScale, at.y / fScale); }

	// Where things are.

	static BPoint OperatorPlace(int op)
	{
		return BPoint((op - 1) % 3 * kOperatorWidth + 2,
			kOperatorsY + (op - 1) / 3 * kOperatorHeight);
	}
	static BRect OperatorBox(int op)
	{
		const BPoint at = OperatorPlace(op);
		return BRect(at.x + 2, at.y, at.x + kOperatorWidth - 2, at.y + kOperatorHeight - 4);
	}
	int OperatorAt(BPoint at) const
	{
		if (fSheet == kNoSheet)
			for (int op = 1; op <= kOperators; op++)
				if (OperatorBox(op).Contains(at))
					return op;
		return 0;
	}
	static BPoint PlaceOf(const Stop& stop)
	{
		const BPoint at(stop.item->x, stop.item->y);
		return stop.op > 0 ? at + OperatorPlace(stop.op) : at;
	}
	static BRect BoxOf(const Stop& stop)
	{
		const Item& item = *stop.item;
		const BPoint at = PlaceOf(stop);
		if (item.kind == kKnob)
			return BRect(at.x - item.size - 4, at.y - item.size - 14,
				at.x + item.size + 4, at.y + item.size + 13);
		return BRect(at.x, at.y, at.x + item.size,
			at.y + (item.height > 0 ? item.height : kCellHeight));
	}
	static BRect SheetBox()
	{
		return BRect(4, kOperatorsY, kWidth - 4, kOperatorsY + 2 * kOperatorHeight - 4);
	}
	static BRect AlgorithmBox(int algorithm)
	{
		const BRect sheet = SheetBox();
		const float wide = (sheet.Width() - 12) / 8;
		const float high = (sheet.Height() - 12) / 4;
		const BPoint at(sheet.left + 6 + algorithm % 8 * wide,
			sheet.top + 6 + algorithm / 8 * high);
		return BRect(at.x + 2, at.y + 2, at.x + wide - 2, at.y + high - 2);
	}
	static int AlgorithmAt(BPoint at)
	{
		for (int i = 0; i < 32; i++)
			if (AlgorithmBox(i).Contains(at))
				return i;
		return -1;
	}

	static int IdOf(const Stop& stop)
	{
		const int id = stop.item->id;
		if (stop.op == 0 || id >= kDoPrevious)
			return id;
		return id == kOperatorOn ? kOperatorOn + stop.op - 1 : Of(stop.op, id);
	}

	std::vector<Stop> Items() const
	{
		std::vector<Stop> all;
		for (const Item& item : kBarItems)
			all.push_back({ Stop::kItem, &item, 0 });
		for (const Item& item : kVoiceItems)
			all.push_back({ Stop::kItem, &item, 0 });
		if (fSheet == kPlaySheet) {
			for (const Item& item : kPlayItems)
				all.push_back({ Stop::kItem, &item, 0 });
		} else if (fSheet == kNoSheet)
			for (int op = 1; op <= kOperators; op++)
				for (const Item& item : kOperatorItems)
					all.push_back({ Stop::kItem, &item, op });
		return all;
	}

	// The points of an envelope can be reached with the numbers below it.
	std::vector<Stop> Stops() const
	{
		std::vector<Stop> stops = Items();
		stops.erase(std::remove_if(stops.begin(), stops.end(), [](const Stop& stop) {
			return stop.item->kind == kEnvelope;
		}), stops.end());
		if (fSheet == kAlgorithmSheet)
			stops.push_back({ Stop::kAlgorithms, nullptr, 0 });
		stops.push_back({ Stop::kKeys, nullptr, 0 });
		return stops;
	}

	Stop StopAt(BPoint at) const
	{
		if (fSheet == kCreditSheet)
			return Stop();
		if (at.y >= kKeysY && at.y < kKeysY + kKeysHeight && KeyAt(at) >= 0)
			return { Stop::kKeys, nullptr, 0 };
		if (fSheet == kAlgorithmSheet && AlgorithmAt(at) >= 0)
			return { Stop::kAlgorithms, nullptr, 0 };
		for (const Stop& stop : Items())
			if (BoxOf(stop).Contains(at))
				return stop;
		return Stop();
	}

	void Choose(const Stop& stop)
	{
		fChosen = stop;
		// Until the mouse moves again.
		fHover = Stop();
		Refresh();
	}

	// The next panel: the bar, the four parts of the voice, then the operators.
	void NextPanel(bool forward)
	{
		const std::vector<Stop> stops = Stops();
		std::vector<Stop> first;
		static const int kFirst[] = { kDoPrevious, kDoAlgorithm, kLfoWave, kPitchRate1,
			kOutput, kBendUp };
		int at = -1;
		for (const Stop& stop : stops) {
			if (stop.kind != Stop::kItem || (stop.op > 0
					? stop.item == &kOperatorItems[0]
					: std::find(std::begin(kFirst), std::end(kFirst), stop.item->id)
						!= std::end(kFirst)))
				first.push_back(stop);
			if (stop == fChosen)
				at = (int)first.size() - 1;
		}
		const int size = (int)first.size();
		Choose(first[(std::max(at, 0) + (forward ? 1 : size - 1)) % size]);
	}

	// Turning.

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void Turn(int id, double plain)
	{
		fDexed->Turn(id, plain);
		ReadAll();
	}

	void Set(int id, double plain)
	{
		fDexed->Set(id, plain);
		ReadAll();
	}

	void Step(int id, int way)
	{
		const Setting& about = About(id);
		double step = 1;
		if (about.smooth)
			step = (about.most - about.least) * (Fine() ? 0.002 : 0.02);
		Set(id, std::clamp(fShown[id] + way * step, about.least, about.most));
	}

	// The wheel or an arrow key.
	void Move(const Stop& stop, int way, bool upright = true)
	{
		if (stop.kind == Stop::kKeys) {
			fKey = std::clamp(fKey + way * (upright ? 12 : 1), kLowKey, kHighKey);
			Refresh();
			return;
		}
		if (stop.kind == Stop::kAlgorithms) {
			const int now = (int)fShown[kAlgorithm] + (upright ? -8 * way : way);
			if (now >= 0 && now < 32)
				Set(kAlgorithm, now);
			return;
		}
		if (stop.kind != Stop::kItem)
			return;
		const Item& item = *stop.item;
		if (item.kind == kKnob || item.kind == kCell)
			Step(IdOf(stop), way);
		else if (item.kind == kMenu)
			Step(IdOf(stop), -way);
		else if (item.id == kDoAlgorithm)
			Step(kAlgorithm, way);
		else if (item.id == kDoVoices)
			NextVoice(-way);
	}

	// A click or the space bar.
	void Press(const Stop& stop)
	{
		if (stop.kind == Stop::kAlgorithms) {
			OpenSheet(kNoSheet);
			return;
		}
		if (stop.kind != Stop::kItem)
			return;
		const Item& item = *stop.item;
		const int id = IdOf(stop);
		if (item.kind == kToggle) {
			Set(id, fShown[id] > 0.5 ? 0 : 1);
			return;
		}
		if (item.kind == kMenu) {
			BPopUpMenu* menu = new BPopUpMenu("choices", false, false);
			const std::vector<std::string>& choices = About(id).choices;
			for (int i = 0; i < (int)choices.size(); i++) {
				BMessage* message = new BMessage(kMsgSet);
				message->AddInt32("id", id);
				message->AddFloat("value", i);
				AddItem(menu, choices[i], message, std::lround(fShown[id]) == i);
			}
			Open(menu, BoxOf(stop));
			return;
		}
		switch (id) {
			case kDoPrevious: NextVoice(-1); break;
			case kDoNext: NextVoice(1); break;
			case kDoVoices: OpenVoices(BoxOf(stop)); break;
			case kDoFile: OpenFile(BoxOf(stop)); break;
			case kDoMore: OpenMore(stop.op, BoxOf(stop)); break;
			case kDoPlay: OpenSheet(fSheet == kPlaySheet ? kNoSheet : kPlaySheet); break;
			case kDoAlgorithm:
				OpenSheet(fSheet == kAlgorithmSheet ? kNoSheet : kAlgorithmSheet);
				break;
			case kDoCredits: OpenSheet(kCreditSheet); break;
			case kDoClose: OpenSheet(kNoSheet); break;
			case kDoOpenScale: Ask(kAskScale, ".scl"); break;
			case kDoOpenKeys: Ask(kAskKeys, ".kbm"); break;
			case kDoStandard: Retune(Extra(), GetExtra()); break;
		}
	}

	void OpenSheet(Sheet sheet)
	{
		fSheet = sheet;
		fHover = Stop();
		fOver = -1;
		if (sheet == kAlgorithmSheet)
			fChosen = { Stop::kAlgorithms, nullptr, 0 };
		else if (sheet == kPlaySheet)
			fChosen = { Stop::kItem, &kPlayItems[0], 0 };
		else {
			const std::vector<Stop> stops = Stops();
			if (std::find(stops.begin(), stops.end(), fChosen) == stops.end())
				fChosen = { Stop::kItem, &kVoiceItems[0], 0 };
		}
		Refresh();
	}

	void StartDrag(BPoint where)
	{
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDragging = true;
		fDragAt = where;
		fDragValues.clear();
		for (int id : fDragIds) {
			fDragValues.push_back(Normalized(id, fShown[id]));
			fDexed->Begin(id);
		}
		Refresh();
	}

	void EndDrag()
	{
		if (!fDragging)
			return;
		fDragging = false;
		for (int id : fDragIds)
			fDexed->End(id);
		Refresh();
	}

	void ReadAll()
	{
		bool changed = false;
		for (int i = 0; i < kSettingCount; i++) {
			const double now = fDexed->Value(i);
			changed = changed || now != fShown[i];
			fShown[i] = now;
		}
		const std::shared_ptr<Synth> sound = fDexed->Sound();
		if (sound && sound->ExtraVersion() != fExtraVersion) {
			fExtraVersion = sound->ExtraVersion();
			fExtra = sound->GetExtra();
			if (fExtra.number >= 0)
				fOriginal = fExtra.bank.Get(fExtra.number);
			changed = true;
		}
		if (!changed)
			return;
		fEdited = false;
		if (fExtra.number >= 0)
			for (int i = 0; i < kVoiceBytes; i++)
				fEdited = fEdited || fOriginal.bytes[i] != (int)fShown[i];
		Refresh();
	}

	Extra GetExtra() const { return fExtra; }

	void Tick()
	{
		fSound = fDexed->Sound();
		// The host or a song may have turned something.
		ReadAll();
		if (fNoticeLeft > 0 && --fNoticeLeft == 0)
			Refresh();
		if (fSound)
			Live();
	}

	// What moves by itself with the sound.
	void Live()
	{
		// The bar falls by 1.3 dB each time, and is empty below -60 dB.
		const float before = Loudness(fPeak);
		const bool red = fPeak > 1;
		fPeak = std::max(fSound->Peak(), fPeak * 0.86f);
		if (fPeak < 0.001f)
			fPeak = 0;
		const bool vu = Loudness(fPeak) != before || (fPeak > 1) != red;
		bool keys = false;
		for (int key = kLowKey; key <= kHighKey; key++) {
			const bool down = fSound->Sounds(key);
			keys = keys || down != fDown[key];
			fDown[key] = down;
		}
		bool operators[kOperators + 1] = {};
		for (int op = 1; op <= kOperators; op++) {
			const float level = Loudness(fSound->OperatorLevel(op));
			const int step = fSound->OperatorStep(op);
			operators[op] = std::fabs(level - fLevels[op]) > 0.015f || step != fSteps[op];
			if (operators[op]) {
				fLevels[op] = level;
				fSteps[op] = step;
			}
		}
		const int step = fSound->PitchStep();
		operators[0] = step != fSteps[0];
		fSteps[0] = step;
		if (fStale || !fBuffer || fSheet == kCreditSheet || !fBuffer->Lock())
			return;
		Pen pen(fCanvas, fScale);
		auto show = [this](BRect box) {
			Invalidate(BRect(floorf(box.left * fScale) - 2, floorf(box.top * fScale) - 2,
				ceilf(box.right * fScale) + 2, ceilf(box.bottom * fScale) + 2));
		};
		if (vu) {
			PaintPeak(pen);
			show(PeakBox());
		}
		if (keys) {
			PaintKeys(pen);
			show(BRect(0, kKeysY, kWidth, kKeysY + kKeysHeight));
		}
		for (int op = fSheet == kNoSheet ? 1 : 7; op <= kOperators; op++)
			if (operators[op]) {
				PaintLevel(pen, op);
				show(LevelBox(op));
				const Stop stop = { Stop::kItem, EnvelopeOf(op), op };
				PaintEnvelope(pen, stop);
				show(BoxOf(stop));
			}
		if (operators[0]) {
			const Stop stop = { Stop::kItem, EnvelopeOf(0), 0 };
			PaintEnvelope(pen, stop);
			show(BoxOf(stop));
		}
		fCanvas->Sync();
		fBuffer->Unlock();
	}

	// From 0 to 1 over 60 dB.
	static float Loudness(float level)
	{
		return level < 0.001f ? 0 : std::clamp(1 + std::log10(level) / 3, 0.f, 1.f);
	}

	static const Item* EnvelopeOf(int op)
	{
		if (op > 0) {
			for (const Item& item : kOperatorItems)
				if (item.kind == kEnvelope)
					return &item;
		}
		for (const Item& item : kVoiceItems)
			if (item.kind == kEnvelope)
				return &item;
		return nullptr;
	}

	// The keyboard.

	static bool IsBlack(int key)
	{
		return (0x54a >> (key % 12) & 1) != 0;	// C#, D#, F#, G# and A#
	}
	static BRect KeyBox(int key)
	{
		static const int kWhites[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
		const int from = key - kLowKey;
		const float x = kKeysLeft + kKeyWidth * (from / 12 * 7 + kWhites[from % 12]);
		if (IsBlack(key))
			return BRect(x + kKeyWidth - 8, kKeysY, x + kKeyWidth + 7, kKeysY + 38);
		return BRect(x + 1, kKeysY, x + kKeyWidth - 1, kKeysY + kKeysHeight - 4);
	}
	static int KeyAt(BPoint at)
	{
		for (const bool black : { true, false })
			for (int key = kLowKey; key <= kHighKey; key++)
				if (IsBlack(key) == black && KeyBox(key).Contains(at))
					return key;
		return -1;
	}

	void PressAt(BPoint where)
	{
		const int key = KeyAt(where);
		if (key == fPressed)
			return;
		if (key >= 0) {
			const BRect box = KeyBox(key);
			// Louder near the front.
			fVelocity = 30 + (int)(97 * (where.y - box.top) / box.Height());
			fKey = key;
		}
		PressKey(key);
	}

	void PressKey(int key)
	{
		const std::shared_ptr<Synth> sound = fDexed->Sound();
		if (sound && fPressed >= 0)
			sound->Release(fPressed);
		if (sound && key >= 0)
			sound->Press(key, fMouseKey ? std::clamp(fVelocity, 1, 127) : 100);
		fPressed = key;
	}

	// Voices and files.

	void Notice(const std::string& text)
	{
		fNotice = text;
		fNoticeLeft = kNoticeTicks;
		Refresh();
	}

	// What was said about the last file is not true for the next.
	void ForgetNotice()
	{
		fNotice.clear();
		fNoticeLeft = 0;
		Refresh();
	}

	void NextVoice(int way)
	{
		ForgetNotice();
		const int now = fExtra.number;
		fDexed->OpenFrom(fExtra.bank, now < 0 ? (way > 0 ? 0 : kBankVoices - 1)
			: (now + way + kBankVoices) % kBankVoices);
		ReadAll();
	}

	void OpenVoice(const BMessage* message)
	{
		ForgetNotice();
		int32 number = 0;
		int32 bank = -1;
		const char* path;
		if (message->FindInt32("number", &number) != B_OK || number < 0
			|| number >= kBankVoices)
			return;
		message->FindInt32("bank", &bank);
		if (message->FindString("path", &path) == B_OK) {
			std::vector<Bank> banks;
			std::string problem;
			if (!BanksOf(path, banks, problem) || bank < 0 || bank >= (int)banks.size()) {
				Notice(problem.empty() ? "The file has changed." : problem);
				return;
			}
			fDexed->OpenFrom(banks[bank], number);
		} else if (bank >= 0 && bank < (int)OwnBanks().size())
			fDexed->OpenFrom(OwnBanks()[bank], number);
		else
			fDexed->OpenFrom(fExtra.bank, number);
		ReadAll();
	}

	// The banks of a file. Single voices come together in one.
	static bool BanksOf(const std::string& path, std::vector<Bank>& banks,
		std::string& problem)
	{
		std::vector<Voice> voices;
		if (!ReadFile(path, banks, voices, problem))
			return false;
		if (voices.empty())
			return true;
		Bank bank;
		const std::string leaf = path.substr(path.find_last_of('/') + 1);
		bank.name = leaf.substr(0, leaf.find_last_of('.'));
		Voice init;
		init.bytes = InitVoice();
		init.name = "INIT VOICE";
		for (int i = 0; i < kBankVoices; i++)
			bank.Put(i, i < (int)voices.size() ? voices[i] : init);
		banks.push_back(bank);
		return true;
	}

	static bool Folder(entry_ref& ref)
	{
		BPath path;
		if (find_directory(B_USER_DIRECTORY, &path) != B_OK
			|| path.Append("MediaWerks/Presets/Dexed") != B_OK
			|| create_directory(path.Path(), 0755) != B_OK)
			return false;
		return get_ref_for_path(path.Path(), &ref) == B_OK;
	}

	enum Question { kAskVoices, kAskScale, kAskKeys, kAskSaveVoice, kAskSaveBank };

	void Ask(Question question, const char* ending)
	{
		fQuestion = question;
		const bool save = question >= kAskSaveVoice;
		fPanel.reset();
		fFilter.reset(new EndingFilter(ending));
		entry_ref folder;
		const bool known = Folder(folder);
		BMessenger self(this);
		fPanel.reset(new BFilePanel(save ? B_SAVE_PANEL : B_OPEN_PANEL, &self,
			known ? &folder : NULL, B_FILE_NODE, false, NULL,
			save ? NULL : fFilter.get(), false, true));
		if (save) {
			std::string name = question == kAskSaveBank ? fExtra.bank.name : fExtra.name;
			std::replace(name.begin(), name.end(), '/', '-');
			if (name.empty() || name[0] == '.')
				name = "Voice";
			fPanel->SetSaveText((name + ending).c_str());
		}
		fPanel->Show();
	}

	void Opened(const char* path)
	{
		if (path == NULL)
			return;
		ForgetNotice();
		if (fQuestion == kAskVoices) {
			std::vector<Bank> banks;
			std::string problem;
			if (!BanksOf(path, banks, problem)) {
				Notice(problem);
				return;
			}
			fDexed->OpenFrom(banks[0], 0);
			ReadAll();
			if (banks.size() > 1)
				Notice("This file has " + std::to_string(banks.size()) + " banks. Put it "
					"in MediaWerks/Presets/Dexed to find all of them in the menu.");
			return;
		}
		std::string text;
		if (!ReadText(path, text)) {
			Notice("The file cannot be read.");
			return;
		}
		Extra extra = GetExtra();
		const std::string leaf = std::string(path).substr(
			std::string(path).find_last_of('/') + 1);
		(fQuestion == kAskScale ? extra.scale : extra.keys) = text;
		(fQuestion == kAskScale ? extra.scaleName : extra.keysName) = leaf;
		Retune(extra, extra);
	}

	void Retune(const Extra& tuning, Extra extra)
	{
		const std::shared_ptr<Synth> sound = fDexed->Sound();
		std::string problem;
		if (!sound)
			return;
		if (!sound->Retune(tuning.scale, tuning.keys, problem)) {
			Notice("This tuning cannot be used. " + problem);
			return;
		}
		extra.scale = tuning.scale;
		extra.scaleName = tuning.scaleName;
		extra.keys = tuning.keys;
		extra.keysName = tuning.keysName;
		fDexed->Keep(extra);
		ReadAll();
	}

	void Save(const char* path)
	{
		const bool bank = fQuestion == kAskSaveBank;
		if (bank ? WriteBank(path, fExtra.bank) : WriteVoice(path, fDexed->Current()))
			Notice(std::string("Saved ") + path);
		else
			Notice(std::string("It could not be saved as ") + path);
	}

	void DoFile(int what, int which)
	{
		ForgetNotice();
		Extra extra = GetExtra();
		switch (what) {
			case kNew:
			{
				Voice voice;
				voice.bytes = InitVoice();
				voice.name = "INIT VOICE";
				extra.number = -1;
				fDexed->Open(voice, extra);
				break;
			}
			case kRename:
				StartName();
				return;
			case kStore:
				if (which < 0 || which >= kBankVoices)
					return;
				extra.bank.Put(which, fDexed->Current(), fDexed->OperatorsOff());
				extra.number = which;
				fDexed->Keep(extra);
				Notice("The voice is in the bank of this song now. Save bank writes the bank "
					"to a file.");
				break;
			case kOpen: Ask(kAskVoices, ".syx"); return;
			case kSaveVoice: Ask(kAskSaveVoice, ".syx"); return;
			case kSaveBank: Ask(kAskSaveBank, ".syx"); return;
			case kCopy:
				for (int i = 0; i < kPerOperator; i++)
					sCopied[i] = (uint8_t)fShown[Of(which, i)];
				sHasCopy = true;
				return;
			case kPaste:
			case kPasteEnvelope:
				if (!sHasCopy)
					return;
				for (int i = 0; i < (what == kPaste ? kPerOperator : 8); i++)
					fDexed->Set(Of(which, i), sCopied[i]);
				break;
			case kClear:
				for (int i = 0; i < kPerOperator; i++)
					fDexed->Set(Of(which, i), About(Of(which, i)).normal);
				break;
		}
		ReadAll();
	}

	// The name of the voice is typed over the old one.
	void StartName()
	{
		EndName();
		const BRect box = BoxOf({ Stop::kItem, &kBarItems[1], 0 });
		BRect frame(box.left * fScale, box.top * fScale - 2, box.right * fScale,
			box.bottom * fScale + 2);
		fName = new BTextControl(frame, "name", "Name", fExtra.name.c_str(),
			new BMessage(kMsgName));
		fName->SetDivider(40);
		AddChild(fName);
		fName->SetTarget(this);
		fName->TextView()->SetMaxBytes(kNameLength);
		fName->TextView()->AddFilter(new EscapeFilter(this));
		fName->MakeFocus(true);
		fName->TextView()->SelectAll();
	}

	void EndName()
	{
		if (fName == NULL)
			return;
		BTextControl* name = fName;
		fName = NULL;
		name->RemoveSelf();
		delete name;
		MakeFocus(true);
		Refresh();
	}

	// The menus.

	static BMenuItem* AddItem(BMenu* menu, const std::string& label, BMessage* message,
		bool marked = false, bool enabled = true)
	{
		BMenuItem* item = new BMenuItem(label.c_str(), message);
		item->SetMarked(marked);
		item->SetEnabled(enabled);
		menu->AddItem(item);
		return item;
	}

	static void AddFile(BMenu* menu, const char* label, int what, int op = 0,
		bool enabled = true)
	{
		BMessage* message = new BMessage(kMsgFile);
		message->AddInt32("id", what);
		message->AddInt32("op", op);
		AddItem(menu, label, message, false, enabled);
	}

	static std::string Numbered(int number, const std::string& name)
	{
		return std::to_string(number + 1) + "  " + name;
	}

	void AddVoices(BMenu* menu, const Bank& bank, int which, const char* path)
	{
		const bool same = bank.packed == fExtra.bank.packed;
		for (int i = 0; i < kBankVoices; i++) {
			BMessage* message = new BMessage(kMsgVoice);
			message->AddInt32("number", i);
			message->AddInt32("bank", which);
			if (path != NULL)
				message->AddString("path", path);
			AddItem(menu, Numbered(i, bank.Get(i).name), message,
				same && i == fExtra.number);
		}
	}

	void OpenVoices(BRect box)
	{
		BPopUpMenu* menu = new BPopUpMenu("voices", false, false);
		BMenu* now = new BMenu(("This bank: " + fExtra.bank.name).c_str());
		AddVoices(now, fExtra.bank, -1, NULL);
		menu->AddItem(now);
		AddMine(menu);
		menu->AddSeparatorItem();
		const std::vector<Bank>& own = OwnBanks();
		for (int i = 0; i < (int)own.size(); i++) {
			BMenu* bank = new BMenu(own[i].name.c_str());
			AddVoices(bank, own[i], i, NULL);
			menu->AddItem(bank);
		}
		Open(menu, box);
	}

	void AddMine(BMenu* menu)
	{
		entry_ref folder;
		if (!Folder(folder))
			return;
		const EndingFilter ending(".syx");
		std::vector<std::string> paths;
		BDirectory directory(&folder);
		BEntry entry;
		while ((int)paths.size() < kMostFiles && directory.GetNextEntry(&entry) == B_OK) {
			const BPath path(&entry);
			if (path.InitCheck() == B_OK && ending.Fits(path.Leaf()))
				paths.push_back(path.Path());
		}
		std::sort(paths.begin(), paths.end());
		BMenu* mine = new BMenu("My files");
		for (const std::string& path : paths) {
			std::vector<Bank> banks;
			std::string problem;
			if (!BanksOf(path, banks, problem))
				continue;
			for (int i = 0; i < std::min((int)banks.size(), kMostBanks); i++) {
				BMenu* bank = new BMenu(banks[i].name.c_str());
				AddVoices(bank, banks[i], i, path.c_str());
				mine->AddItem(bank);
			}
		}
		if (mine->CountItems() > 0)
			menu->AddItem(mine);
		else
			delete mine;
	}

	void OpenFile(BRect box)
	{
		BPopUpMenu* menu = new BPopUpMenu("file", false, false);
		AddFile(menu, "New voice", kNew);
		AddFile(menu, "Rename\u2026", kRename);
		BMenu* store = new BMenu("Store in the bank as");
		for (int i = 0; i < kBankVoices; i++)
			AddFile(store, Numbered(i, fExtra.bank.Get(i).name).c_str(), kStore, i);
		menu->AddItem(store);
		menu->AddSeparatorItem();
		AddFile(menu, "Open .syx file\u2026", kOpen);
		AddFile(menu, "Save voice\u2026", kSaveVoice);
		AddFile(menu, "Save bank\u2026", kSaveBank);
		Open(menu, box);
	}

	void OpenMore(int op, BRect box)
	{
		BPopUpMenu* menu = new BPopUpMenu("operator", false, false);
		AddFile(menu, "Copy operator", kCopy, op);
		AddFile(menu, "Paste", kPaste, op, sHasCopy);
		AddFile(menu, "Paste only the envelope", kPasteEnvelope, op, sHasCopy);
		menu->AddSeparatorItem();
		AddFile(menu, "Clear", kClear, op);
		Open(menu, box);
	}

	void Open(BPopUpMenu* menu, BRect box)
	{
		for (int i = 0; i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
		menu->SetAsyncAutoDestruct(true);
		const BRect place = ConvertToScreen(BRect(box.left * fScale, box.top * fScale,
			box.right * fScale, box.bottom * fScale));
		menu->Go(place.LeftBottom(), true, true, place, true);
	}

	void Aim(BMenuItem* item)
	{
		item->SetTarget(this);
		BMenu* menu = item->Submenu();
		for (int i = 0; menu != NULL && i < menu->CountItems(); i++)
			Aim(menu->ItemAt(i));
	}

	// The drawing.

	void MakeBuffer()
	{
		fScale = std::clamp(std::min((Bounds().Width() + 1) / kWidth,
			(Bounds().Height() + 1) / kHeight), kLeastScale, kMostScale);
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

	// Whether the keyboard works on it.
	bool Marked(const Stop& stop) const { return IsFocus() && fChosen == stop; }

	static void Mark(Pen& pen, BRect box)
	{
		pen.Color(kWhite);
		pen.Size(1);
		pen.Stroke(box.InsetByCopy(-1, -1), 4);
	}

	void Paint()
	{
		fCanvas->SetDrawingMode(B_OP_COPY);
		fCanvas->SetHighColor(kGround);
		fCanvas->FillRect(fCanvas->Bounds());
		Pen pen(fCanvas, fScale);
		pen.Color(kPanel);
		pen.Fill(BRect(0, 0, kWidth, kBarHeight));
		pen.Text("Dexed", 12, 27, 17, kWhite, B_ALIGN_LEFT, 70, true);
		static const struct { float left; float right; const char* name; } kPanels[] = {
			{ 4, 250, "Algorithm" }, { 254, 494, "LFO" },
			{ 498, 668, "Pitch envelope" }, { 672, 996, "Sound" } };
		for (const auto& each : kPanels) {
			pen.Color(kPanel);
			pen.Fill(BRect(each.left, kTopY, each.right, kTopY + kTopHeight), 5);
			pen.Text(each.name, each.left + 10, kTopY + 15, 11, kGrey, B_ALIGN_LEFT, 150,
				true);
		}
		if (fSheet == kNoSheet || fSheet == kCreditSheet)
			for (int op = 1; op <= kOperators; op++)
				PaintOperator(pen, op);
		else if (fSheet == kPlaySheet)
			PaintPlay(pen);
		else
			PaintAlgorithms(pen);
		for (const Stop& stop : Items())
			PaintItem(pen, stop);
		if (fSheet == kCreditSheet) {
			for (int op = 1; op <= kOperators; op++)
				for (const Item& item : kOperatorItems)
					PaintItem(pen, { Stop::kItem, &item, op });
		}
		PaintPeak(pen);
		PaintKeys(pen);
		PaintTip(pen);
		if (fSheet == kCreditSheet)
			PaintCredits(pen);
	}

	static BRect PeakBox() { return BRect(826, 14, 958, 28); }

	void PaintPeak(Pen& pen)
	{
		const BRect box = PeakBox();
		pen.Color(kDark);
		pen.Fill(box);
		const float part = Loudness(fPeak);
		if (part > 0) {
			pen.Color(fPeak > 1 ? kRed : kTeal);
			pen.Fill(BRect(box.left + 2, box.top + 2,
				box.left + 2 + (box.Width() - 4) * part, box.bottom - 2));
		}
	}

	bool OperatorIsOn(int op) const { return fShown[kOperatorOn + op - 1] > 0.5; }

	rgb_color ColorOf(int op) const
	{
		if (op == 0)
			return kTeal;
		if (!OperatorIsOn(op))
			return kDim;
		return IsCarrier((int)fShown[kAlgorithm], op) ? kAmber : kTeal;
	}

	std::string Frequency(int op) const
	{
		const int coarse = (int)fShown[Of(op, kCoarse)];
		const int fine = (int)fShown[Of(op, kFine)];
		char text[48];
		if (fShown[Of(op, kFixed)] > 0.5) {
			const double hertz = std::pow(10.0, coarse % 4 + fine / 100.0);
			snprintf(text, sizeof(text), hertz < 100 ? "%.2f Hz" : "%.0f Hz", hertz);
		} else
			snprintf(text, sizeof(text), "x %.2f",
				(coarse == 0 ? 0.5 : coarse) * (1 + fine / 100.0));
		return text;
	}

	void PaintOperator(Pen& pen, int op)
	{
		const BRect box = OperatorBox(op);
		pen.Color(kPanel);
		pen.Fill(box, 5);
		pen.Text(Frequency(op), box.left + 40, box.top + 20, 12,
			OperatorIsOn(op) ? kWhite : kDim, B_ALIGN_LEFT, 80, true);
		pen.Text(IsCarrier((int)fShown[kAlgorithm], op) ? "Heard" : "Changes others",
			box.left + 124, box.top + 20, 10, ColorOf(op), B_ALIGN_LEFT, 90);
		pen.Text("Level by key", box.left + 6, box.top + 160, 10, kGrey, B_ALIGN_LEFT);
		PaintScaling(pen, op);
		PaintLevel(pen, op);
	}

	static BRect LevelBox(int op)
	{
		const BPoint at = OperatorPlace(op);
		return BRect(at.x + 222, at.y + 11, at.x + 294, at.y + 20);
	}

	void PaintLevel(Pen& pen, int op)
	{
		const BRect box = LevelBox(op);
		pen.Color(kDark);
		pen.Fill(box);
		if (fLevels[op] <= 0)
			return;
		pen.Color(ColorOf(op));
		pen.Fill(BRect(box.left + 1, box.top + 1,
			box.left + 1 + (box.Width() - 2) * fLevels[op], box.bottom - 1));
	}

	// How the level goes over the keys.
	void PaintScaling(Pen& pen, int op)
	{
		const BPoint at = OperatorPlace(op);
		const BRect box(at.x + 80, at.y + 152, at.x + 324, at.y + 162);
		uint8_t bytes[kPerOperator];
		for (int i = 0; i < kPerOperator; i++)
			bytes[i] = (uint8_t)fShown[Of(op, i)];
		const float middle = (box.top + box.bottom) / 2;
		std::vector<BPoint> points;
		for (int key = 21; key <= 120; key += 3)
			points.push_back(BPoint(box.left + (key - 21) * box.Width() / 99, middle
				- std::clamp(LevelScaling(key, bytes) / 99.f, -1.f, 1.f) * 5));
		pen.Color(kLineColor);
		pen.Size(1);
		pen.Line(box.left, middle, box.right, middle);
		pen.Color(ColorOf(op));
		pen.Size(1.4);
		pen.Shape(points, false);
	}

	// The start, the four points and where the key is let go, in the box of the graph.
	std::vector<BPoint> EnvelopePoints(const Stop& stop) const
	{
		const BRect box = BoxOf(stop);
		const int id = IdOf(stop);
		const float wide = box.Width() * (1 - kHold) / 4;
		auto level = [&](int i) {
			return box.bottom - box.Height() * (float)(fShown[id + 4 + i] / 99);
		};
		std::vector<BPoint> points = { BPoint(box.left, level(3)) };
		float x = box.left;
		for (int i = 0; i < 4; i++) {
			if (i == 3) {
				x += box.Width() * kHold;
				points.push_back(BPoint(x, level(2)));
			}
			x += wide * (kShortest * 4 + (1 - kShortest * 4)
				* (float)(1 - fShown[id + i] / 99));
			points.push_back(BPoint(x, level(i)));
		}
		return points;
	}

	int PointAt(const Stop& stop, BPoint where) const
	{
		const std::vector<BPoint> points = EnvelopePoints(stop);
		static const int kPlaces[] = { 1, 2, 3, 5 };
		int best = 0;
		float near = 1e6;
		for (int i = 0; i < 4; i++) {
			const BPoint at = points[kPlaces[i]];
			const float far = hypotf(at.x - where.x, at.y - where.y);
			// Of two at the same place, the later one can be moved away.
			if (far <= near) {
				near = far;
				best = i;
			}
		}
		return best;
	}

	void PaintEnvelope(Pen& pen, const Stop& stop)
	{
		const BRect box = BoxOf(stop);
		const rgb_color color = ColorOf(stop.op);
		pen.Color(kPanel);
		pen.Fill(box.InsetByCopy(-3, -3));
		pen.Color(kDark);
		pen.Fill(box);
		pen.Size(1);
		if (stop.op == 0) {
			pen.Color(kLineColor);
			pen.Line(box.left, (box.top + box.bottom) / 2, box.right,
				(box.top + box.bottom) / 2);
		}
		const std::vector<BPoint> points = EnvelopePoints(stop);
		std::vector<BPoint> area = points;
		area.push_back(BPoint(points.back().x, box.bottom));
		area.push_back(BPoint(box.left, box.bottom));
		rgb_color pale = color;
		pale.alpha = 60;
		pen.Color(pale);
		pen.Shape(area, true);
		pen.Color(color);
		pen.Size(1.5);
		pen.Shape(points, false);
		static const int kPlaces[] = { 1, 2, 3, 5 };
		const int step = fSteps[stop.op];
		for (int i = 0; i < 4; i++) {
			const bool held = fDragging && fDragStop == stop && fPoint == i;
			// The one that the sound is going to.
			pen.Color(held || step == i ? kWhite : color);
			pen.Disc(points[kPlaces[i]], held || step == i ? 3.6 : 2.8);
		}
	}

	// As upstream draws them. The corner is the left top of a picture that is 150 wide
	// and 88 high at size 1.
	void PaintAlgorithm(Pen& pen, int algorithm, BPoint corner, float size, bool numbers)
	{
		auto line = [&](float x1, float y1, float x2, float y2) {
			pen.Line(corner.x + x1 * size, corner.y + y1 * size, corner.x + x2 * size,
				corner.y + y2 * size);
		};
		for (const int turn : { 0, 1 }) {
			for (int i = 0; i < 6; i++) {
				const Placed& at = kAlgorithms[algorithm][i];
				const int op = 6 - i;
				const float x = at.x * 25 + 3;
				const float y = at.y * 21 + 2;
				const rgb_color color = !OperatorIsOn(op) ? kDim
					: IsCarrier(algorithm, op) ? kAmber : kTeal;
				if (turn == 1) {
					const BRect box(corner.x + (x + 1) * size, corner.y + y * size,
						corner.x + (x + 15) * size, corner.y + (y + 13) * size);
					pen.Color(color);
					pen.Fill(box, 2 * size);
					if (numbers)
						pen.Text(std::to_string(op), (box.left + box.right) / 2,
							box.bottom - 3 * size, 10 * size, kDark, B_ALIGN_CENTER, 20, true);
					continue;
				}
				pen.Color(kGrey);
				pen.Size(1.2);
				switch (at.link) {
					case kDown:
						line(x + 8, y + 12, x + 8, y + 21);
						break;
					case kRight:
						line(x + 8, y + 12, x + 8, y + 18);
						line(x + 8, y + 18, x + 33, y + 18);
						break;
					case kJoin:
						line(x + 8, y + 12, x + 8, y + 18);
						break;
					case kAllThree:
						line(x - 17, y + 18, x + 8, y + 18);
						line(x - 17, y + 18, x - 17, y + 23);
						[[fallthrough]];
					case kDownRight:
						line(x + 8, y + 12, x + 8, y + 23);
						line(x + 8, y + 18, x + 33, y + 18);
						line(x + 33, y + 18, x + 33, y + 23);
						break;
					case kFarRight:
						line(x + 8, y + 12, x + 8, y + 18);
						line(x + 8, y + 18, x + 58, y + 18);
						break;
					case kLeft:
						line(x + 8, y + 12, x + 8, y + 18);
						line(x - 17, y + 18, x + 8, y + 18);
						break;
				}
				if (at.feedback == 0)
					continue;
				// From below the last of the loop around to above the first.
				const float side = at.feedback == 4 ? x - 2 : x + 19;
				const float low = at.feedback == 2 ? y + 59 : at.feedback == 3 ? y + 38
					: y + 16;
				line(x + 8, y, x + 8, y - 3);
				line(x + 8, y - 3, side, y - 3);
				line(side, y - 3, side, low);
				line(side, low, x + 8, low);
			}
		}
	}

	void PaintAlgorithms(Pen& pen)
	{
		pen.Color(kPanel);
		pen.Fill(SheetBox(), 5);
		for (int i = 0; i < 32; i++) {
			const BRect box = AlgorithmBox(i);
			const bool now = i == (int)fShown[kAlgorithm];
			pen.Color(kDark);
			pen.Fill(box, 4);
			pen.Size(now ? 2 : 1);
			pen.Color(now || i == fOver ? kWhite : kLineColor);
			pen.Stroke(box, 4);
			pen.Text(std::to_string(i + 1), box.left + 12, box.top + 14, 11,
				now ? kWhite : kGrey, B_ALIGN_CENTER, 20, true);
			PaintAlgorithm(pen, i, BPoint(box.left + 6, box.top + 10), 0.72, true);
		}
	}

	void PaintPlay(Pen& pen)
	{
		pen.Color(kPanel);
		pen.Fill(SheetBox(), 5);
		static const struct { const char* text; float x; float y; bool head; } kTexts[] = {
			{ "Playing", 24, 216, true }, { "Pitch wheel, in semitones", 40, 244, false },
			{ "Portamento", 40, 316, false }, { "Each note by itself", 40, 388, false },
			{ "What the wheels and pedals do", 336, 216, true },
			{ "Wheel", 356, 268, false }, { "Foot pedal", 356, 296, false },
			{ "Breath", 356, 324, false }, { "Aftertouch", 356, 352, false },
			{ "Tuning", 24, 456, true } };
		for (const auto& each : kTexts)
			pen.Text(each.text, each.x, each.y, each.head ? 12 : 11,
				each.head ? kWhite : kGrey, B_ALIGN_LEFT, 300, each.head);
		std::string text = "Scale: " + (fExtra.scaleName.empty()
			? std::string("twelve equal semitones") : fExtra.scaleName);
		if (!fExtra.keysName.empty())
			text += ", key map: " + fExtra.keysName;
		pen.Text(text, 40, 514, 11, kWhite, B_ALIGN_LEFT, 820);
	}

	std::string LabelOf(const Stop& stop) const
	{
		if (stop.item->id == kOperatorOn)
			return std::to_string(stop.op);
		if (stop.item->id != kDoVoices)
			return stop.item->label;
		std::string name = fExtra.name.empty() ? "No name" : fExtra.name;
		if (fExtra.number >= 0)
			name = std::to_string(fExtra.number + 1) + "  " + name;
		return name + (fEdited ? " (changed)" : "");
	}

	void PaintItem(Pen& pen, const Stop& stop)
	{
		const Item& item = *stop.item;
		const BRect box = BoxOf(stop);
		const int id = IdOf(stop);
		const float middle = (box.left + box.right) / 2;
		const float base = box.top + 14;
		const bool on = stop.op == 0 || OperatorIsOn(stop.op);
		const rgb_color ink = on ? kWhite : kGrey;
		switch (item.kind) {
			case kKnob:
				PaintKnob(pen, stop, ink);
				return;
			case kEnvelope:
				PaintEnvelope(pen, stop);
				return;
			case kCell:
				pen.Color(kDark);
				pen.Fill(box, 3);
				pen.Text(item.label, box.left + 4, base, 10, kGrey, B_ALIGN_LEFT,
					item.size - 26);
				pen.Text(ValueText(id, fShown[id]), box.right - 4, base, 11, ink,
					B_ALIGN_RIGHT, 30, true);
				break;
			case kMenu:
				pen.Color(kDark);
				pen.Fill(box, 3);
				pen.Text(ValueText(id, fShown[id]), middle - 5, base, 11, ink,
					B_ALIGN_CENTER, item.size - 20);
				PaintArrow(pen, box);
				break;
			case kToggle:
			{
				const bool lit = fShown[id] > 0.5;
				pen.Size(1);
				if (lit) {
					pen.Color(stop.op > 0 ? ColorOf(stop.op) : kTeal);
					pen.Fill(box, 3);
				} else {
					pen.Color(kLineColor);
					pen.Stroke(box, 3);
				}
				pen.Text(LabelOf(stop), middle, base, 11, lit ? kDark : kGrey,
					B_ALIGN_CENTER, item.size - 6, true);
				break;
			}
			case kAction:
				if (id == kDoAlgorithm) {
					pen.Color(kDark);
					pen.Fill(box, 4);
					pen.Text(ValueText(kAlgorithm, fShown[kAlgorithm]), box.left + 13,
						box.top + 17, 14, kWhite, B_ALIGN_CENTER, 22, true);
					PaintAlgorithm(pen, (int)fShown[kAlgorithm],
						BPoint(box.left + 6, box.top + 5), 0.98, true);
					break;
				}
				if (id == kDoVoices) {
					pen.Color(kDark);
					pen.Fill(box, 3);
					pen.Text(fExtra.bank.name, box.left + 8, base, 10, kGrey, B_ALIGN_LEFT,
						100);
					pen.Text(LabelOf(stop), box.left + 114, base, 12, kWhite, B_ALIGN_LEFT,
						168, true);
					PaintArrow(pen, box);
					break;
				}
				pen.Size(1);
				if (id == kDoPlay && fSheet == kPlaySheet) {
					pen.Color(kLineColor);
					pen.Fill(box, 3);
				}
				pen.Color(kDim);
				pen.Stroke(box, 3);
				if (id == kDoPrevious || id == kDoNext) {
					const float way = id == kDoNext ? 1 : -1;
					const float y = (box.top + box.bottom) / 2;
					pen.Color(kWhite);
					pen.Triangle(BPoint(middle - 3 * way, y - 5),
						BPoint(middle - 3 * way, y + 5), BPoint(middle + 4 * way, y));
				} else
					pen.Text(item.label, middle, base, 11, kWhite, B_ALIGN_CENTER,
						item.size - 6);
				break;
		}
		if (Marked(stop))
			Mark(pen, box);
	}

	static void PaintArrow(Pen& pen, BRect box)
	{
		pen.Color(kGrey);
		pen.Triangle(BPoint(box.right - 12, box.top + 8), BPoint(box.right - 5, box.top + 8),
			BPoint(box.right - 8.5, box.top + 12));
	}

	void PaintKnob(Pen& pen, const Stop& stop, rgb_color ink)
	{
		const Item& item = *stop.item;
		const BPoint middle = PlaceOf(stop);
		const int id = IdOf(stop);
		const float ring = item.size;
		const float knob = ring * 0.74f;
		const float part = Normalized(id, fShown[id]);
		const bool detune = stop.op > 0 && item.id == kDetune;
		// These go both ways.
		const float from = detune || id == kTune || id == kTranspose ? 0.5 : 0;
		pen.Size(2.6);
		pen.Color(kLineColor);
		pen.Arc(middle, ring, 235, -290);
		if (std::fabs(part - from) > 0.002) {
			pen.Color(ColorOf(stop.op));
			pen.Arc(middle, ring, 235 - 290 * from, -290 * (part - from));
		}
		pen.Disc(middle, knob, { 98, 100, 112, 255 }, { 58, 60, 69, 255 });
		if (Marked(stop)) {
			pen.Color(kWhite);
			pen.Size(1);
			pen.Ring(middle, ring + 3);
		}
		const float angle = (-145 + 290 * part) * M_PI / 180;
		pen.Color(ink);
		pen.Size(1.8);
		pen.Shape({ BPoint(middle.x + sinf(angle) * knob * 0.25f,
				middle.y - cosf(angle) * knob * 0.25f),
			BPoint(middle.x + sinf(angle) * knob * 0.85f,
				middle.y - cosf(angle) * knob * 0.85f) }, false);
		const float wide = ring * 2 + 12;
		pen.Text(item.label, middle.x, middle.y - ring - 5, 10, kGrey, B_ALIGN_CENTER,
			wide + 10);
		pen.Text(ValueText(id, fShown[id]), middle.x, middle.y + ring + 11, 10.5, ink,
			B_ALIGN_CENTER, wide + 10, true);
	}

	void PaintKeys(Pen& pen)
	{
		static const rgb_color kIvory = { 226, 226, 230, 255 };
		static const rgb_color kEbony = { 34, 35, 40, 255 };
		pen.Color(kGround);
		pen.Fill(BRect(0, kKeysY - 2, kWidth, kKeysY + kKeysHeight));
		const Stop keys = { Stop::kKeys, nullptr, 0 };
		for (const bool black : { false, true })
			for (int key = kLowKey; key <= kHighKey; key++) {
				if (IsBlack(key) != black)
					continue;
				const BRect box = KeyBox(key);
				pen.Color(fDown[key] ? kAmber : black ? kEbony : kIvory);
				pen.Fill(box);
				if (Marked(keys) && key == fKey) {
					pen.Color(kTeal);
					pen.Fill(BRect(box.left + 3, box.bottom - 8, box.right - 3,
						box.bottom - 3));
				} else if (key % 12 == 0)
					pen.Text(NoteName(key), (box.left + box.right) / 2, box.bottom - 5, 9,
						kEbony);
			}
	}

	void PaintTip(Pen& pen)
	{
		const BRect box(0, kHeight - kTipHeight, kWidth, kHeight);
		pen.Color(kDark);
		pen.Fill(box);
		if (fNoticeLeft > 0) {
			pen.Text(fNotice, 10, box.top + 14, 11, kAmber, B_ALIGN_LEFT, kWidth - 20);
			return;
		}
		const bool hover = !fDragging && fHover.kind != Stop::kNone;
		const Stop& stop = fDragging ? fDragStop : hover ? fHover : fChosen;
		if (!hover && !fDragging && !IsFocus())
			return;
		std::string text;
		if (stop.kind == Stop::kKeys)
			text = "Click to play, louder near the front. With Tab: the arrows choose a "
				"key, Space plays it.";
		else if (stop.kind == Stop::kAlgorithms)
			text = "Click an algorithm. Yellow operators are heard, green ones change "
				"others.";
		else if (stop.kind == Stop::kItem) {
			const Item& item = *stop.item;
			const int id = IdOf(stop);
			if (item.kind == kEnvelope && fDragging)
				text = "Rate " + std::to_string(fPoint + 1) + ": "
					+ ValueText(id + fPoint, fShown[id + fPoint]) + ", level "
					+ std::to_string(fPoint + 1) + ": "
					+ ValueText(id + 4 + fPoint, fShown[id + 4 + fPoint]) + ". ";
			else if (id < kSettingCount && item.kind != kEnvelope)
				text = About(id).name + ": " + ValueText(id, fShown[id]) + ". ";
			text += item.tip;
		}
		pen.Text(text, 10, box.top + 14, 11, kGrey, B_ALIGN_LEFT, kWidth - 20);
	}

	static void PaintCredits(Pen& pen)
	{
		static const char* const kLines[] = {
			"The sound of the Yamaha DX7, with six operators.",
			"", "Pascal Gauthier: Dexed", "Raph Levien and Google: the FM engine (msfa)",
			"Surge Synth Team: scales and MPE", "Filatov Vadim: the filter",
			"Jean-Marc Desprez and others: the voices (SynprezFM)",
			"Native window for Kanso OS",
			"", "Version " DEXED_PORT_VERSION ", license: GPL 3",
			"https://asb2m10.github.io/dexed"
		};
		const BRect box(260, 200, 740, 470);
		pen.Color(kDark);
		pen.Fill(box, 8);
		pen.Color(kTeal);
		pen.Size(1);
		pen.Stroke(box, 8);
		pen.Text("Dexed", 500, 236, 20, kWhite, B_ALIGN_CENTER, 440, true);
		float y = 264;
		for (const char* line : kLines) {
			pen.Text(line, 500, y, 13, kWhite, B_ALIGN_CENTER, 440);
			y += line[0] == '\0' ? 10 : 20;
		}
	}

	DexedController*			fDexed;
	std::shared_ptr<Synth>		fSound;
	std::unique_ptr<BBitmap>	fBuffer;
	// Belongs to fBuffer.
	BView*						fCanvas = NULL;
	BMessageRunner*				fTick = NULL;
	float						fScale = 1;
	bool						fStale = true;

	double						fShown[kSettingCount] = {};
	Extra						fExtra;
	int							fExtraVersion = -1;
	Voice						fOriginal;		// as it is in the bank
	bool						fEdited = false;

	Sheet						fSheet = kNoSheet;
	Stop						fChosen;		// that the keyboard works on
	Stop						fHover;			// under the mouse
	int							fOver = -1;		// the algorithm under the mouse
	std::string					fNotice;
	int							fNoticeLeft = 0;

	bool						fDragging = false;
	Stop						fDragStop;
	BPoint						fDragAt;
	std::vector<int>			fDragIds;
	std::vector<double>			fDragValues;
	int							fPoint = 0;		// of the envelope

	int							fKey = 60;		// chosen on the keyboard
	int							fPressed = -1;
	bool						fMouseKey = false;	// the mouse is down on a key
	int							fVelocity = 100;

	float						fPeak = 0;
	float						fLevels[kOperators + 1] = {};
	int							fSteps[kOperators + 1] = { -1, -1, -1, -1, -1, -1, -1 };
	bool						fDown[128] = {};

	std::unique_ptr<EndingFilter> fFilter;
	std::unique_ptr<BFilePanel>	fPanel;
	Question					fQuestion = kAskVoices;
	BTextControl*				fName = NULL;
};

DexedView::DexedView(DexedController* controller)
	:
	EditorView(controller),
	fDexed(controller)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

DexedView::~DexedView()
{
	Close();
}

void
DexedView::Close()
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
DexedView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
DexedView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new PanelView(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		fDexed);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
DexedView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
DexedView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
DexedView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	size->right = std::max(size->right, size->left + (int32)(kWidth * kLeastScale));
	size->bottom = std::max(size->bottom, size->top + (int32)(kHeight * kLeastScale));
	return kResultTrue;
}

tresult PLUGIN_API
DexedView::onSize(ViewRect* size)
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
