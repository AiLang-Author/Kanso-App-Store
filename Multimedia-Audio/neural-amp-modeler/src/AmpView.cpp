// The window, drawn with the Interface Kit. The places are those of the original.

#include "AmpView.h"

#include "Pen.h"

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Node.h>
#include <Path.h>
#include <PopUpMenu.h>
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

static const float kWidth = 600;
static const float kHeight = 400;
static const float kLeast = 0.6;
static const float kMost = 2.5;

static const rgb_color kGround = { 18, 17, 20, 255 };
static const rgb_color kPanel = { 32, 30, 35, 255 };
static const rgb_color kBox = { 21, 20, 23, 255 };
static const rgb_color kEdge = { 66, 64, 72, 255 };
static const rgb_color kWhite = { 242, 242, 242, 255 };
static const rgb_color kGrey = { 164, 162, 170, 255 };
static const rgb_color kDim = { 98, 96, 104, 255 };
static const rgb_color kBlue = { 80, 133, 232, 255 };
static const rgb_color kGreen = { 84, 196, 112, 255 };
static const rgb_color kRed = { 238, 100, 88, 255 };

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgFile = 'nfil';
static const uint32 kMsgAsk = 'nask';
static const bigtime_t kTick = 50000;	// microseconds
static const int kNoticeTicks = 160;	// 8 seconds
static const int kClipTicks = 20;
static const float kDragLength = 200;	// dots from end to end
static const float kLowest = -60;		// dB, the bottom of the meters
static const int kMostFiles = 300;		// in the menu

// What can be clicked, after the settings. The ones of the cab follow those of the amp.
enum {
	kPrevious = 100, kNext, kName, kFolder, kClear,
	kCabRow = 10,
	kOpenSheet = 120, kCloseSheet
};

enum Kind { kKnob, kSwitch, kChoice, kButton };

struct Item {
	int			id;
	Kind		kind;
	BRect		box;
	const char*	name;
	int			choice;		// of kOutputMode
};

static const float kKnobTop = 146;
static const float kKnobRadius = 27;

static BRect
KnobBox(float x, float y)
{
	return BRect(x - 34, y - 34, x + 34, y + 34);
}

static const Item kMainItems[] = {
	{ kInput, kKnob, KnobBox(95, kKnobTop), "Input", 0 },
	{ kGate, kKnob, KnobBox(177, kKnobTop), "Gate", 0 },
	{ kBass, kKnob, KnobBox(259, kKnobTop), "Bass", 0 },
	{ kMiddle, kKnob, KnobBox(341, kKnobTop), "Middle", 0 },
	{ kTreble, kKnob, KnobBox(423, kKnobTop), "Treble", 0 },
	{ kOutput, kKnob, KnobBox(505, kKnobTop), "Output", 0 },
	{ kGateOn, kSwitch, BRect(161, 222, 193, 238), "Noise gate", 0 },
	{ kToneOn, kSwitch, BRect(325, 222, 357, 238), "EQ", 0 },
	{ kPrevious, kButton, BRect(110, 296, 134, 324), "Previous amp in this folder", 0 },
	{ kNext, kButton, BRect(136, 296, 160, 324), "Next amp in this folder", 0 },
	{ kName, kButton, BRect(162, 296, 446, 324), "Amps in this folder", 0 },
	{ kFolder, kButton, BRect(448, 296, 474, 324), "Open an amp", 0 },
	{ kClear, kButton, BRect(476, 296, 500, 324), "Take the amp out", 0 },
	{ kCabOn, kSwitch, BRect(68, 340, 100, 356), "Cab on", 0 },
	{ kCabRow + kPrevious, kButton, BRect(110, 334, 134, 362),
		"Previous cab in this folder", 0 },
	{ kCabRow + kNext, kButton, BRect(136, 334, 160, 362), "Next cab in this folder", 0 },
	{ kCabRow + kName, kButton, BRect(162, 334, 446, 362), "Cabs in this folder", 0 },
	{ kCabRow + kFolder, kButton, BRect(448, 334, 474, 362), "Open a cab", 0 },
	{ kCabRow + kClear, kButton, BRect(476, 334, 500, 362), "Take the cab out", 0 },
	{ kOpenSheet, kButton, BRect(508, 20, 582, 42), "Settings", 0 }
};

static const Item kSheetItems[] = {
	{ kOutputMode, kChoice, BRect(40, 104, 116, 128), "Raw", kRaw },
	{ kOutputMode, kChoice, BRect(120, 104, 196, 128), "Normalized", kNormalized },
	{ kOutputMode, kChoice, BRect(200, 104, 276, 128), "Calibrated", kCalibrated },
	{ kCalibrate, kSwitch, BRect(40, 182, 72, 198), "Calibrate input", 0 },
	{ kCalibration, kKnob, KnobBox(95, 262), "Calibration", 0 },
	{ kSlim, kKnob, KnobBox(222, 262), "Size", 0 },
	{ kCloseSheet, kButton, BRect(508, 20, 582, 42), "Done", 0 }
};

static bool
Ends(const std::string& name, const char* ending)
{
	const size_t length = strlen(ending);
	return name.size() > length
		&& strcasecmp(name.c_str() + name.size() - length, ending) == 0;
}

static bool
Fits(bool cab, const std::string& name)
{
	return Ends(name, ".nam") || (cab && Ends(name, ".wav"));
}

class FileFilter : public BRefFilter {
public:
	explicit FileFilter(bool cab) : fCab(cab) {}

	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos*, const char*)
		override
	{
		return node->IsDirectory() || Fits(fCab, ref->name)
			|| (node->IsSymLink() && BEntry(ref, true).IsDirectory());
	}

private:
	bool	fCab;
};

static std::string
LeafOf(const std::string& path)
{
	return path.substr(path.find_last_of('/') + 1);
}

static std::string
FolderOf(const std::string& path)
{
	const size_t slash = path.find_last_of('/');
	return slash == std::string::npos ? "" : path.substr(0, slash);
}

static std::string
OwnFolder()
{
	BPath path;
	if (find_directory(B_USER_DIRECTORY, &path) != B_OK
		|| path.Append("MediaWerks/Presets/Neural Amp Modeler") != B_OK
		|| create_directory(path.Path(), 0755) != B_OK)
		return "";
	return path.Path();
}

class AmpPanel : public BView {
public:
	AmpPanel(BRect frame, NamPlugin* plugin)
		:
		BView(frame, "Neural Amp Modeler", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fPlugin(plugin)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		Look();
		MakeBuffer();
	}

	~AmpPanel() override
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
		fPanel.reset();
		delete fTick;
		fTick = NULL;
	}

	void FrameResized(float, float) override { MakeBuffer(); Invalidate(); }

	void Draw(BRect update) override
	{
		if (fBuffer == NULL)
			return;
		if (fBuffer->Lock()) {
			Pen pen(fCanvas, Scale());
			Paint(pen);
			fCanvas->Sync();
			fBuffer->Unlock();
		}
		DrawBitmap(fBuffer, update, update);
	}

	void MakeFocus(bool focus) override
	{
		BView::MakeFocus(focus);
		Invalidate();
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->WasDropped()) {
			Dropped(message);
			return;
		}
		bool cab = false;
		switch (message->what) {
			case kMsgTick:
				if (Look())
					Invalidate();
				return;
			case kMsgFile: {
				const char* path;
				if (message->FindBool("cab", &cab) == B_OK
					&& message->FindString("path", &path) == B_OK)
					Open(cab, path);
				return;
			}
			case kMsgAsk:
				if (message->FindBool("cab", &cab) == B_OK)
					Ask(cab);
				return;
			case B_REFS_RECEIVED: {
				const std::string path = PathOf(message, 0);
				if (!path.empty())
					Open(fAskCab, path);
				return;
			}
			case B_MOUSE_WHEEL_CHANGED: {
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				const Item* item = ItemAt(Place(where));
				if (item != NULL && item->kind == kKnob && fDrag == NULL && Works(*item)
					&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
					&& delta != 0)
					Set(item->id, PartOf(item->id, fShown[item->id])
						+ (delta > 0 ? -Step() : Step()));
				return;
			}
		}
		BView::MessageReceived(message);
	}

	void KeyDown(const char* bytes, int32 count) override
	{
		const std::vector<const Item*> items = Items();
		const Item& item = *items[std::min<size_t>(fChosen, items.size() - 1)];
		int turn = 0;
		switch (bytes[0]) {
			case B_TAB: {
				const int all = (int)items.size();
				do
					fChosen = (fChosen + (Fine() ? all - 1 : 1)) % all;
				while (!Works(*items[fChosen]));
				Invalidate();
				return;
			}
			case B_ESCAPE:
				if (!fSheet)
					break;
				ShowSheet(false);
				return;
			case B_SPACE:
			case B_ENTER:
				if (item.kind != kKnob && Works(item))
					Press(item);
				return;
			case B_UP_ARROW:
			case B_RIGHT_ARROW:
				turn = 1;
				break;
			case B_DOWN_ARROW:
			case B_LEFT_ARROW:
				turn = -1;
				break;
		}
		if (turn == 0) {
			BView::KeyDown(bytes, count);
			return;
		}
		if (!Works(item))
			return;
		if (item.kind == kKnob)
			Set(item.id, PartOf(item.id, fShown[item.id]) + turn * Step());
		else if (item.kind == kSwitch)
			Set(item.id, turn > 0 ? 1 : 0);
		else if (item.id % kCabRow == kName % kCabRow && item.id < kOpenSheet)
			Walk(item.id >= kPrevious + kCabRow, -turn);
	}

	void MouseDown(BPoint where) override
	{
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		int32 clicks = 1;
		if (Window()->CurrentMessage() != NULL) {
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
			Window()->CurrentMessage()->FindInt32("clicks", &clicks);
		}
		if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0 || fDrag != NULL)
			return;
		if (!IsFocus())
			MakeFocus(true);
		const Item* item = ItemAt(Place(where));
		if (item == NULL || !Works(*item))
			return;
		const std::vector<const Item*> items = Items();
		fChosen = std::find(items.begin(), items.end(), item) - items.begin();
		Invalidate();
		if (item->kind != kKnob) {
			Press(*item);
			return;
		}
		if (clicks == 2) {
			Set(item->id, PartOf(item->id, kSettings[item->id].normal));
			return;
		}
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fDrag = item;
		fDragAt = where.y;
		fDragPart = PartOf(item->id, fShown[item->id]);
		fPlugin->beginEdit(item->id);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		if (fDrag != NULL) {
			// Up is more. With Shift it takes ten times the way.
			const double part = (fDragAt - where.y) / (kDragLength * Scale());
			fDragAt = where.y;
			fDragPart = std::clamp(fDragPart + part * (Fine() ? 0.1 : 1), 0.0, 1.0);
			Turn(fDrag->id, fDragPart);
			return;
		}
		const Item* over = transit == B_EXITED_VIEW ? NULL : ItemAt(Place(where));
		if (over == fOver)
			return;
		fOver = over;
		SetToolTip(over != NULL && over->kind == kButton ? over->name : (const char*)NULL);
		Invalidate();
	}

	void MouseUp(BPoint) override { EndDrag(); }

private:
	float Scale() const { return (Bounds().Width() + 1) / kWidth; }
	BPoint Place(BPoint at) const { return BPoint(at.x / Scale(), at.y / Scale()); }
	static bool Fine() { return (modifiers() & B_SHIFT_KEY) != 0; }
	static double Step() { return Fine() ? 0.002 : 0.02; }

	std::vector<const Item*> Items() const
	{
		std::vector<const Item*> items;
		if (fSheet)
			for (const Item& item : kSheetItems)
				items.push_back(&item);
		else
			for (const Item& item : kMainItems)
				items.push_back(&item);
		return items;
	}

	const Item* ItemAt(BPoint at) const
	{
		for (const Item* item : Items()) {
			BRect box = item->box;
			// The name beside a switch belongs to it.
			if (item->kind == kSwitch && item->id != kCabOn)
				box = item->id == kCalibrate ? BRect(40, 178, 200, 202)
					: BRect(box.left - 20, box.top - 4, box.right + 20, box.bottom + 20);
			if (box.Contains(at))
				return item;
		}
		return NULL;
	}

	// Whether it does something with this amp.
	bool Works(const Item& item) const
	{
		const bool amp = fInfo.rate > 0;
		switch (item.id) {
			case kSlim: return fInfo.slim;
			case kOutputMode:
				return item.choice == kRaw || !amp
					|| (item.choice == kNormalized ? fInfo.loudness : fInfo.outputLevel);
			case kCalibrate: return !amp || fInfo.inputLevel;
			case kCalibration: return !amp || fInfo.inputLevel || fInfo.outputLevel;
			case kPrevious: case kNext: case kClear:
				return !fFile[0].empty();
			case kCabRow + kPrevious: case kCabRow + kNext: case kCabRow + kClear:
				return !fFile[1].empty();
		}
		return true;
	}

	// Takes over what is new. The host, the song or another window may have changed it.
	bool Look()
	{
		bool changed = false;
		for (int i = 0; i < kSettingCount; i++) {
			const double now = fPlugin->Value(i);
			changed |= now != fShown[i];
			fShown[i] = now;
		}
		const Rig::Info info = fPlugin->Sound().About();
		changed |= info.amp != fInfo.amp || info.cab != fInfo.cab || info.rate != fInfo.rate
			|| info.ampProblem != fInfo.ampProblem || info.cabProblem != fInfo.cabProblem
			|| info.slim != fInfo.slim;
		fInfo = info;
		for (int cab = 0; cab < 2; cab++) {
			const bool opening = fPlugin->Opening(cab);
			changed |= opening != fOpening[cab];
			fOpening[cab] = opening;
			// The next click goes on from the one that is on its way.
			if (opening)
				continue;
			const std::string& file = cab ? info.cab : info.amp;
			if (file != fFile[cab] && !fFile[cab].empty())
				fFrom[cab] = fFile[cab];
			fFile[cab] = file;
		}
		const std::string problem = fPlugin->TakeProblem();
		if (!problem.empty())
			Notice(problem);
		else if (fNoticeTicks > 0 && --fNoticeTicks == 0) {
			fNotice.clear();
			changed = true;
		}
		for (int i = 0; i < 3; i++) {
			const double peak = fPlugin->Sound().TakePeak(i);
			const float level = peak > 0 ? std::max(20 * log10(peak), (double)kLowest)
				: kLowest;
			const float now = std::max(level, std::max(fLevel[i] - 1.5f, kLowest));
			changed |= now != fLevel[i];
			fLevel[i] = now;
			const int clip = peak >= 1 ? kClipTicks : std::max(fClip[i] - 1, 0);
			changed |= (clip > 0) != (fClip[i] > 0);
			fClip[i] = clip;
		}
		return changed || !problem.empty();
	}

	void Notice(const std::string& text)
	{
		fNotice = text;
		fNoticeTicks = kNoticeTicks;
		Invalidate();
	}

	void EndDrag()
	{
		if (fDrag != NULL)
			fPlugin->endEdit(fDrag->id);
		fDrag = NULL;
	}

	void Turn(int id, double part)
	{
		if (part == PartOf(id, fShown[id]))
			return;
		fPlugin->Turn(id, part);
		fShown[id] = fPlugin->Value(id);
		Invalidate();
	}

	void Set(int id, double part)
	{
		fPlugin->beginEdit(id);
		Turn(id, std::clamp(part, 0.0, 1.0));
		fPlugin->endEdit(id);
	}

	void ShowSheet(bool show)
	{
		fSheet = show;
		fChosen = 0;
		fOver = NULL;
		SetToolTip((const char*)NULL);
		Invalidate();
	}

	void Press(const Item& item)
	{
		if (item.kind == kSwitch) {
			Set(item.id, fShown[item.id] >= 0.5 ? 0 : 1);
			return;
		}
		if (item.kind == kChoice) {
			Set(item.id, PartOf(item.id, item.choice));
			return;
		}
		if (item.id == kOpenSheet || item.id == kCloseSheet) {
			ShowSheet(item.id == kOpenSheet);
			return;
		}
		const bool cab = item.id >= kPrevious + kCabRow;
		switch (item.id - (cab ? kCabRow : 0)) {
			case kPrevious: Walk(cab, -1); break;
			case kNext: Walk(cab, 1); break;
			case kName: ShowFiles(cab, item.box); break;
			case kFolder: Ask(cab); break;
			case kClear: Open(cab, ""); break;
		}
	}

	void Open(bool cab, const std::string& path)
	{
		fNotice.clear();
		fNoticeTicks = 0;
		fFile[cab] = path;
		fFrom[cab].clear();
		fOpening[cab] = true;
		fPlugin->Open(cab, path);
		Invalidate();
	}

	// The files next to the one in use, of the same kind.
	std::vector<std::string> Files(bool cab) const
	{
		std::string folder = FolderOf(fFile[cab]);
		const char* ending = cab ? ".wav" : ".nam";
		if (folder.empty())
			folder = OwnFolder();
		else if (cab && Ends(fFile[cab], ".nam"))
			ending = ".nam";
		std::vector<std::string> files;
		BDirectory directory(folder.c_str());
		entry_ref ref;
		while (directory.GetNextRef(&ref) == B_OK)
			if (Ends(ref.name, ending) && ref.name[0] != '.')
				files.push_back(folder + "/" + ref.name);
		std::sort(files.begin(), files.end(),
			[](const std::string& a, const std::string& b) {
				const int order = strcasecmp(a.c_str(), b.c_str());
				return order != 0 ? order < 0 : a < b;
			});
		return files;
	}

	void Walk(bool cab, int way)
	{
		if (fFile[cab].empty())
			return;
		const std::vector<std::string> files = Files(cab);
		if (files.empty()) {
			Notice("There are no others in this folder.");
			return;
		}
		const int count = (int)files.size();
		auto at = std::find(files.begin(), files.end(), fFrom[cab]);
		if (at == files.end())
			at = std::find(files.begin(), files.end(), fFile[cab]);
		int next = way > 0 ? 0 : count - 1;
		if (at != files.end())
			next = ((int)(at - files.begin()) + way + count) % count;
		if (files[next] == fFile[cab])
			Notice("There are no others in this folder.");
		else
			Open(cab, files[next]);
	}

	void ShowFiles(bool cab, BRect box)
	{
		const std::vector<std::string> files = Files(cab);
		if (files.empty()) {
			Ask(cab);
			return;
		}
		BPopUpMenu* menu = new BPopUpMenu("files", false, false);
		menu->SetFont(be_plain_font);
		for (int i = 0; i < std::min((int)files.size(), kMostFiles); i++) {
			BMessage* message = new BMessage(kMsgFile);
			message->AddBool("cab", cab);
			message->AddString("path", files[i].c_str());
			BMenuItem* item = new BMenuItem(LeafOf(files[i]).c_str(), message);
			item->SetMarked(files[i] == fFile[cab]);
			menu->AddItem(item);
		}
		menu->AddSeparatorItem();
		BMessage* ask = new BMessage(kMsgAsk);
		ask->AddBool("cab", cab);
		menu->AddItem(new BMenuItem("Open another\u2026", ask));
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		BRect place(box.left * Scale(), box.top * Scale(), box.right * Scale(),
			box.bottom * Scale());
		ConvertToScreen(&place);
		menu->Go(place.LeftBottom(), true, true, place, true);
	}

	void Ask(bool cab)
	{
		fAskCab = cab;
		fPanel.reset();
		fFilter.reset(new FileFilter(cab));
		std::string folder = FolderOf(fFile[cab]);
		if (folder.empty() || !BEntry(folder.c_str()).Exists())
			folder = OwnFolder();
		entry_ref start;
		const bool known = !folder.empty()
			&& get_ref_for_path(folder.c_str(), &start) == B_OK;
		BMessenger self(this);
		fPanel.reset(new BFilePanel(B_OPEN_PANEL, &self, known ? &start : NULL,
			B_FILE_NODE, false, NULL, fFilter.get(), false, true));
		fPanel->Window()->SetTitle(cab ? "Open a cab" : "Open an amp");
		fPanel->Show();
	}

	static std::string PathOf(BMessage* message, int32 which)
	{
		entry_ref ref;
		if (message->FindRef("refs", which, &ref) != B_OK)
			return "";
		const BPath path(&ref);
		return path.InitCheck() == B_OK ? path.Path() : "";
	}

	void Dropped(BMessage* message)
	{
		const BPoint at = Place(ConvertFromScreen(message->DropPoint()));
		bool used = false;
		std::string path;
		for (int32 i = 0; !(path = PathOf(message, i)).empty(); i++) {
			const bool wav = Ends(path, ".wav");
			if (!Fits(true, path))
				continue;
			// A cab can be a .nam file too, for those who drop it there.
			Open(wav || (!fSheet && at.y >= 330), path);
			used = true;
		}
		if (!used)
			Notice("It opens .nam files, and .wav files as cabs.");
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

	void Paint(Pen& pen)
	{
		pen.Color(kGround);
		pen.Fill(BRect(-1, -1, kWidth + 1, kHeight + 1));
		pen.Color(kPanel);
		pen.Fill(BRect(8, 8, kWidth - 9, kHeight - 9), 8);
		pen.Color(kEdge);
		pen.Size(1);
		pen.Stroke(BRect(8, 8, kWidth - 9, kHeight - 9), 8);
		if (fSheet)
			PaintSheet(pen);
		else
			PaintMain(pen);
		const std::vector<const Item*> items = Items();
		for (size_t i = 0; i < items.size(); i++) {
			const Item& item = *items[i];
			switch (item.kind) {
				case kKnob: PaintKnob(pen, item); break;
				case kSwitch: PaintSwitch(pen, item); break;
				default: PaintButton(pen, item); break;
			}
			// What the keyboard works on.
			if (IsFocus() && i == fChosen) {
				pen.Color(kWhite);
				pen.Size(1);
				if (item.kind == kKnob)
					pen.Ring(BPoint(item.box.left + 34, item.box.top + 34),
						kKnobRadius + 3);
				else
					pen.Stroke(item.box.InsetByCopy(-2, -2), 5);
			}
		}
	}

	void PaintMain(Pen& pen)
	{
		pen.Text("NEURAL AMP MODELER", kWidth / 2, 62, 25, kWhite, B_ALIGN_CENTER, 400,
			true);
		PaintMeter(pen, 26, 0);
		PaintMeter(pen, 562, 1);
		PaintMeter(pen, 571, 2);
		pen.Text("In", 30, 296, 10, kGrey);
		pen.Text("Out", 570, 296, 10, kGrey);

		std::string text = fNotice;
		if (text.empty() && !fInfo.ampProblem.empty())
			text = fInfo.ampProblem;
		else if (text.empty() && !fInfo.cabProblem.empty())
			text = fInfo.cabProblem;
		if (!text.empty())
			pen.Text(Short(text, 110), kWidth / 2, 283, 12, kRed, B_ALIGN_CENTER, 480);
		pen.Text("Amp", 84, 314, 12, kGrey);
		pen.Text("Cab", 84, 372, 10, fShown[kCabOn] >= 0.5 ? kGrey : kDim);
	}

	void PaintSheet(Pen& pen)
	{
		pen.Text("Settings", 40, 48, 20, kWhite, B_ALIGN_LEFT, 300, true);
		pen.Text("Output level", 40, 92, 13, kWhite, B_ALIGN_LEFT, 240, true);
		const int mode = (int)std::lround(fShown[kOutputMode]);
		pen.Text(mode == kRaw ? "As the amp was captured"
			: mode == kNormalized ? "All amps equally loud" : "As loud as the real amp", 40,
			146, 11, kGrey, B_ALIGN_LEFT, 240);
		pen.Text("Calibrate input", 82, 195, 13,
			fInfo.rate == 0 || fInfo.inputLevel ? kWhite : kDim, B_ALIGN_LEFT, 180);
		pen.Text("Level of your interface", 95, 338, 10, kGrey, B_ALIGN_CENTER, 116);
		pen.Text(fInfo.slim ? "1 is best, 0 is fastest" : "Not with this amp", 222, 338, 10,
			kGrey, B_ALIGN_CENTER, 116);

		pen.Color(kEdge);
		pen.Size(1);
		pen.Line(306, 72, 306, 340);
		pen.Text("This amp", 326, 92, 13, kWhite, B_ALIGN_LEFT, 240, true);
		float y = 114;
		const auto line = [&](const std::string& text) {
			pen.Text(text, 326, y, 12, kGrey, B_ALIGN_LEFT, 244);
			y += 19;
		};
		if (fInfo.rate == 0)
			line("No amp is open.");
		else {
			char rate[48];
			snprintf(rate, sizeof(rate), "Captured at %d Hz", (int)fInfo.rate);
			line(Short(LeafOf(fInfo.amp), 44));
			line(rate);
			line(fInfo.loudness ? "Knows how loud it is" : "Does not say how loud it is");
			line(fInfo.inputLevel ? "Input can be calibrated"
				: "Input cannot be calibrated");
			line(fInfo.outputLevel ? "Output can be calibrated"
				: "Output cannot be calibrated");
		}
		y = 240;
		pen.Text("About", 326, y, 13, kWhite, B_ALIGN_LEFT, 240, true);
		y += 22;
		line("Neural Amp Modeler " NAM_PORT_VERSION " by Steven Atkinson");
		line("Window by the Kanso project");
		line("Amps and cabs to download: tone3000.com");
	}

	static std::string Short(std::string text, size_t most)
	{
		std::replace(text.begin(), text.end(), '\n', ' ');
		if (text.size() <= most)
			return text;
		// Not in the middle of a letter.
		while (most > 0 && ((unsigned char)text[most] & 0xc0) == 0x80)
			most--;
		return text.substr(0, most) + "\u2026";
	}

	static BPoint On(BPoint middle, float radius, float part)
	{
		const float angle = (-150 + 300 * part) * M_PI / 180;
		return BPoint(middle.x + sinf(angle) * radius, middle.y - cosf(angle) * radius);
	}

	void PaintKnob(Pen& pen, const Item& item)
	{
		const bool works = Works(item);
		const bool on = works && (item.id != kGate || fShown[kGateOn] >= 0.5)
			&& (item.id < kBass || item.id > kTreble || fShown[kToneOn] >= 0.5);
		const BPoint at(item.box.left + 34, item.box.top + 34);
		const float part = PartOf(item.id, fShown[item.id]);
		pen.Text(item.name, at.x, at.y - 42, 13, on ? kWhite : kDim, B_ALIGN_CENTER, 80,
			true);
		pen.Size(3.5);
		pen.Color(kBox);
		pen.Arc(at, kKnobRadius, 240, -300);
		if (part > 0.002) {
			pen.Color(on ? kBlue : kDim);
			pen.Arc(at, kKnobRadius, 240, -300 * part);
		}
		static const rgb_color kTop = { 82, 80, 90, 255 };
		static const rgb_color kBottom = { 40, 38, 44, 255 };
		static const rgb_color kLit = { 98, 96, 108, 255 };
		pen.Disc(at, kKnobRadius - 6, works && fOver == &item ? kLit : kTop, kBottom);
		const BPoint from = On(at, 9, part);
		const BPoint to = On(at, kKnobRadius - 9, part);
		pen.Color(on ? kWhite : kDim);
		pen.Size(2.5);
		pen.Shape({ from, to }, false);

		char value[32];
		const char* unit = kSettings[item.id].unit;
		snprintf(value, sizeof(value), item.id == kSlim ? "%.2f" : "%.1f%s%s",
			fShown[item.id], unit[0] != 0 ? " " : "", unit);
		pen.Text(value, at.x, at.y + 46, 12, on ? kGrey : kDim, B_ALIGN_CENTER, 78);
	}

	void PaintSwitch(Pen& pen, const Item& item)
	{
		const bool on = fShown[item.id] >= 0.5;
		const bool works = Works(item);
		const float middle = (item.box.top + item.box.bottom) / 2;
		pen.Color(!works ? kBox : on ? kBlue : kBox);
		pen.Fill(item.box, 8);
		pen.Color(kEdge);
		pen.Size(1);
		pen.Stroke(item.box, 8);
		pen.Color(works ? kWhite : kDim);
		pen.Disc(BPoint(on ? item.box.right - 8 : item.box.left + 8, middle), 5.5);
		if (item.id == kGateOn || item.id == kToneOn)
			pen.Text(item.name, (item.box.left + item.box.right) / 2, item.box.bottom + 15,
				12, on ? kGrey : kDim);
	}

	void PaintButton(Pen& pen, const Item& item)
	{
		const BRect box = item.box;
		const BPoint at((box.left + box.right) / 2, (box.top + box.bottom) / 2);
		const bool works = Works(item);
		const bool chosen = item.kind == kChoice
			&& std::lround(fShown[item.id]) == item.choice;
		static const rgb_color kOver = { 48, 46, 54, 255 };
		pen.Color(chosen ? works ? kBlue : kEdge : works && fOver == &item ? kOver : kBox);
		pen.Fill(box, 4);
		pen.Color(kEdge);
		pen.Size(1);
		pen.Stroke(box, 4);
		const rgb_color color = works ? kWhite : kDim;
		if (item.kind == kChoice || item.id >= kOpenSheet) {
			pen.Text(item.name, at.x, at.y + 4, 12, color, B_ALIGN_CENTER,
				box.Width() - 8);
			return;
		}
		const bool cab = item.id >= kPrevious + kCabRow;
		pen.Color(color);
		pen.Size(1.6);
		switch (item.id - (cab ? kCabRow : 0)) {
			case kPrevious:
				pen.Triangle(BPoint(at.x + 4, at.y - 5), BPoint(at.x + 4, at.y + 5),
					BPoint(at.x - 4, at.y));
				break;
			case kNext:
				pen.Triangle(BPoint(at.x - 4, at.y - 5), BPoint(at.x - 4, at.y + 5),
					BPoint(at.x + 4, at.y));
				break;
			case kFolder:
				pen.Shape({ BPoint(at.x - 7, at.y + 5), BPoint(at.x - 7, at.y - 5),
					BPoint(at.x - 2, at.y - 5), BPoint(at.x, at.y - 3),
					BPoint(at.x + 7, at.y - 3), BPoint(at.x + 7, at.y + 5),
					BPoint(at.x - 7, at.y + 5) }, false);
				break;
			case kClear:
				pen.Shape({ BPoint(at.x - 4, at.y - 4), BPoint(at.x + 4, at.y + 4) },
					false);
				pen.Shape({ BPoint(at.x - 4, at.y + 4), BPoint(at.x + 4, at.y - 4) },
					false);
				break;
			case kName: {
				const bool bad = !(cab ? fInfo.cabProblem : fInfo.ampProblem).empty();
				std::string text = LeafOf(fFile[cab]);
				rgb_color ink = kWhite;
				if (text.empty()) {
					text = cab ? "Open a cab, or drop a .wav here"
						: "Open an amp, or drop a .nam here";
					ink = kGrey;
				} else {
					text = Short(text.substr(0, text.find_last_of('.')), 60);
					if (fOpening[cab]) {
						text = "Opening " + text;
						ink = kGrey;
					} else if (bad)
						ink = kRed;
					else if (cab && fShown[kCabOn] < 0.5)
						ink = kDim;
				}
				pen.Text(text, at.x, at.y + 5, 13, ink, B_ALIGN_CENTER, box.Width() - 14);
				break;
			}
		}
	}

	void PaintMeter(Pen& pen, float x, int which)
	{
		const float top = 96, bottom = 282;
		pen.Color(kBox);
		pen.Fill(BRect(x, top, x + 7, bottom));
		const float part = (fLevel[which] - kLowest) / -kLowest;
		if (part > 0) {
			pen.Color(kGreen);
			pen.Fill(BRect(x, bottom - (bottom - top) * std::min(part, 1.0f), x + 7,
				bottom));
		}
		pen.Color(fClip[which] > 0 ? kRed : kBox);
		pen.Fill(BRect(x, top - 7, x + 7, top - 2));
	}

	NamPlugin*					fPlugin;
	BBitmap*					fBuffer = NULL;
	BView*						fCanvas = NULL;
	BMessageRunner*				fTick = NULL;
	std::unique_ptr<FileFilter>	fFilter;
	// Goes before the filter does.
	std::unique_ptr<BFilePanel>	fPanel;
	bool						fAskCab = false;

	// What the window shows.
	double						fShown[kSettingCount] = {};
	Rig::Info					fInfo;
	std::string					fFile[2];		// also while it is being opened
	// One that could not be opened. The way to the next one goes on from there.
	std::string					fFrom[2];
	bool						fOpening[2] = {};
	float						fLevel[3] = { kLowest, kLowest, kLowest };
	int							fClip[3] = {};
	std::string					fNotice;
	int							fNoticeTicks = 0;

	bool						fSheet = false;
	size_t						fChosen = 0;	// the item that the keyboard works on
	const Item*					fOver = NULL;
	const Item*					fDrag = NULL;
	float						fDragAt = 0;
	double						fDragPart = 0;
};

AmpView::AmpView(NamPlugin* plugin)
	:
	EditorView(plugin),
	fPlugin(plugin)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

AmpView::~AmpView()
{
	Close();
}

void
AmpView::Close()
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
AmpView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0 ? kResultTrue
		: kResultFalse;
}

tresult PLUGIN_API
AmpView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	const bool locked = holder->LockLooper();
	fView = new AmpPanel(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1), fPlugin);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
AmpView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
AmpView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
AmpView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	const float scale = std::clamp(std::min(size->getWidth() / kWidth,
		size->getHeight() / kHeight), kLeast, kMost);
	size->right = size->left + (int32)lroundf(kWidth * scale);
	size->bottom = size->top + (int32)lroundf(kHeight * scale);
	return kResultTrue;
}

tresult PLUGIN_API
AmpView::onSize(ViewRect* size)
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
