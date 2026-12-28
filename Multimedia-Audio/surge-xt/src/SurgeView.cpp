// The window of Surge XT, drawn with the Interface Kit. The places of the settings come
// from the engine, which has them for upstream's own window.

#include "SurgeView.h"

#include "LuaSupport.h"
#include "Pen.h"
#include "SkinModel.h"
#include "dsp/Oscillator.h"
#include "dsp/modulators/FormulaModulationHelper.h"
#include "dsp/modulators/LFOModulationSource.h"
#include "dsp/modulators/MSEGModulationHelper.h"
#include "dsp/oscillators/AliasOscillator.h"
#include "sst/filters/HalfRateFilter.h"

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <TextView.h>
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

static const float kWidth = 904;
static const float kHeight = 648;
static const float kLeastScale = 0.8;
static const float kMostScale = 3;
static const float kKeysY = 572;
static const float kKeysHeight = 56;
static const float kTipY = 630;

static const rgb_color kGround = { 24, 25, 29, 255 };
static const rgb_color kPanel = { 38, 39, 46, 255 };
static const rgb_color kLineColor = { 62, 64, 74, 255 };
static const rgb_color kWhite = { 240, 240, 244, 255 };
static const rgb_color kGrey = { 168, 170, 180, 255 };
static const rgb_color kDim = { 124, 126, 138, 255 };
static const rgb_color kDark = { 16, 17, 20, 255 };
static const rgb_color kOrange = { 255, 146, 43, 255 };
static const rgb_color kBlue = { 86, 170, 255, 255 };		// modulation
static const rgb_color kGreen = { 96, 200, 120, 255 };

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgSet = 'sset';
static const uint32 kMsgSound = 'ssnd';
static const uint32 kMsgWave = 'swav';
static const uint32 kMsgSlot = 'sslt';
static const uint32 kMsgOption = 'sopt';
static const uint32 kMsgName = 'snam';
static const bigtime_t kTick = 40000;	// microseconds
static const int kNoticeTicks = 200;	// 8 seconds

static const uint32 kMsgShape = 'sshp';
static const uint32 kMsgTuning = 'stun';

static const BRect kWaveBox(6, 84, 143, 157);		// of the oscillator
static const BRect kLfoBox(312, 482, 594, 562);
static const BRect kSheetBox(2, 62, 902, 470);
static const BRect kCurveBox(40, 104, 884, 446);

static const int kLowKey = 24;			// C0
static const int kHighKey = 108;		// C7
static const int kWhiteKeys = 50;

enum ItemKind {
	kSlide,			// from left to right
	kUpright,
	kSwitch,
	kChoice,		// opens a menu
	kNumber,		// drag up and down
	kSource,		// of modulation
	kMacroValue,
	kSlot,			// of an effect
	kOscillator,
	kStep,			// of the step sequencer
	kPartial,		// of an oscillator that adds sines
	kAction
};

enum {
	kDoPrevious, kDoNext, kDoSounds, kDoSave, kDoWave, kDoRoute, kDoEdit, kDoTuning,
	// in the editors
	kDoClose, kDoShapes, kDoLoop, kDoLength, kDoEnds, kDoSnap, kDoApply, kDoRevert
};

enum Sheet { kNoSheet, kCurveSheet, kFormulaSheet };

// What the menus of the curve do, in kMsgShape. From kShapeType on, the type of a part.
enum {
	kShapeVoice, kShapeSteps, kShapeSaw, kShapeSine, kShapeMirror, kShapeDelete,
	kShapeLoopStart, kShapeLoopEnd, kShapeStraight, kShapeOnce, kShapeLoop,
	kShapeLoopGate, kShapeStepStart, kShapeStepEnd, kShapeGate,
	kShapeSnap = 40,		// and the number of parts of 1
	kShapeType = 100
};

enum { kTuneScale, kTuneKeys, kTuneStandard, kTuneFile };

struct Item {
	ItemKind	kind;
	int			id;
	BRect		box;
	std::string	label;
};

// Options of a setting, in kMsgOption.
enum { kNormal, kTempoSync, kExtend, kDeactivate, kAbsolute, kClearRoutes };

// In the order of the buttons.
static const struct { int source; const char* name; } kSources[] = {
	{ ms_lfo1, "LFO 1" }, { ms_lfo2, "LFO 2" }, { ms_lfo3, "LFO 3" },
	{ ms_lfo4, "LFO 4" }, { ms_lfo5, "LFO 5" }, { ms_lfo6, "LFO 6" },
	{ ms_slfo1, "S-LFO 1" }, { ms_slfo2, "S-LFO 2" }, { ms_slfo3, "S-LFO 3" },
	{ ms_slfo4, "S-LFO 4" }, { ms_slfo5, "S-LFO 5" }, { ms_slfo6, "S-LFO 6" },
	{ ms_filtereg, "Filter EG" }, { ms_ampeg, "Amp EG" },
	{ ms_velocity, "Velocity" }, { ms_releasevelocity, "Rel. vel." },
	{ ms_keytrack, "Keytrack" }, { ms_lowest_key, "Low key" },
	{ ms_highest_key, "High key" }, { ms_latest_key, "Last key" },
	{ ms_aftertouch, "Channel AT" }, { ms_polyaftertouch, "Poly AT" },
	{ ms_pitchbend, "Bend" }, { ms_modwheel, "Wheel" }, { ms_breath, "Breath" },
	{ ms_expression, "Expression" }, { ms_sustain, "Sustain" }, { ms_timbre, "Timbre" },
	{ ms_alternate_bipolar, "Alternate" }, { ms_alternate_unipolar, "Alt. uni" },
	{ ms_random_bipolar, "Random" }, { ms_random_unipolar, "Rand. uni" }
};

static const struct { MSEGStorage::segment::Type type; const char* name; } kCurveTypes[] = {
	{ MSEGStorage::segment::HOLD, "Hold" },
	{ MSEGStorage::segment::LINEAR, "Line" },
	{ MSEGStorage::segment::QUAD_BEZIER, "Bezier" },
	{ MSEGStorage::segment::SCURVE, "S-curve" },
	{ MSEGStorage::segment::BUMP, "Bump" },
	{ MSEGStorage::segment::SINE, "Sine" },
	{ MSEGStorage::segment::TRIANGLE, "Triangle" },
	{ MSEGStorage::segment::SAWTOOTH, "Sawtooth" },
	{ MSEGStorage::segment::SQUARE, "Square" },
	{ MSEGStorage::segment::STAIRS, "Stairs" },
	{ MSEGStorage::segment::SMOOTH_STAIRS, "Smooth stairs" },
	{ MSEGStorage::segment::BROWNIAN, "Brownian bridge" }
};

class EndingFilter : public BRefFilter {
public:
	explicit EndingFilter(const char* ending) : fEnding(ending) {}

	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos*, const char*)
		override
	{
		if (node->IsDirectory() || (node->IsSymLink() && BEntry(ref, true).IsDirectory()))
			return true;
		const size_t length = strlen(ref->name);
		return length > fEnding.size() && strcasecmp(ref->name + length - fEnding.size(),
			fEnding.c_str()) == 0;
	}

private:
	std::string	fEnding;
};

static bool
IsLfo(int source)
{
	return source >= ms_lfo1 && source <= ms_slfo6;
}

class SurgePanel : public BView {
public:
	SurgePanel(BRect frame, SurgePlugin* plugin)
		:
		BView(frame, "Surge XT", B_FOLLOW_NONE,
			B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
		fSurge(plugin),
		fSound(plugin->Sound())
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		Build();
		MakeBuffer();
	}

	~SurgePanel() override
	{
		delete fTick;
		delete fPanel;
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
	}

	void FrameResized(float, float) override
	{
		EndName();
		MakeBuffer();
		PlaceEditor();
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
					&& message->FindFloat("value", &value) == B_OK && fSound->Has(id))
					Set(id, value);
				return;
			case kMsgSound:
				if (message->FindInt32("id", &id) == B_OK)
					OpenSound(id);
				return;
			case kMsgWave:
				if (message->FindInt32("id", &id) == B_OK
					&& id < (int)Storage().wt_list.size()) {
					Oscillator().wt.queue_id = id;
					fSurge->Touched();
				}
				return;
			case kMsgSlot:
				if (message->FindInt32("id", &id) == B_OK)
					TurnSlot(id);
				return;
			case kMsgOption:
				Option(message);
				return;
			case kMsgName:
				SaveSound();
				return;
			case kMsgShape:
				if (message->FindInt32("what", &id) == B_OK)
					Shape(id);
				return;
			case kMsgTuning:
				Tune(message);
				return;
			case B_REFS_RECEIVED:
			{
				entry_ref ref;
				if (message->FindRef("refs", &ref) == B_OK)
					OpenTuning(BPath(&ref).Path());
				return;
			}
			case B_MOUSE_WHEEL_CHANGED:
			{
				BPoint where;
				uint32 buttons;
				GetMouse(&where, &buttons, false);
				float delta = 0;
				const Item* item = ItemAt(From(where));
				if (!fDragging && item != nullptr
					&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK
					&& delta != 0)
					Move(*item, delta > 0 ? -1 : 1);
				return;
			}
		}
		BView::MessageReceived(message);
	}

	void KeyDown(const char* bytes, int32 count) override
	{
		if (bytes[0] == B_ESCAPE && (fRouting || fName != NULL)) {
			EndName();
			fRouting = false;
			Refresh();
			return;
		}
		if (bytes[0] == B_ESCAPE && fSheet != kNoSheet) {
			OpenSheet(kNoSheet);
			return;
		}
		BView::KeyDown(bytes, count);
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
		if (KeyAt(where) >= 0) {
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			fMouseKey = true;
			PressAt(where);
			return;
		}
		if (fSheet == kCurveSheet && kCurveBox.InsetByCopy(-10, -10).Contains(where)) {
			PressCurve(where, (buttons & B_SECONDARY_MOUSE_BUTTON) != 0, clicks);
			return;
		}
		const Item* found = ItemAt(where);
		if (found == nullptr)
			return;
		const Item item = *found;		// the list may change below
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
			OpenOptions(item);
			return;
		}
		if (Turns(item)) {
			if (clicks == 2) {
				Normal(item);
				return;
			}
			if (fRouting && item.kind != kNumber && !CanRoute(item)) {
				if (item.kind == kSlide || item.kind == kUpright) {
					Notice(std::string(SourceName()) + " cannot change this.");
					return;
				}
			}
			SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
			fDrag = item;
			fDragging = true;
			fDragAt = where;
			fDragRoute = CanRoute(item);
			fDragValue = fDragRoute ? Depth(item.id) : ValueOf(item);
			if (!fDragRoute && !Paints(item))
				fSurge->Begin(IdOf(item));
			if (Paints(item))
				DragStep(where);
			Refresh();
			return;
		}
		Press(item);
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage*) override
	{
		where = From(where);
		if (fMouseKey) {
			PressAt(where);
			return;
		}
		if (fPoint >= 0) {
			DragCurve(where);
			return;
		}
		if (!fDragging) {
			const bool away = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW;
			const Item* item = away ? nullptr : ItemAt(where);
			const int now = item == nullptr ? -1 : (int)(item - fItems.data());
			if (now != fHover) {
				fHover = now;
				Refresh();
			}
			return;
		}
		if (Paints(fDrag)) {
			DragStep(where);
			return;
		}
		const double fine = (modifiers() & B_SHIFT_KEY) != 0 ? 0.1 : 1;
		double way = 0;
		if (fDrag.kind == kSlide || fDrag.kind == kMacroValue)
			way = (where.x - fDragAt.x) / (fDrag.box.Width() - 10);
		else
			way = (fDragAt.y - where.y) / (fDrag.kind == kNumber ? 200
				: fDrag.box.Height() - 14);
		fDragAt = where;
		fDragValue = std::clamp(fDragValue + way * fine, fDragRoute ? -1.0 : 0.0, 1.0);
		if (fDragRoute)
			SetDepth(fDrag.id, fDragValue);
		else
			fSurge->Turn(IdOf(fDrag), fDragValue);
		Refresh();
	}

	void MouseUp(BPoint) override
	{
		if (fMouseKey) {
			PressKey(-1);
			fMouseKey = false;
		}
		if (fPoint >= 0) {
			fPoint = -1;
			fHeldTime = 0;
			Refresh();
			fSurge->Touched();
		}
		EndDrag();
	}

private:
	using Setting = ::Parameter;

	SurgeSynthesizer& Engine() const { return fSound->Engine(); }
	SurgeStorage& Storage() const { return Engine().storage; }
	SurgePatch& Patch() const { return Storage().getPatch(); }
	int Scene() const { return Patch().scene_active.val.i; }
	OscillatorStorage& Oscillator() const { return Patch().scene[Scene()].osc[fOsc]; }
	LFOStorage& Lfo() const { return Patch().scene[Scene()].lfo[fLfo - ms_lfo1]; }
	StepSequencerStorage& Steps() const
	{
		return Patch().stepsequences[Scene()][fLfo - ms_lfo1];
	}
	MSEGStorage& Curve() const { return Patch().msegs[Scene()][fLfo - ms_lfo1]; }
	FormulaModulatorStorage& Formula() const
	{
		return Patch().formulamods[Scene()][fLfo - ms_lfo1];
	}
	bool Adds() const
	{
		return Oscillator().type.val.i == ot_alias
			&& Oscillator().p[AliasOscillator::ao_wave].val.i == AliasOscillator::aow_additive;
	}
	const Setting* About(int id) const
	{
		return id >= 0 && id < fSound->CountSettings() ? Patch().param_ptr[id] : nullptr;
	}
	const char* SourceName() const { return modsource_names_button[fSource]; }

	BPoint From(BPoint at) const { return BPoint(at.x / fScale, at.y / fScale); }

	// Which settings are in the window, and where.

	static BPoint PlaceOf(const Surge::Skin::Connector& connector)
	{
		BPoint at(connector.payload->posx, connector.payload->posy);
		if (!connector.payload->parentId.empty())
			at += PlaceOf(Surge::Skin::Connector::connectorByID(
				connector.payload->parentId));
		return at;
	}

	bool Shown(const Setting& setting) const
	{
		if (setting.ctrltype == ct_none || (setting.scene > 0
				&& setting.scene != Scene() + 1))
			return false;
		if (setting.ctrlgroup == cg_OSC)
			return setting.ctrlgroup_entry == fOsc;
		if (setting.ctrlgroup == cg_LFO)
			return setting.ctrlgroup_entry == fLfo;
		if (setting.ctrlgroup == cg_FX)
			return setting.ctrlgroup_entry == fSlot;
		// The third and fourth are in the places of the first two.
		const std::string name = setting.ui_identifier;
		const bool late = fSlot == fxslot_send3 || fSlot == fxslot_send4;
		if (name == "scene.send_fx_1" || name == "scene.send_fx_2"
			|| name == "global.fx1_return" || name == "global.fx2_return")
			return !late;
		if (name == "scene.send_fx_3" || name == "scene.send_fx_4"
			|| name == "global.fx3_return" || name == "global.fx4_return")
			return late;
		return true;
	}

	void Build()
	{
		fItems.clear();
		fHover = -1;
		for (int id = 0; id < fSound->CountSettings(); id++) {
			const Setting* setting = About(id);
			if (setting == nullptr || !Shown(*setting))
				continue;
			const Surge::Skin::Connector connector
				= Surge::Skin::Connector::connectorByID(setting->ui_identifier);
			if (!connector.payload || connector.payload->posx < 0)
				continue;
			BPoint at = PlaceOf(connector);
			at.y += setting->posy_offset * 10;
			float wide = connector.payload->w;
			float high = connector.payload->h;
			Item item = { kChoice, id, BRect(), setting->get_name() };
			if (setting->valtype == vt_float || wide <= 0) {
				const bool upright = connector.payload->parentId == "lfo.envelope.panel"
					|| ((setting->ctrlstyle
					| connector.payload->controlStyleFlags)
						& Surge::ParamConfig::kVertical) != 0;
				if (upright)
					item.label = ShortName(setting->ui_identifier);
				item.kind = upright ? kUpright : kSlide;
				wide = upright ? 20 : 140;
				high = upright ? (connector.payload->parentId
					== "lfo.envelope.panel" ? 74 : 84) : 20;
			} else if (setting->valtype == vt_bool)
				item.kind = kSwitch;
			else if (connector.payload->defaultComponent.payload->internalClassname
					== "CNumberField")
				item.kind = kNumber;
			else if (item.label.empty())
				item.label = "Type";
			if (std::strcmp(setting->ui_identifier, "lfo.shape") == 0)
				wide = 70, high = 20;
			item.box = BRect(at.x, at.y, at.x + wide - 1, at.y + high - 1);
			if (fSheet == kNoSheet || !kSheetBox.Contains(BPoint(
					(item.box.left + item.box.right) / 2, (item.box.top + item.box.bottom) / 2)))
				fItems.push_back(item);
		}
		Add(kAction, kDoPrevious, 157, 12, 22, 28, "");
		Add(kAction, kDoSounds, 181, 12, 300, 28, "");
		Add(kAction, kDoNext, 483, 12, 22, 28, "");
		Add(kAction, kDoSave, 509, 12, 40, 28, "Save");
		Add(kAction, kDoTuning, 762, 549, 136, 18, Storage().isStandardTuning
			? "Standard tuning" : "Own tuning");
		const int shape = Lfo().shape.val.i;
		if (shape == lt_mseg || shape == lt_formula)
			Add(kAction, kDoEdit, 235, 504, 69, 20, fSheet != kNoSheet ? "Close" : "Edit");
		if (shape == lt_stepseq)
			for (int i = 0; i < n_stepseqsteps; i++)
				Add(kStep, i, 312 + i * 17.5, 482, 16.5, 80, "");
		if (fSheet != kNoSheet) {
			BuildSheet();
			return;
		}
		if (Adds())
			for (int i = 0; i < AliasOscillator::n_additive_partials; i++)
				Add(kPartial, i, 6 + i * 8.6, 84, 7.6, 73, "");
		for (int i = 0; i < n_oscs; i++)
			Add(kOscillator, i, 6 + i * 46, 66, 44, 14, std::to_string(i + 1));
		Add(kAction, kDoWave, 6, 160, 137, 18, "");
		static const char* const kChains[] = { "A", "B", "S", "G" };
		for (int i = 0; i < n_fx_slots; i++)
			Add(kSlot, fxslot_order[i], 762 + i % 4 * 34, 74 + i / 4 * 15, 32, 13,
				kChains[i / 4] + std::to_string(i % 4 + 1));
		for (int i = 0; i < kMacros; i++) {
			std::string name = Patch().CustomControllerLabel[i];
			if (name.empty() || name == "-")
				name = "Macro " + std::to_string(i + 1);
			Add(kSource, ms_ctrl1 + i, 4 + i * 83, 399, 81, 13, name);
			Add(kMacroValue, i, 4 + i * 83, 413, 81, 11, "");
		}
		Add(kAction, kDoRoute, 670, 399, 82, 25, "Route");
		for (int i = 0; i < (int)std::size(kSources); i++)
			Add(kSource, kSources[i].source, 4 + i % 16 * 46.8, 427 + i / 16 * 17, 45.5, 15,
				kSources[i].name);
	}

	// Four letters are what fits.
	static std::string ShortName(const std::string& id)
	{
		static const std::map<std::string, std::string> kNames = {
			{ "mixer.level_o1", "O1" }, { "mixer.level_o2", "O2" },
			{ "mixer.level_o3", "O3" }, { "mixer.level_ring12", "1x2" },
			{ "mixer.level_ring23", "2x3" }, { "mixer.level_noise", "Noi" },
			{ "mixer.level_prefiltergain", "Gain" }, { "filter.keytrack_1", "Key1" },
			{ "filter.keytrack_2", "Key2" }, { "filter.highpass", "HP" },
			{ "filter.waveshaper_drive", "Driv" }, { "filter.envmod_1", ">F1" },
			{ "filter.envmod_2", ">F2" }, { "scene.velocity_sensitivity", "Vel" },
			{ "scene.gain", "Gain" }
		};
		const auto found = kNames.find(id);
		if (found != kNames.end())
			return found->second;
		const std::string part = id.substr(id.rfind('.') + 1);
		return part == "attack" ? "A" : part == "decay" ? "D" : part == "sustain" ? "S"
			: part == "release" ? "R" : part == "hold" ? "H" : part == "delay" ? "Del"
			: part;
	}

	void Add(ItemKind kind, int id, float x, float y, float wide, float high,
		const std::string& label)
	{
		fItems.push_back({ kind, id, BRect(x, y, x + wide, y + high), label });
	}

	const Item* ItemAt(BPoint at) const
	{
		for (const Item& item : fItems)
			if (item.box.Contains(at) && (item.id != kDoWave || item.kind != kAction
					|| uses_wavetabledata(Oscillator().type.val.i)))
				return &item;
		return nullptr;
	}

	// Turning.

	static bool Paints(const Item& item)
	{
		return item.kind == kStep || item.kind == kPartial;
	}
	static bool Turns(const Item& item)
	{
		return item.kind == kSlide || item.kind == kUpright || item.kind == kNumber
			|| item.kind == kMacroValue || Paints(item);
	}
	static int IdOf(const Item& item)
	{
		return item.kind == kMacroValue ? kMacroFirst + item.id : item.id;
	}
	double ValueOf(const Item& item) const
	{
		if (item.kind == kStep)
			return Steps().steps[item.id];
		if (item.kind == kPartial)
			return Oscillator().extraConfig.data[item.id];
		return fSound->Get(IdOf(item));
	}

	void Refresh()
	{
		fStale = true;
		Invalidate();
	}

	void Set(int id, double value)
	{
		fSurge->Begin(id);
		fSurge->Turn(id, value);
		fSurge->End(id);
		Build();
		Refresh();
	}

	void Normal(const Item& item)
	{
		if (Paints(item)) {
			(item.kind == kStep ? Steps().steps : Oscillator().extraConfig.data)[item.id]
				= 0;
			fSurge->Touched();
			Refresh();
		} else if (CanRoute(item)) {
			Engine().clearModulation(item.id, (modsources)fSource, Scene(), 0, false);
			fSurge->Touched();
			Refresh();
		} else
			Set(IdOf(item), item.kind == kMacroValue ? 0
				: About(item.id)->get_default_value_f01());
	}

	void EndDrag()
	{
		if (!fDragging)
			return;
		fDragging = false;
		if (!fDragRoute && !Paints(fDrag))
			fSurge->End(IdOf(fDrag));
		else
			fSurge->Touched();
		Build();
		Refresh();
	}

	void DragStep(BPoint where)
	{
		for (const Item& item : fItems) {
			if (item.kind != fDrag.kind || where.x < item.box.left || where.x > item.box.right)
				continue;
			double value = (item.box.bottom - where.y) / item.box.Height();
			const bool uni = item.kind == kStep && Lfo().unipolar.val.b;
			if (!uni)
				value = value * 2 - 1;
			(item.kind == kStep ? Steps().steps : Oscillator().extraConfig.data)[item.id]
				= (float)std::clamp(value, uni ? 0.0 : -1.0, 1.0);
		}
		Refresh();
	}

	void Move(const Item& item, int way)
	{
		if (item.kind == kAction) {
			if (item.id == kDoSounds)
				NextSound(-way);
			return;
		}
		if (Paints(item) || item.kind == kSource || item.kind == kSlot
			|| item.kind == kOscillator)
			return;
		if (CanRoute(item)) {
			SetDepth(item.id, std::clamp(Depth(item.id) + way * 0.02, -1.0, 1.0));
			fSurge->Touched();
			Refresh();
			return;
		}
		const int id = IdOf(item);
		double step = (modifiers() & B_SHIFT_KEY) != 0 ? 0.002 : 0.02;
		const Setting* setting = item.kind == kMacroValue ? nullptr : About(id);
		if (setting != nullptr && setting->valtype == vt_int) {
			const int now = setting->val.i + (item.kind == kChoice ? -way : way);
			if (now >= setting->val_min.i && now <= setting->val_max.i)
				Set(id, setting->value_to_normalized((float)now));
			return;
		}
		if (setting != nullptr && setting->valtype == vt_bool)
			step = 1;
		Set(id, std::clamp(fSound->Get(id) + way * step, 0.0, 1.0));
	}

	// Modulation.

	bool CanRoute(const Item& item) const
	{
		return fRouting && (item.kind == kSlide || item.kind == kUpright)
			&& Engine().isValidModulation(item.id, (modsources)fSource);
	}
	double Depth(int id) const
	{
		return Engine().getModDepth01(id, (modsources)fSource, Scene(), 0);
	}
	void SetDepth(int id, double depth)
	{
		Engine().setModDepth01(id, (modsources)fSource, Scene(), 0, (float)depth);
	}

	void Press(const Item& item)
	{
		if (item.kind == kSwitch)
			Set(item.id, fSound->Get(item.id) > 0.5 ? 0 : 1);
		else if (item.kind == kChoice)
			OpenChoices(item);
		else if (item.kind == kSource) {
			// A second click begins to route it.
			fRouting = fSource == item.id ? !fRouting : fRouting;
			fSource = item.id;
			if (IsLfo(item.id))
				fLfo = item.id;
			Build();
			Refresh();
		} else if (item.kind == kSlot) {
			fSlot = item.id;
			Build();
			Refresh();
		} else if (item.kind == kOscillator) {
			fOsc = item.id;
			Build();
			Refresh();
		} else if (item.kind == kAction) {
			switch (item.id) {
				case kDoPrevious: NextSound(-1); break;
				case kDoNext: NextSound(1); break;
				case kDoSounds: OpenSounds(item); break;
				case kDoWave: OpenWaves(item); break;
				case kDoSave: AskName(); break;
				case kDoTuning: OpenTunings(item); break;
				case kDoEdit:
					OpenSheet(fSheet != kNoSheet ? kNoSheet
						: Lfo().shape.val.i == lt_mseg ? kCurveSheet : kFormulaSheet);
					break;
				default: PressSheet(item); break;
				case kDoRoute:
					fRouting = !fRouting;
					Refresh();
					break;
			}
		}
	}

	// Menus.

	void Open(BPopUpMenu* menu, BRect box)
	{
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		BPoint at(box.left * fScale, (box.bottom + 1) * fScale);
		ConvertToScreen(&at);
		menu->Go(at, true, true, true);
	}

	void OpenChoices(const Item& item)
	{
		const Setting* setting = About(item.id);
		BPopUpMenu* menu = new BPopUpMenu("choices", false, false);
		int last = setting->val_max.i;
		if (setting->ctrltype == ct_filtersubtype) {
			const Setting* type = About(item.id - 1);
			last = std::max(0, sst::filters::fut_subcount[type->val.i] - 1);
		}
		for (int i = setting->val_min.i; i <= last; i++) {
			BMessage* message = new BMessage(kMsgSet);
			message->AddInt32("id", item.id);
			message->AddFloat("value", setting->value_to_normalized((float)i));
			std::string text = setting->get_display(true,
				setting->value_to_normalized((float)i));
			if (setting->ctrltype == ct_scenesel)
				text = i == 0 ? "Scene A" : "Scene B";
			BMenuItem* one = new BMenuItem(text.c_str(), message);
			one->SetMarked(i == setting->val.i);
			menu->AddItem(one);
		}
		Open(menu, item.box);
	}

	void OpenOptions(const Item& item)
	{
		if (item.kind == kSlot) {
			BPopUpMenu* menu = new BPopUpMenu("slot", false, false);
			BMessage* message = new BMessage(kMsgSlot);
			message->AddInt32("id", item.id);
			BMenuItem* one = new BMenuItem("On", message);
			one->SetMarked(!SlotOff(item.id));
			menu->AddItem(one);
			Open(menu, item.box);
			return;
		}
		if (item.kind == kStep) {
			fPart = item.id;
			BPopUpMenu* menu = new BPopUpMenu("step", false, false);
			AddShape(menu, "The loop starts here", kShapeStepStart);
			AddShape(menu, "The loop ends here", kShapeStepEnd);
			AddShape(menu, "Starts the envelopes again", kShapeGate,
				(Steps().trigmask >> item.id & 1) != 0);
			Open(menu, item.box);
			return;
		}
		if (item.kind != kSlide && item.kind != kUpright && item.kind != kNumber)
			return;
		const Setting& setting = *About(item.id);
		BPopUpMenu* menu = new BPopUpMenu("options", false, false);
		auto add = [&](const char* name, int what, bool marked) {
			BMessage* message = new BMessage(kMsgOption);
			message->AddInt32("id", item.id);
			message->AddInt32("what", what);
			BMenuItem* one = new BMenuItem(name, message);
			one->SetMarked(marked);
			menu->AddItem(one);
		};
		add("Normal value", kNormal, false);
		if (setting.can_temposync())
			add("Follow the tempo", kTempoSync, setting.temposync);
		if (setting.can_extend_range())
			add("Larger range", kExtend, setting.extend_range);
		if (setting.can_be_absolute())
			add("Absolute", kAbsolute, setting.absolute);
		if (setting.can_deactivate())
			add("On", kDeactivate, !setting.deactivated);
		if (Engine().isModDestUsed(item.id))
			add("Remove all modulation", kClearRoutes, false);
		Open(menu, item.box);
	}

	void Option(const BMessage* message)
	{
		int32 id = -1;
		int32 what = 0;
		if (message->FindInt32("id", &id) != B_OK || About(id) == nullptr
			|| message->FindInt32("what", &what) != B_OK)
			return;
		Setting& setting = *Patch().param_ptr[id];
		switch (what) {
			case kNormal:
				Set(id, setting.get_default_value_f01());
				return;
			case kTempoSync: setting.temposync = !setting.temposync; break;
			case kExtend: setting.set_extend_range(!setting.extend_range); break;
			case kAbsolute: setting.absolute = !setting.absolute; break;
			case kDeactivate: setting.deactivated = !setting.deactivated; break;
			case kClearRoutes:
				for (int source = 1; source < n_modsources; source++)
					for (int i : Engine().getModulationIndicesBetween(id,
							(modsources)source, Scene()))
						Engine().clearModulation(id, (modsources)source, Scene(), i,
							false);
				break;
		}
		// The effects have a second copy of their settings.
		if (setting.ctrlgroup == cg_FX)
			Engine().fx_reload[setting.ctrlgroup_entry] = false;
		fSurge->TellHost();
		Build();
		Refresh();
	}

	bool SlotOff(int slot) const
	{
		return (Patch().fx_disable.val.i & (1 << slot)) != 0;
	}
	void TurnSlot(int slot)
	{
		Patch().fx_disable.val.i ^= 1 << slot;
		Engine().fx_suspend_bitmask |= 1 << slot;
		fSurge->Touched();
		Refresh();
	}

	// "Author/Leads" comes in the menu of the author.
	static BMenu* MenuFor(BMenu* menu, std::map<std::string, BMenu*>& made,
		const std::string& path)
	{
		if (path.empty())
			return menu;
		BMenu*& place = made[path];
		if (place == NULL) {
			const size_t slash = path.rfind('/');
			BMenu* parent = slash == std::string::npos ? menu
				: MenuFor(menu, made, path.substr(0, slash));
			BMenu* made_ = new BMenu(path.substr(slash == std::string::npos ? 0
				: slash + 1).c_str());
			parent->AddItem(made_);
			made[path] = made_;
			return made_;
		}
		return place;
	}

	template<class List, class Categories>
	void OpenList(const Item& item, uint32 what, const List& list,
		const std::vector<int>& order, const Categories& categories,
		const std::vector<int>& categoryOrder, int firstOther, int firstOwn, int now)
	{
		BPopUpMenu* menu = new BPopUpMenu("list", false, false);
		std::map<std::string, BMenu*> made;
		std::vector<std::vector<int>> inside(categories.size());
		for (int i : order)
			if (i >= 0 && i < (int)list.size() && list[i].category >= 0
				&& list[i].category < (int)inside.size())
				inside[list[i].category].push_back(i);
		for (int category : categoryOrder) {
			if (category < 0 || category >= (int)inside.size()
				|| inside[category].empty())
				continue;
			const std::string group = category >= firstOwn ? "My own/"
				: category >= firstOther ? "Other authors/" : "";
			BMenu* place = MenuFor(menu, made, group + categories[category].name);
			for (int i : inside[category]) {
				BMessage* message = new BMessage(what);
				message->AddInt32("id", i);
				BMenuItem* one = new BMenuItem(list[i].name.c_str(), message);
				one->SetMarked(i == now);
				one->SetTarget(this);
				place->AddItem(one);
			}
		}
		if (menu->CountItems() == 0) {
			delete menu;
			Notice("There is nothing to choose from.");
			return;
		}
		Open(menu, item.box);
	}

	void OpenSounds(const Item& item)
	{
		SurgeStorage& storage = Storage();
		OpenList(item, kMsgSound, storage.patch_list, storage.patchOrdering,
			storage.patch_category, storage.patchCategoryOrdering,
			storage.firstThirdPartyCategory, storage.firstUserCategory,
			Engine().patchid);
	}

	void OpenWaves(const Item& item)
	{
		SurgeStorage& storage = Storage();
		OpenList(item, kMsgWave, storage.wt_list, storage.wtOrdering,
			storage.wt_category, storage.wtCategoryOrdering,
			storage.firstThirdPartyWTCategory, storage.firstUserWTCategory,
			Oscillator().wt.current_id);
	}

	// Sounds.

	void OpenSound(int id)
	{
		if (id < 0 || id >= (int)Storage().patch_list.size())
			return;
		// The engine opens it, and says when it is there.
		Engine().patchid_queue = id;
		Engine().processAudioThreadOpsWhenAudioEngineUnavailable();
	}

	void NextSound(int way)
	{
		Engine().jogPatch(way > 0, false);
		Engine().processAudioThreadOpsWhenAudioEngineUnavailable();
	}

	void AskName()
	{
		const BRect box(181 * fScale, 13 * fScale, 481 * fScale, 39 * fScale);
		fName = new BTextControl(box, "name", NULL, Patch().name.c_str(),
			new BMessage(kMsgName));
		AddChild(fName);
		fName->SetTarget(this);
		fName->MakeFocus(true);
		Notice("Type a name and press Enter. Escape or a click elsewhere cancels.");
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

	void SaveSound()
	{
		if (fName == NULL)
			return;
		const std::string name = fName->Text();
		EndName();
		if (name.empty() || name[0] == '.' || name.find('/') != std::string::npos) {
			Notice("This name cannot be used for a file.");
			return;
		}
		const fs::path file = Storage().userPatchesPath / "My sounds" / (name + ".fxp");
		std::error_code error;
		if (fs::exists(file, error)) {
			Notice("There is a sound with this name already.");
			return;
		}
		Patch().name = name;
		Patch().category = "My sounds";
		Engine().savePatch(false, true);
		Notice(fs::exists(file, error) ? "Saved in MediaWerks/Presets/Surge XT."
			: "The sound could not be saved.");
		fSurge->Touched();
	}

	void Notice(const std::string& text)
	{
		fNotice = text;
		fNoticeLeft = kNoticeTicks;
		Refresh();
	}

	// The pictures.

	void MakeWave()
	{
		fWave.clear();
		OscillatorStorage& data = Oscillator();
		SurgeStorage& storage = Storage();
		pdata values[n_scene_params] = {};
		values[data.pitch.param_id_in_scene].f = 0;
		for (int i = 0; i < n_osc_params; i++)
			values[data.p[i].param_id_in_scene].i = data.p[i].val.i;
		alignas(16) static unsigned char sBuffer[oscillator_buffer_size];
		::Oscillator* osc = spawn_osc(data.type.val.i, &storage, &data, values, values,
			sBuffer);
		if (osc == nullptr)
			return;
		if (osc->allow_display()) {
			const float pitch = 27.12f + 12 * std::log2(storage.dsamplerate / 44100);
			osc->init(pitch, true, true);
			sst::filters::HalfRate::HalfRateFilter half(6, true);
			half.load_coefficients();
			half.reset();
			alignas(16) float part[2][BLOCK_SIZE_OS];
			while (fWave.size() < 1100) {
				{
					std::lock_guard<std::mutex> lock(storage.waveTableDataMutex);
					osc->process_block(pitch);
				}
				std::memcpy(part[0], osc->output, sizeof(part[0]));
				std::memcpy(part[1], osc->output, sizeof(part[1]));
				half.process_block_D2(part[0], part[1], BLOCK_SIZE_OS);
				for (int i = 0; i < BLOCK_SIZE; i += 4)
					fWave.push_back((part[0][i] + part[0][i + 1] + part[0][i + 2]
						+ part[0][i + 3]) / 4);
			}
		}
		osc->~Oscillator();
	}

	// The LFO with its envelope, for a note that is held half a second.
	void MakeLfoWave()
	{
		fLfoWave.clear();
		LFOStorage& lfo = Lfo();
		SurgeStorage& storage = Storage();
		pdata values[n_scene_params] = {};
		for (Setting* each : { &lfo.delay, &lfo.attack, &lfo.hold, &lfo.decay,
				&lfo.sustain, &lfo.release, &lfo.magnitude, &lfo.rate, &lfo.shape,
				&lfo.start_phase, &lfo.deform })
			values[each->param_id_in_scene].i = each->val.i;
		values[lfo.trigmode.param_id_in_scene].i = lm_keytrigger;
		float rate = std::pow(2.f, lfo.rate.val.f);
		if (lfo.rate.temposync)
			rate *= storage.temposyncratio;
		float time = std::pow(2.f, lfo.delay.val.f) + std::pow(2.f, lfo.attack.val.f)
			+ std::pow(2.f, lfo.hold.val.f) + std::pow(2.f, lfo.decay.val.f)
			+ std::min(std::pow(2.f, lfo.release.val.f), 4.f) + 0.5f;
		time = std::clamp(time, 0.01f, std::min(50 / rate, 20.f));
		auto source = std::make_unique<LFOModulationSource>();
		source->assign(&storage, &lfo, values, nullptr, &Steps(), &Curve(), &Formula(),
			true);
		source->setIsVoice(fLfo < ms_slfo1);
		source->formulastate.velocity = 100;
		Surge::Formula::setupEvaluatorStateFrom(source->formulastate, Patch(), Scene());
		source->attack();
		const int blocks = std::max(280, (int)(time * storage.samplerate / BLOCK_SIZE));
		const int each = blocks / 280;
		int held = -1;
		float least = 0;
		float most = 0;
		for (int i = 0; i < each * 280; i++) {
			source->process_block();
			if (source->env_state == lfoeg_stuck) {
				if (held < 0)
					held = (int)(storage.samplerate / BLOCK_SIZE / 2);
				else if (held-- == 0)
					source->release();
			}
			const float now = std::clamp(source->get_output(0), -1.f, 1.f);
			least = i % each == 0 ? now : std::min(least, now);
			most = i % each == 0 ? now : std::max(most, now);
			if (i % each == each - 1)
				fLfoWave.push_back({ least, most });
		}
		source->completedModulation();
	}

	void PaintWave(Pen& pen)
	{
		pen.Color(kDark);
		pen.Fill(kWaveBox, 2);
		if (Adds() || fWave.empty())
			return;
		const float middle = (kWaveBox.top + kWaveBox.bottom) / 2;
		pen.Color(kLineColor);
		pen.Line(kWaveBox.left, middle, kWaveBox.right, middle);
		std::vector<BPoint> line;
		for (size_t i = 0; i < fWave.size(); i++)
			line.push_back(BPoint(kWaveBox.left + 2 + (kWaveBox.Width() - 4) * i
				/ fWave.size(), middle - std::clamp(fWave[i], -1.2f, 1.2f)
				* kWaveBox.Height() * 0.4f));
		pen.Color(kOrange);
		pen.Size(1.3);
		pen.Shape(line, false);
		pen.Size(1);
	}

	void PaintLfoWave(Pen& pen)
	{
		if (Lfo().shape.val.i == lt_stepseq)
			return;
		pen.Color(kDark);
		pen.Fill(kLfoBox, 2);
		const float middle = (kLfoBox.top + kLfoBox.bottom) / 2;
		const float high = kLfoBox.Height() * 0.46f;
		pen.Color(kLineColor);
		pen.Line(kLfoBox.left, middle, kLfoBox.right, middle);
		pen.Color(kOrange);
		pen.Size(1.3);
		std::vector<BPoint> line;
		for (size_t i = 0; i < fLfoWave.size(); i++) {
			const float x = kLfoBox.left + 1 + (float)i;
			const auto [least, most] = fLfoWave[i];
			const bool up = i > 0 && fLfoWave[i - 1].second < most;
			line.push_back(BPoint(x, middle - (up ? least : most) * high));
			if (most - least > 0.01f)
				line.push_back(BPoint(x, middle - (up ? most : least) * high));
		}
		if (line.size() > 1)
			pen.Shape(line, false);
		pen.Size(1);
	}

	// The editors.

	void OpenSheet(Sheet sheet)
	{
		if (fText != NULL) {
			BView* scroll = fText->Parent();
			fText = NULL;
			scroll->RemoveSelf();
			delete scroll;
		}
		fSheet = sheet;
		fPoint = -1;
		fHeldTime = 0;
		fRouting = false;
		if (sheet == kCurveSheet)
			fCurve = std::make_unique<MSEGStorage>(Curve());
		else if (sheet == kFormulaSheet) {
			BRect box(0, 0, 100, 100);
			fText = new BTextView(box, "formula", box, B_FOLLOW_ALL, B_WILL_DRAW);
			fText->SetViewColor(kDark);
			fText->SetWordWrap(false);
			fText->SetDoesUndo(true);
			AddChild(new BScrollView("scroll", fText, B_FOLLOW_NONE, 0, true, true));
			PlaceEditor();
			fText->SetText(Formula().formulaString.c_str());
			fText->MakeFocus(true);
		} else if (Window() != NULL)
			MakeFocus(true);
		Build();
		Refresh();
	}

	void PlaceEditor()
	{
		if (fText == NULL)
			return;
		BView* scroll = fText->Parent();
		scroll->MoveTo(12 * fScale, 96 * fScale);
		scroll->ResizeTo(880 * fScale, 366 * fScale);
		BFont font(be_fixed_font);
		font.SetSize(11 * fScale);
		fText->SetFontAndColor(&font, B_FONT_ALL, &kWhite);
		fText->SetTextRect(fText->Bounds().InsetByCopy(6, 6));
	}

	void BuildSheet()
	{
		Add(kAction, kDoClose, 830, 68, 62, 20, "Close");
		if (fSheet == kFormulaSheet) {
			Add(kAction, kDoApply, 684, 68, 68, 20, "Apply");
			Add(kAction, kDoRevert, 758, 68, 66, 20, "Revert");
			return;
		}
		Add(kAction, kDoShapes, 110, 68, 80, 20, "Shapes");
		Add(kAction, kDoLength, 196, 68, 130, 20,
			fCurve->editMode == MSEGStorage::LFO ? "One turn of the LFO" : "Any length");
		Add(kAction, kDoLoop, 332, 68, 150, 20,
			fCurve->loopMode == MSEGStorage::ONESHOT ? "Plays once"
			: fCurve->loopMode == MSEGStorage::LOOP ? "Loops" : "Loops until the key is up");
		Add(kAction, kDoEnds, 488, 68, 120, 20,
			fCurve->endpointMode == MSEGStorage::LOCKED ? "Ends are joined"
			: "Ends are free");
		Add(kAction, kDoSnap, 614, 68, 90, 20,
			fSnap == 0 ? "No grid" : "Grid 1/" + std::to_string(fSnap));
	}

	void PressSheet(const Item& item)
	{
		BPopUpMenu* menu = NULL;
		switch (item.id) {
			case kDoClose: OpenSheet(kNoSheet); return;
			case kDoApply: ApplyFormula(); return;
			case kDoRevert: OpenSheet(kFormulaSheet); return;
			case kDoLength:
				Surge::MSEG::modifyEditMode(fCurve.get(), fCurve->editMode
					== MSEGStorage::LFO ? MSEGStorage::ENVELOPE : MSEGStorage::LFO);
				KeepCurve();
				return;
			case kDoEnds:
				fCurve->endpointMode = fCurve->endpointMode == MSEGStorage::LOCKED
					? MSEGStorage::FREE : MSEGStorage::LOCKED;
				KeepCurve();
				return;
			case kDoShapes:
				menu = new BPopUpMenu("shapes", false, false);
				AddShape(menu, "Envelope", kShapeVoice);
				AddShape(menu, "Eight steps", kShapeSteps);
				AddShape(menu, "Eight saw teeth", kShapeSaw);
				AddShape(menu, "Sine in 16 lines", kShapeSine);
				menu->AddSeparatorItem();
				AddShape(menu, "Turn it round", kShapeMirror);
				break;
			case kDoLoop:
				menu = new BPopUpMenu("loop", false, false);
				AddShape(menu, "Plays once", kShapeOnce,
					fCurve->loopMode == MSEGStorage::ONESHOT);
				AddShape(menu, "Loops", kShapeLoop,
					fCurve->loopMode == MSEGStorage::LOOP);
				AddShape(menu, "Loops until the key is up", kShapeLoopGate,
					fCurve->loopMode == MSEGStorage::GATED_LOOP);
				break;
			case kDoSnap:
				menu = new BPopUpMenu("grid", false, false);
				for (int parts : { 0, 4, 8, 12, 16 })
					AddShape(menu, parts == 0 ? "No grid"
						: ("1/" + std::to_string(parts)).c_str(), kShapeSnap + parts,
						parts == fSnap);
				break;
		}
		if (menu != NULL)
			Open(menu, item.box);
	}

	void AddShape(BMenu* menu, const char* name, int what, bool marked = false)
	{
		BMessage* message = new BMessage(kMsgShape);
		message->AddInt32("what", what);
		BMenuItem* item = new BMenuItem(name, message);
		item->SetMarked(marked);
		menu->AddItem(item);
	}

	void Shape(int what)
	{
		if (what == kShapeStepStart || what == kShapeStepEnd || what == kShapeGate) {
			StepSequencerStorage& steps = Steps();
			if (what == kShapeGate)
				steps.trigmask ^= (uint64_t)1 << fPart;
			else if (what == kShapeStepStart) {
				steps.loop_start = fPart;
				steps.loop_end = std::max(steps.loop_end, fPart);
			} else {
				steps.loop_end = fPart;
				steps.loop_start = std::min(steps.loop_start, fPart);
			}
			fSurge->Touched();
			fSum = 0;
			Refresh();
			return;
		}
		if (fSheet != kCurveSheet)
			return;		// closed while the menu was open
		MSEGStorage* curve = fCurve.get();
		const bool part = fPart >= 0 && fPart < curve->n_activeSegments;
		if (what >= kShapeType) {
			if (part)
				Surge::MSEG::changeTypeAt(curve, curve->segmentStart[fPart]
					+ curve->segments[fPart].duration / 2,
					(MSEGStorage::segment::Type)(what - kShapeType));
		} else if (what >= kShapeSnap)
			fSnap = what - kShapeSnap;
		else switch (what) {
			case kShapeVoice: Surge::MSEG::createInitVoiceMSEG(curve); break;
			case kShapeSteps: Surge::MSEG::createStepseqMSEG(curve, 8); break;
			case kShapeSaw: Surge::MSEG::createSawMSEG(curve, 8, 0); break;
			case kShapeSine: Surge::MSEG::createSinLineMSEG(curve, 16); break;
			case kShapeMirror: Surge::MSEG::mirrorMSEG(curve); break;
			case kShapeDelete:
				if (part && curve->n_activeSegments > 1)
					Surge::MSEG::deleteSegment(curve, fPart);
				break;
			case kShapeLoopStart:
				if (part)
					Surge::MSEG::setLoopStart(curve, fPart);
				break;
			case kShapeLoopEnd:
				if (part)
					Surge::MSEG::setLoopEnd(curve, fPart);
				break;
			case kShapeStraight:
				if (part)
					Surge::MSEG::resetControlPoint(curve, fPart);
				break;
			case kShapeOnce: curve->loopMode = MSEGStorage::ONESHOT; break;
			case kShapeLoop: curve->loopMode = MSEGStorage::LOOP; break;
			case kShapeLoopGate: curve->loopMode = MSEGStorage::GATED_LOOP; break;
		}
		KeepCurve();
	}

	// The engine gets a copy, between two blocks of the sound.
	void KeepCurve()
	{
		Surge::MSEG::rebuildCache(fCurve.get());
		const int scene = Scene();
		const int lfo = fLfo - ms_lfo1;
		fSound->Do([copy = std::make_shared<MSEGStorage>(*fCurve), scene, lfo](
				SurgeSynthesizer& engine) {
			engine.storage.getPatch().msegs[scene][lfo] = *copy;
		});
		fSurge->Touched();
		fSum = 0;
		Build();
		Refresh();
	}

	float CurveTime() const
	{
		if (fHeldTime > 0)
			return fHeldTime;
		return fCurve->editMode == MSEGStorage::LFO ? 1
			: std::max(fCurve->totalDuration, 0.1f) * 1.15f;
	}
	BPoint CurveAt(float time, float value) const
	{
		return BPoint(kCurveBox.left + time / CurveTime() * kCurveBox.Width(),
			kCurveBox.top + (1 - value) / 2 * kCurveBox.Height());
	}
	float TimeAt(BPoint at) const
	{
		return std::max(0.f, (at.x - kCurveBox.left) / kCurveBox.Width() * CurveTime());
	}
	float LevelAt(BPoint at) const
	{
		return std::clamp(1 - 2 * (at.y - kCurveBox.top) / kCurveBox.Height(), -1.f, 1.f);
	}
	float OnGrid(float value) const
	{
		return fSnap == 0 ? value : std::round(value * fSnap) / fSnap;
	}

	// Points are numbered from the left, the handles between them from kHandles.
	static const int kHandles = 1000;

	float CurveLevel(float time) const
	{
		Surge::MSEG::EvaluatorState state(1);
		return std::clamp(Surge::MSEG::valueAt((int)time, time - (int)time, 0,
			fCurve.get(), &state, true), -1.f, 1.f);
	}

	BPoint PointAt(int point) const
	{
		const int count = fCurve->n_activeSegments;
		if (point >= kHandles) {
			const int i = point - kHandles;
			const MSEGStorage::segment& part = fCurve->segments[i];
			const bool free = part.type == MSEGStorage::segment::QUAD_BEZIER;
			const float time = fCurve->segmentStart[i] + part.duration
				* (free ? part.cpduration : 0.5f);
			// The ring of a line is on the line.
			return CurveAt(time, part.type == MSEGStorage::segment::LINEAR
				? CurveLevel(time) : part.cpv);
		}
		if (point < count)
			return CurveAt(fCurve->segmentStart[point], fCurve->segments[point].v0);
		return CurveAt(fCurve->totalDuration, fCurve->segments[count - 1].nv1);
	}
	bool HasHandle(int part) const
	{
		return fCurve->segments[part].type != MSEGStorage::segment::HOLD
			&& fCurve->segments[part].duration > 0;
	}
	int PointNear(BPoint at) const
	{
		int best = -1;
		float least = 9 * 9;
		auto look = [&](int point) {
			const BPoint away = PointAt(point) - at;
			const float now = away.x * away.x + away.y * away.y;
			if (now < least) {
				least = now;
				best = point;
			}
		};
		for (int i = 0; i <= fCurve->n_activeSegments; i++)
			look(i);
		for (int i = 0; best < 0 && i < fCurve->n_activeSegments; i++)
			if (HasHandle(i))
				look(kHandles + i);
		return best;
	}

	void PressCurve(BPoint where, bool second, int clicks)
	{
		MSEGStorage* curve = fCurve.get();
		if (curve->n_activeSegments < 1)
			return;
		const float time = TimeAt(where);
		const int point = PointNear(where);
		const bool inside = time < curve->totalDuration;
		if (second) {
			fPart = point >= kHandles ? point - kHandles : inside
				? Surge::MSEG::timeToSegment(curve, time) : curve->n_activeSegments - 1;
			if (fPart < 0 || fPart >= curve->n_activeSegments)
				return;
			BPopUpMenu* menu = new BPopUpMenu("part", false, false);
			for (const auto& each : kCurveTypes)
				AddShape(menu, each.name, kShapeType + each.type,
					curve->segments[fPart].type == each.type);
			menu->AddSeparatorItem();
			AddShape(menu, "Handle to the middle", kShapeStraight);
			AddShape(menu, "The loop starts here", kShapeLoopStart);
			AddShape(menu, "The loop ends here", kShapeLoopEnd);
			AddShape(menu, "Remove this part", kShapeDelete);
			Open(menu, BRect(where, where));
			return;
		}
		if (clicks == 2) {
			if (point >= kHandles)
				Surge::MSEG::resetControlPoint(curve, point - kHandles);
			else if (point > 0 && point < curve->n_activeSegments)
				Surge::MSEG::unsplitSegment(curve, curve->segmentStart[point]);
			else if (point >= 0)
				return;
			else if (curve->n_activeSegments >= max_msegs - 1) {
				Notice("There is no room for more points.");
				return;
			} else if (inside)
				Surge::MSEG::splitSegment(curve, OnGrid(time), OnGrid(LevelAt(where)));
			else if (curve->editMode != MSEGStorage::LFO)
				Surge::MSEG::extendTo(curve, OnGrid(time), OnGrid(LevelAt(where)));
			fPoint = -1;
			KeepCurve();
			return;
		}
		if (point < 0)
			return;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		fPoint = point;
		fHeldTime = CurveTime();	// the axis stays while a point is dragged
		fDragFrom = where;
		if (point >= kHandles)
			fDragLevel = curve->segments[point - kHandles].cpv;
	}

	void DragCurve(BPoint where)
	{
		where.x = std::clamp(where.x, kCurveBox.left, kCurveBox.right);
		MSEGStorage* curve = fCurve.get();
		const int count = curve->n_activeSegments;
		const float value = OnGrid(LevelAt(where));
		if (fPoint >= kHandles) {
			const int i = fPoint - kHandles;
			if (i >= count)
				return;
			MSEGStorage::segment& part = curve->segments[i];
			if (part.type == MSEGStorage::segment::LINEAR) {
				const float up = (part.nv1 < part.v0 ? -2 : 2)
					* (fDragFrom.y - where.y) / kCurveBox.Height();
				part.cpv = std::clamp(fDragLevel + up, -1.f, 1.f);
			} else
				part.cpv = LevelAt(where);
			if (part.type == MSEGStorage::segment::QUAD_BEZIER && part.duration > 0)
				part.cpduration = std::clamp((TimeAt(where) - curve->segmentStart[i])
					/ part.duration, 0.01f, 0.99f);
			Surge::MSEG::constrainControlPointAt(curve, i);
			KeepCurve();
			return;
		}
		if (fPoint > count)
			return;
		const bool joined = curve->endpointMode == MSEGStorage::LOCKED;
		if (fPoint < count)
			curve->segments[fPoint].v0 = value;
		if (fPoint == count || (fPoint == 0 && joined))
			curve->segments[count - 1].nv1 = value;
		if (fPoint == count && joined)
			curve->segments[0].v0 = value;
		if (fPoint > 0) {
			const float now = fPoint < count ? curve->segmentStart[fPoint]
				: curve->totalDuration;
			const float change = OnGrid(TimeAt(where)) - now;
			if (curve->editMode == MSEGStorage::LFO) {
				if (fPoint < count)
					Surge::MSEG::adjustDurationConstantTotalDuration(curve, fPoint - 1,
						change);
			} else if (std::fabs(change) > 1e-5f)
				Surge::MSEG::adjustDurationShiftingSubsequent(curve, fPoint - 1, change);
		}
		KeepCurve();
	}

	void PaintSheet(Pen& pen)
	{
		pen.Color(kPanel);
		pen.Fill(kSheetBox, 4);
		const std::string name = modsource_names[fLfo];
		pen.Text(name, 12, 82, 11, kWhite, B_ALIGN_LEFT, 95, true);
		if (fSheet == kFormulaSheet)
			return;
		pen.Color(kDark);
		pen.Fill(kCurveBox, 2);
		const MSEGStorage& curve = *fCurve;
		const float total = curve.totalDuration;
		const float all = CurveTime();
		// The grid, not more than 40 lines.
		pen.Color(kLineColor);
		float step = fSnap > 0 ? 1.f / fSnap : 0.25f;
		while (all / step > 40)
			step *= 2;
		for (int i = 0; i * step <= all; i++) {
			const float x = CurveAt(i * step, 0).x;
			pen.Color(kLineColor);		// the text changed it
			pen.Line(x, kCurveBox.top, x, kCurveBox.bottom);
			if (i % 4 == 0) {
				char text[16];
				snprintf(text, sizeof(text), "%g", i * step);
				pen.Text(text, x, kCurveBox.bottom + 12, 8, kGrey);
			}
		}
		for (float value : { 1.f, 0.5f, 0.f, -0.5f, -1.f }) {
			const BPoint at = CurveAt(0, value);
			pen.Color(kLineColor);
			pen.Line(at.x, at.y, kCurveBox.right, at.y);
			char text[16];
			snprintf(text, sizeof(text), "%g", value);
			pen.Text(text, kCurveBox.left - 5, at.y + 3, 8, kGrey, B_ALIGN_RIGHT);
		}
		if (curve.n_activeSegments < 1)
			return;
		if (curve.loopMode != MSEGStorage::ONESHOT) {
			const int count = curve.n_activeSegments;
			const int from = curve.loop_start == MSEGStorage::kLoopPointUnset ? 0
				: std::clamp(curve.loop_start, 0, count);
			const int to = curve.loop_end == MSEGStorage::kLoopPointUnset ? count - 1
				: std::clamp(curve.loop_end, -1, count - 1);
			const float x1 = CurveAt(from < count ? curve.segmentStart[from] : total, 0).x;
			const float x2 = CurveAt(to >= 0 ? curve.segmentEnd[to] : 0, 0).x;
			pen.Color(kBlue);
			pen.Line(x1, kCurveBox.top, x1, kCurveBox.bottom);
			pen.Line(x2, kCurveBox.top, x2, kCurveBox.bottom);
			pen.Fill(BRect(std::min(x1, x2), kCurveBox.top - 5, std::max(x1, x2),
				kCurveBox.top - 2));
		}
		std::vector<BPoint> line;
		Surge::MSEG::EvaluatorState state(1);
		const int dots = 800;
		for (int i = 0; i < dots; i++) {
			const float time = total * i / dots;
			line.push_back(CurveAt(time, std::clamp(Surge::MSEG::valueAt((int)time,
				time - (int)time, 0, fCurve.get(), &state, true), -1.f, 1.f)));
		}
		line.push_back(PointAt(curve.n_activeSegments));
		// A dragged point can push the last ones out of the picture.
		while (line.size() > 2 && line.back().x > kCurveBox.right)
			line.pop_back();
		pen.Color(kOrange);
		pen.Size(2);
		pen.Shape(line, false);
		pen.Size(1);
		pen.Color(kBlue);
		for (int i = 0; i < curve.n_activeSegments; i++)
			if (HasHandle(i) && PointAt(kHandles + i).x <= kCurveBox.right)
				pen.Ring(PointAt(kHandles + i), 4);
		for (int i = 0; i <= curve.n_activeSegments; i++) {
			if (PointAt(i).x > kCurveBox.right + 1)
				break;
			pen.Color(i == fPoint ? kOrange : kWhite);
			pen.Disc(PointAt(i), 4.5);
		}
	}

	static void TooLong(lua_State* lua, lua_Debug*)
	{
		luaL_error(lua, "it takes too long");
	}

	// Not used when it does not run, so that the sound goes on with the old one.
	void ApplyFormula()
	{
		const std::string text = fText->Text();
		if (text.size() > 256 * 1024) {
			Notice("This formula is too long.");
			return;
		}
		auto trial = std::make_unique<FormulaModulatorStorage>();
		trial->setFormula(text);
		Surge::Formula::EvaluatorState state;
		Surge::Formula::initEvaluatorState(state);
		Surge::Formula::setupEvaluatorStateFrom(state, Patch(), Scene());
		// Any formula makes the interpreter; this one is known to run.
		auto known = std::make_unique<FormulaModulatorStorage>();
		Surge::Formula::createInitFormula(known.get());
		bool good = Surge::Formula::prepareForEvaluation(&Storage(), known.get(), state,
			true);
		lua_State* lua = state.L;
		if (good) {
			// One that never ends would stop the window and then the sound.
			lua_sethook(lua, TooLong, LUA_MASKCOUNT, 5000000);
			good = Surge::Formula::prepareForEvaluation(&Storage(), trial.get(), state,
				true);
		}
		if (good) {
			float out[Surge::Formula::max_formula_outputs] = {};
			Surge::Formula::valueAt(0, 0.1f, &Storage(), trial.get(), &state, out);
			good = state.isvalid && !state.raisedError;
		}
		if (lua != NULL)
			lua_sethook(lua, NULL, 0, 0);
		std::string problem = state.error ? *state.error : "";
		Surge::Formula::cleanEvaluatorState(state);
		if (!good) {
			std::replace(problem.begin(), problem.end(), '\n', ' ');
			Notice("Not used: " + (problem.empty() ? "the formula does not run." : problem));
			return;
		}
		const int scene = Scene();
		const int lfo = fLfo - ms_lfo1;
		fSound->Do([text, scene, lfo](SurgeSynthesizer& engine) {
			engine.storage.getPatch().formulamods[scene][lfo].setFormula(text);
		});
		fSurge->Touched();
		fSum = 0;
		Notice("The formula is used from now on.");
	}

	// Tuning.

	void AddTuning(BMenu* menu, const char* name, int what, const char* path = NULL,
		bool marked = false)
	{
		BMessage* message = new BMessage(kMsgTuning);
		message->AddInt32("what", what);
		if (path != NULL)
			message->AddString("path", path);
		BMenuItem* item = new BMenuItem(name, message);
		item->SetMarked(marked);
		item->SetTarget(this);
		menu->AddItem(item);
	}

	void OpenTunings(const Item& item)
	{
		BPopUpMenu* menu = new BPopUpMenu("tuning", false, false);
		AddTuning(menu, "Standard tuning", kTuneStandard, NULL,
			Storage().isStandardTuning);
		AddTuning(menu, "Open a scale (.scl)" B_UTF8_ELLIPSIS, kTuneScale);
		AddTuning(menu, "Open a keyboard map (.kbm)" B_UTF8_ELLIPSIS, kTuneKeys);
		menu->AddSeparatorItem();
		std::error_code error;
		std::vector<fs::path> folders;
		for (const auto& each : fs::directory_iterator(Storage().datapath
				/ "tuning_library", error))
			if (each.is_directory(error))
				folders.push_back(each.path());
		std::sort(folders.begin(), folders.end());
		for (const fs::path& folder : folders) {
			std::vector<fs::path> files;
			for (const auto& each : fs::directory_iterator(folder, error))
				if (each.path().extension() == ".scl" || each.path().extension() == ".kbm")
					files.push_back(each.path());
			std::sort(files.begin(), files.end());
			if (files.empty())
				continue;
			BMenu* place = new BMenu(folder.filename().c_str());
			for (const fs::path& file : files)
				AddTuning(place, file.stem().c_str(), kTuneFile, file.c_str());
			menu->AddItem(place);
		}
		Open(menu, item.box);
	}

	void Tune(const BMessage* message)
	{
		int32 what = 0;
		const char* path;
		message->FindInt32("what", &what);
		if (what == kTuneFile && message->FindString("path", &path) == B_OK)
			OpenTuning(path);
		else if (what == kTuneStandard) {
			fSound->Do([](SurgeSynthesizer& engine) {
				engine.storage.retuneTo12TETScaleC261Mapping();
			});
			Tuned("Standard tuning.");
		} else if (what == kTuneScale || what == kTuneKeys) {
			delete fPanel;
			fFilter = std::make_unique<EndingFilter>(what == kTuneScale ? ".scl" : ".kbm");
			BMessenger here(this);
			fPanel = new BFilePanel(B_OPEN_PANEL, &here, NULL, B_FILE_NODE, false, NULL,
				fFilter.get());
			fPanel->Show();
		}
	}

	void OpenTuning(const char* path)
	{
		const std::string file = path == NULL ? "" : path;
		const bool keys = file.size() > 4
			&& strcasecmp(file.c_str() + file.size() - 4, ".kbm") == 0;
		std::string name = fs::path(file).stem();
		try {
			if (keys) {
				const Tunings::KeyboardMapping map = Tunings::readKBMFile(file);
				Tunings::Tuning trial(Storage().currentScale, map);
				fSound->Do([map](SurgeSynthesizer& engine) {
					engine.storage.remapToKeyboard(map);
				});
			} else {
				const Tunings::Scale scale = Tunings::readSCLFile(file);
				Tunings::Tuning trial(scale, Storage().currentMapping);
				fSound->Do([scale](SurgeSynthesizer& engine) {
					engine.storage.retuneToScale(scale);
				});
				if (!scale.description.empty())
					name = scale.description;
			}
		} catch (const std::exception& error) {
			Notice(std::string("This file cannot be used: ") + error.what());
			return;
		}
		Tuned("Tuned to " + name + ".");
	}

	void Tuned(const std::string& text)
	{
		Notice(text);
		fSurge->Touched();
		fSum = 0;
	}

	// What changed without the window.
	void Tick()
	{
		if (fNoticeLeft > 0 && --fNoticeLeft == 0)
			Refresh();
		if (Engine().patchChanged.exchange(false)) {
			fSurge->TellHost();
			fSum = 0;
			// Another sound has other curves and formulas.
			if (fSheet != kNoSheet)
				OpenSheet(kNoSheet);
		}
		size_t sum = 17;
		for (int id = 0; id < fSound->CountSettings(); id++)
			if (const Setting* setting = About(id))
				sum = sum * 31 + (size_t)(uint32_t)setting->val.i
					+ (size_t)setting->ctrltype * 7919;
		for (int i = 0; i < kMacros; i++)
			sum = sum * 31 + (size_t)(fSound->Get(kMacroFirst + i) * 100000);
		sum = sum * 31 + std::hash<std::string>()(Patch().name);
		sum = sum * 31 + (size_t)Oscillator().wt.current_id;
		sum = sum * 31 + (Storage().isStandardTuning ? 1 : 2);
		sum = sum * 31 + fOsc * 64 + fLfo;
		sum = sum * 31 + Formula().formulaHash;
		if (Lfo().shape.val.i == lt_mseg)
			for (int i = 0; i < Curve().n_activeSegments; i++) {
				const MSEGStorage::segment& part = Curve().segments[i];
				for (float value : { part.v0, part.duration, part.cpv, part.cpduration,
						(float)part.type })
					sum = sum * 31 + std::hash<float>()(value);
			}
		if (sum != fSum) {
			fSum = sum;
			const int shape = Lfo().shape.val.i;
			if ((fSheet == kCurveSheet && shape != lt_mseg)
				|| (fSheet == kFormulaSheet && shape != lt_formula))
				OpenSheet(kNoSheet);
			MakeWave();
			if (shape != lt_stepseq)
				MakeLfoWave();
			if (!fDragging)
				Build();
			Refresh();
		}
		const float before = fPeak;
		fPeak = std::max({ Engine().vu_peak[0], Engine().vu_peak[1], 0.f });
		if (std::fabs(fPeak - before) > 0.002f)
			Refresh();
	}

	// The keyboard.

	static bool IsBlack(int key) { return (0x54a >> (key % 12) & 1) != 0; }
	static BRect KeyBox(int key)
	{
		static const int kWhites[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
		const float wide = (kWidth - 4) / kWhiteKeys;
		const int from = key - kLowKey;
		const float x = 2 + wide * (from / 12 * 7 + kWhites[from % 12]);
		if (IsBlack(key))
			return BRect(x + wide - 5, kKeysY, x + wide + 5, kKeysY + 34);
		return BRect(x + 1, kKeysY, x + wide - 1, kKeysY + kKeysHeight - 2);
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
		}
		PressKey(key);
	}
	void PressKey(int key)
	{
		if (key == fPressed)
			return;
		if (fPressed >= 0)
			fSound->Release(fPressed);
		if (key >= 0)
			fSound->Press(key, std::clamp(fVelocity, 1, 127));
		fPressed = key;
		Refresh();
	}

	// Drawing.

	void MakeBuffer()
	{
		const BRect bounds = Bounds();
		fScale = std::clamp(std::min((bounds.Width() + 1) / kWidth,
			(bounds.Height() + 1) / kHeight), kLeastScale, kMostScale);
		fBuffer = std::make_unique<BBitmap>(bounds, B_RGB32, true);
		fCanvas = new BView(bounds, "canvas", B_FOLLOW_NONE, B_WILL_DRAW);
		fBuffer->AddChild(fCanvas);		// owns it
		fStale = true;
	}

	void Paint()
	{
		fCanvas->SetDrawingMode(B_OP_COPY);
		fCanvas->SetHighColor(kGround);
		fCanvas->FillRect(fCanvas->Bounds());
		Pen pen(fCanvas, fScale);
		static const BRect kPanels[] = {
			BRect(2, 2, 150, 60), BRect(152, 2, 600, 60), BRect(602, 2, 902, 60),
			BRect(2, 62, 150, 394), BRect(152, 62, 300, 394), BRect(302, 62, 450, 394),
			BRect(452, 62, 600, 394), BRect(602, 62, 756, 394), BRect(758, 62, 902, 470),
			BRect(2, 396, 756, 472), BRect(2, 474, 902, 568)
		};
		for (int source = 1; source < n_modsources; source++)
			fUsed[source] = Engine().isModsourceUsed((modsources)source);
		pen.Color(kPanel);
		for (const BRect& panel : kPanels)
			pen.Fill(panel, 4);
		pen.Text("SCENE", 27, 11, 7, kDim);
		pen.Text("MODE", 74, 11, 7, kDim);
		pen.Text("SPLIT", 121, 10, 7, kDim);
		pen.Text("VOICES", 121, 40, 7, kDim);
		pen.Text("LFO", 14, 482, 7, kDim);
		if (fSheet != kNoSheet)
			PaintSheet(pen);
		else {
			pen.Text("BEND", 188, 107, 7, kDim);
			PaintWave(pen);
		}
		PaintLfoWave(pen);
		for (int i = 0; i < (int)fItems.size(); i++)
			PaintItem(pen, fItems[i], i == fHover);
		PaintPeak(pen);
		for (const bool black : { false, true })
			for (int key = kLowKey; key <= kHighKey; key++)
				if (IsBlack(key) == black) {
					pen.Color(key == fPressed ? kOrange : black ? kDark : kWhite);
					pen.Fill(KeyBox(key), 1);
				}
		pen.Text(Tip(), 8, kTipY + 11, 10, fNoticeLeft > 0 ? kOrange : kGrey,
			B_ALIGN_LEFT, kWidth - 16);
	}

	std::string Tip() const
	{
		if (fNoticeLeft > 0)
			return fNotice;
		const Item* item = fDragging ? &fDrag : fHover >= 0 && fHover < (int)fItems.size()
			? &fItems[fHover] : nullptr;
		if (item == nullptr)
			return fSheet == kCurveSheet ? "Drag the points and the rings. Double-click makes "
				"or removes a point. The right button changes the line between two."
				: fRouting ? std::string("Drag a slider to say how much ") + SourceName()
				+ " changes it. Double-click takes it away. Escape ends this." : "";
		if (item->kind == kSource)
			return std::string(modsource_names[item->id])
				+ ". Click it twice, then drag the sliders that it should change.";
		if (item->kind == kSlot)
			return "Effect " + item->label + ": " + SlotName(item->id)
				+ ". The right button turns it off and on.";
		if (item->kind == kMacroValue) {
			char text[64];
			snprintf(text, sizeof(text), "Macro %d: %.1f %%", item->id + 1,
				ValueOf(*item) * 100);
			return text;
		}
		if (item->kind == kStep)
			return "Draw the steps. The right button sets the loop and starts envelopes.";
		if (item->kind == kPartial)
			return "How loud harmonic " + std::to_string(item->id + 1) + " is.";
		if (item->kind == kAction && fSheet == kCurveSheet)
			return "Double-click makes or removes a point. The right button changes the "
				"line between two.";
		if (item->kind == kAction || item->kind == kOscillator)
			return "";
		std::string text = About(item->id)->get_full_name();
		text += ": " + About(item->id)->get_display();
		if (CanRoute(*item)) {
			char depth[64];
			snprintf(depth, sizeof(depth), ", %s %+.1f %%", SourceName(),
				Depth(item->id) * 100);
			text += depth;
		}
		return text;
	}

	std::string SlotName(int slot) const
	{
		return Patch().fx[slot].type.get_display();
	}

	void PaintItem(Pen& pen, const Item& item, bool over)
	{
		const BRect box = item.box;
		const float middle = (box.left + box.right) / 2;
		const float base = (box.top + box.bottom) / 2 + 3;
		switch (item.kind) {
			case kSlide:
			case kUpright:
				PaintSlider(pen, item, over);
				return;
			case kSwitch:
			{
				const bool on = fSound->Get(item.id) > 0.5;
				Button(pen, box, on, over);
				std::string name = item.label;
				if (box.Width() < 24) {
					const char* id = About(item.id)->ui_identifier;
					name = strstr(id, "mute") ? "M" : strstr(id, "solo") ? "S"
						: strstr(id, "offset") ? "+" : "=";
				}
				pen.Text(name, middle, base, 7.5, on ? kDark : kGrey, B_ALIGN_CENTER,
					box.Width() - 2);
				return;
			}
			case kChoice:
			case kNumber:
			{
				Button(pen, box, false, over);
				const Setting* setting = About(item.id);
				std::string text = setting->get_display();
				if (setting->ctrltype == ct_scenesel)
					text = setting->val.i == 0 ? "A" : "B";
				if (setting->ctrltype == ct_oscroute)
					text = setting->val.i == 0 ? "F1" : setting->val.i == 1 ? "1+2" : "F2";
				if (setting->ctrltype == ct_pbdepth || setting->ctrltype == ct_polylimit)
					text = std::to_string(setting->val.i);
				if (setting->ctrltype == ct_filtersubtype)
					text = std::to_string(setting->val.i + 1);
				if (box.Height() > 30 && box.Width() > 100) {
					pen.Text(item.label, middle, box.top + 14, 8, kDim, B_ALIGN_CENTER,
						box.Width() - 6);
					pen.Text(text, middle, box.top + 34, 11, kWhite, B_ALIGN_CENTER,
						box.Width() - 8);
				} else
					pen.Text(text, middle, base, 9, kWhite, B_ALIGN_CENTER,
						box.Width() - 4);
				return;
			}
			case kSource:
			{
				const bool chosen = item.id == fSource;
				const bool used = fUsed[item.id];
				Button(pen, box, false, over);
				if (chosen) {
					pen.Color(fRouting ? kBlue : kOrange);
					if (fRouting)
						pen.Fill(box, 2);
					else
						pen.Stroke(box, 2);
				}
				pen.Text(item.label, middle, base, 7.5,
					chosen && fRouting ? kDark : used ? kBlue : kGrey, B_ALIGN_CENTER,
					box.Width() - 3);
				return;
			}
			case kMacroValue:
			{
				pen.Color(kDark);
				pen.Fill(box, 2);
				BRect part = box;
				part.right = box.left + box.Width() * ValueOf(item);
				pen.Color(kOrange);
				if (part.Width() >= 1)
					pen.Fill(part, 2);
				return;
			}
			case kSlot:
			{
				const bool used = Patch().fx[item.id].type.val.i != fxt_off;
				Button(pen, box, false, over);
				if (used) {
					pen.Color(SlotOff(item.id) ? kDim : kGreen);
					pen.Fill(box, 2);
				}
				if (item.id == fSlot) {
					pen.Color(kOrange);
					pen.Stroke(box, 2);
				}
				pen.Text(item.label, middle, base, 8, used ? kDark : kGrey);
				return;
			}
			case kOscillator:
				Button(pen, box, item.id == fOsc, over);
				pen.Text(item.label, middle, base, 9, item.id == fOsc ? kDark : kGrey);
				return;
			case kStep:
			case kPartial:
			{
				const StepSequencerStorage& steps = Steps();
				const bool step = item.kind == kStep;
				pen.Color(step && (item.id < steps.loop_start || item.id > steps.loop_end)
					? kLineColor : kDark);
				pen.Fill(box, 1);
				if (step && (steps.trigmask >> item.id & 1) != 0) {
					pen.Color(kBlue);
					pen.Fill(BRect(box.left, box.top, box.right, box.top + 2));
				}
				const bool uni = step && Lfo().unipolar.val.b;
				const float zero = uni ? box.bottom : (box.top + box.bottom) / 2;
				const float to = zero - ValueOf(item) * box.Height() / (uni ? 1 : 2);
				pen.Color(kOrange);
				pen.Fill(BRect(box.left + 1, std::min(zero, to), box.right - 1,
					std::max(zero, to) + 1));
				return;
			}
			case kAction:
				if (item.id == kDoWave) {
					if (!uses_wavetabledata(Oscillator().type.val.i))
						return;
					const int now = Oscillator().wt.current_id;
					Button(pen, box, false, over);
					pen.Text(now >= 0 && now < (int)Storage().wt_list.size()
						? Storage().wt_list[now].name : "Wavetable", middle, base, 9,
						kWhite, B_ALIGN_CENTER, box.Width() - 6);
					return;
				}
				if (item.id == kDoRoute) {
					Button(pen, box, fRouting, over);
					pen.Text(fRouting ? "Routing" : "Route", middle, base, 10,
						fRouting ? kDark : kWhite);
					return;
				}
				if (item.id == kDoEdit && fSheet != kNoSheet) {
					Button(pen, box, true, over);
					pen.Text(item.label, middle, base, 9, kDark);
					return;
				}
				Button(pen, box, false, over);
				if (item.id == kDoPrevious || item.id == kDoNext) {
					const float way = item.id == kDoNext ? 4 : -4;
					const float y = (box.top + box.bottom) / 2;
					pen.Color(kWhite);
					pen.Triangle(BPoint(middle + way, y), BPoint(middle - way, y - 5),
						BPoint(middle - way, y + 5));
				} else if (item.id == kDoSounds) {
					pen.Text(Patch().name, middle, box.top + 13, 11, kWhite,
						B_ALIGN_CENTER, box.Width() - 10, true);
					pen.Text(Patch().category, middle, box.top + 24, 8, kGrey,
						B_ALIGN_CENTER, box.Width() - 10);
				} else
					pen.Text(item.label, middle, base, 9, kWhite, B_ALIGN_CENTER,
						box.Width() - 6);
				return;
		}
	}

	void Button(Pen& pen, BRect box, bool on, bool over)
	{
		pen.Color(on ? kOrange : over ? kLineColor : kDark);
		pen.Fill(box, 2);
	}

	void PaintSlider(Pen& pen, const Item& item, bool over)
	{
		const Setting& setting = *About(item.id);
		const bool upright = item.kind == kUpright;
		const BRect box = item.box;
		const float value = (float)fSound->Get(item.id);
		const bool off = setting.deactivated && setting.can_deactivate();
		const rgb_color bar = off ? kDim : kOrange;
		// From the middle when it can be less than nothing.
		const float zero = setting.is_bipolar() ? 0.5 : 0;
		const bool route = CanRoute(item);
		const float depth = route ? (float)Depth(item.id) : 0;
		if (upright) {
			const float x = (box.left + box.right) / 2;
			const float low = box.bottom - 12;
			const float high = low - box.top - 4;
			auto at = [&](float v) { return low - std::clamp(v, 0.f, 1.f) * high; };
			pen.Color(kDark);
			pen.Fill(BRect(x - 3, box.top + 4, x + 3, low), 3);
			pen.Color(bar);
			pen.Fill(BRect(x - 3, std::min(at(value), at(zero)), x + 3,
				std::max(at(value), at(zero))));
			if (route) {
				pen.Color(kBlue);
				pen.Fill(BRect(x + 4, std::min(at(value), at(value + depth)), x + 6,
					std::max(at(value), at(value + depth))));
			}
			pen.Color(over ? kWhite : kGrey);
			pen.Fill(BRect(x - 7, at(value) - 2, x + 7, at(value) + 2), 2);
			pen.Text(item.label, x, box.bottom - 1, 7,
				Engine().isModDestUsed(item.id) ? kBlue : kGrey, B_ALIGN_CENTER, 20);
			return;
		}
		const float y = box.bottom - 5;
		const float left = box.left + 5;
		const float wide = box.Width() - 10;
		auto at = [&](float v) { return left + std::clamp(v, 0.f, 1.f) * wide; };
		pen.Text(item.label, left, box.top + 9, 8.5,
			Engine().isModDestUsed(item.id) ? kBlue : off ? kDim : kGrey, B_ALIGN_LEFT,
			wide * 0.58f);
		pen.Text(setting.get_display(), left + wide, box.top + 9, 7.5, kDim,
			B_ALIGN_RIGHT, wide * 0.4f);
		pen.Color(kDark);
		pen.Fill(BRect(left, y - 2, left + wide, y + 2), 2);
		pen.Color(bar);
		pen.Fill(BRect(std::min(at(value), at(zero)), y - 2,
			std::max(at(value), at(zero)), y + 2));
		if (route) {
			pen.Color(kBlue);
			pen.Fill(BRect(std::min(at(value), at(value + depth)), y + 3,
				std::max(at(value), at(value + depth)), y + 4));
		}
		pen.Color(over ? kWhite : kGrey);
		pen.Fill(BRect(at(value) - 2, y - 5, at(value) + 2, y + 5), 2);
	}

	void PaintPeak(Pen& pen)
	{
		const BRect box(763, 14, 896, 24);
		pen.Color(kDark);
		pen.Fill(box, 2);
		// 60 dB
		const float part = fPeak < 0.001f ? 0
			: std::clamp(1 + std::log10(fPeak) / 3, 0.f, 1.f);
		if (part > 0.01f) {
			pen.Color(fPeak > 1 ? kOrange : kGreen);
			pen.Fill(BRect(box.left, box.top, box.left + box.Width() * part, box.bottom),
				2);
		}
	}

	SurgePlugin*				fSurge;
	Synth*						fSound;
	std::vector<Item>			fItems;
	int							fHover = -1;		// in fItems
	int							fOsc = 0;
	int							fLfo = ms_lfo1;
	int							fSlot = fxslot_ains1;
	int							fSource = ms_lfo1;
	bool						fRouting = false;
	bool						fUsed[n_modsources] = {};

	Sheet						fSheet = kNoSheet;
	std::unique_ptr<MSEGStorage>	fCurve;	// a copy, in its sheet
	int							fPoint = -1;	// of the curve, that is dragged
	float						fHeldTime = 0;
	BPoint						fDragFrom;
	float						fDragLevel = 0;
	int							fPart = 0;		// that a menu is for
	int							fSnap = 0;		// parts of 1, 0 for no grid
	BTextView*					fText = NULL;	// the formula, in its sheet
	BFilePanel*					fPanel = NULL;
	std::unique_ptr<EndingFilter>	fFilter;
	std::vector<float>			fWave;
	std::vector<std::pair<float, float>>	fLfoWave;	// least and most

	Item						fDrag = {};
	bool						fDragging = false;
	bool						fDragRoute = false;
	BPoint						fDragAt;
	double						fDragValue = 0;

	bool						fMouseKey = false;
	int							fPressed = -1;
	int							fVelocity = 100;

	std::string					fNotice;
	int							fNoticeLeft = 0;
	size_t						fSum = 0;
	float						fPeak = 0;
	BTextControl*				fName = NULL;
	BMessageRunner*				fTick = NULL;
	std::unique_ptr<BBitmap>	fBuffer;
	BView*						fCanvas = NULL;
	float						fScale = 1;
	bool						fStale = true;
};
SurgeView::SurgeView(SurgePlugin* plugin)
	:
	EditorView(plugin),
	fSurge(plugin)
{
	rect = ViewRect(0, 0, (int32)kWidth, (int32)kHeight);
}

SurgeView::~SurgeView()
{
	Close();
}

void
SurgeView::Close()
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
SurgeView::isPlatformTypeSupported(FIDString type)
{
	return type != nullptr && std::strcmp(type, kPlatformBView) == 0
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
SurgeView::attached(void* parent, FIDString type)
{
	if (parent == nullptr || fView != nullptr
		|| isPlatformTypeSupported(type) != kResultTrue)
		return kResultFalse;
	BView* holder = static_cast<BView*>(parent);
	bool locked = holder->LockLooper();
	fView = new SurgePanel(BRect(0, 0, rect.getWidth() - 1, rect.getHeight() - 1),
		fSurge);
	holder->AddChild(fView);
	if (locked)
		holder->UnlockLooper();
	return EditorView::attached(parent, type);
}

tresult PLUGIN_API
SurgeView::removed()
{
	Close();
	return EditorView::removed();
}

tresult PLUGIN_API
SurgeView::canResize()
{
	return kResultTrue;
}

tresult PLUGIN_API
SurgeView::checkSizeConstraint(ViewRect* size)
{
	if (size == nullptr)
		return kInvalidArgument;
	size->right = std::max(size->right, size->left + (int32)(kWidth * kLeastScale));
	size->bottom = std::max(size->bottom, size->top + (int32)(kHeight * kLeastScale));
	return kResultTrue;
}

tresult PLUGIN_API
SurgeView::onSize(ViewRect* size)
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
