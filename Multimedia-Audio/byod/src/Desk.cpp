// The half of the pedalboard that knows JUCE.

#include "Desk.h"

#include "Board.h"

#include "gui/utils/ErrorMessageView.h"
#include "processors/chain/ProcessorChainActionHelper.h"
#include "processors/chain/ProcessorChainActions.h"
#include "processors/drive/GuitarMLAmp.h"
#include "processors/modulation/MIDIModulator.h"
#include "processors/modulation/Panner.h"
#include "processors/netlist_helpers/CircuitQuantity.h"
#include "processors/netlist_helpers/NetlistViewer.h"
#include "processors/other/LevelDetective.h"
#include "processors/tone/amp_irs/AmpIRs.h"
#include "processors/utility/Oscilloscope.h"
#include "processors/utility/Tuner.h"
#include "state/ParamForwardManager.h"
#include "state/presets/PresetManager.h"

#include <set>

static constexpr int kPictureTime = 40;		// milliseconds from one to the next
static constexpr int kFirstPart = 1000;		// the numbers of circuit parts
static constexpr int kModel = 2000;			// the menu with GuitarML's models
static constexpr int kScopePoints = 160;
static constexpr int kGrain = 10000;		// JUCE keeps places as whole numbers

static_assert(ParamForwardManager::maxParameterCount == 12);

// Pedals that show one of two controls, depending on a switch of theirs.
struct Either {
	const char*	pedal;
	const char*	on;		// the switch
	const char*	yes;	// shown when it is on
	const char*	no;		// shown when it is off
	bool		first;	// before the other controls
};

static const Either kEither[] = {
	{ "Panner", "stereo_mode", "left_pan", "main_pan", true },
	{ "Panner", "stereo_mode", "right_pan", "stereo_width", true },
	{ "Delay", "tempo_sync", "time_tempo_sync", "time_ms", true },
	{ "SVF", "multi_mode", "multi_mode_type", "mode", false },
	{ "Envelope Filter", "direct_control", "freq_mod", "sense", false },
	{ "Clean Gain", "extend", "gain_extended", "gain", false },
	{ "Param Modulator", "bipolar_mode", "bipolar_mod", "unipolar_mod", false },
};

static uint64_t
IdOf(const BaseProcessor* pedal)
{
	return (uint64_t)(uintptr_t)pedal;
}

static Color
ToColor(const juce::Colour& color)
{
	return { color.getRed(), color.getGreen(), color.getBlue() };
}

static std::string
ToText(const juce::String& text)
{
	return text.toStdString();
}

static void
Turned(juce::RangedAudioParameter* parameter, float value)
{
	parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, value));
}

// Upstream names some of the parameters with a unit, and some values without.
static Control
ToControl(juce::RangedAudioParameter* parameter)
{
	Control control;
	control.name = ToText(parameter->getName(40));
	// Of Muff Drive.
	if (control.name.find_first_not_of(' ') == std::string::npos)
		control.name = "Stages";
	control.value = parameter->getValue();
	control.normal = parameter->getDefaultValue();
	control.text = ToText(parameter->getCurrentValueAsText());
	if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(parameter)) {
		control.kind = Control::kMenu;
		control.choice = choice->getIndex();
		for (const juce::String& name : choice->choices)
			control.choices.push_back(ToText(name));
	} else if (dynamic_cast<juce::AudioParameterBool*>(parameter) != nullptr) {
		control.kind = Control::kSwitch;
		control.choice = control.value > 0.5f;
	} else {
		const auto& range = parameter->getNormalisableRange();
		if (range.start < 0 && range.end > 0)
			control.middle = parameter->convertTo0to1(0);
	}
	return control;
}

// A part of a circuit turns through its decades.
static float
PartValue(const netlist::CircuitQuantity& part, float at)
{
	return part.minValue * std::pow(part.maxValue / part.minValue, at);
}

static float
PartPlace(const netlist::CircuitQuantity& part, float value)
{
	return juce::jlimit(0.0f, 1.0f, std::log(value / part.minValue)
		/ std::log(part.maxValue / part.minValue));
}

struct Desk::Watcher : juce::Timer, chowdsp::TrackedByBroadcasters {
	Desk&						desk;
	Board&						board;
	chowdsp::ScopedCallbackList	callbacks;
	std::vector<juce::RangedAudioParameter*> host;	// by their numbers in the host
	std::set<uint64_t>			listening;		// tuners and scopes that work
	juce::FileChooser*			chooser = nullptr;
	uint64_t					asker = 0;		// the pedal that waits for a file
	uint64_t					partsOf = 0;
	juce::uint32				last = 0;
	bool						watching = false;

	Watcher(Desk& desk, Board& board)
		:
		desk(desk),
		board(board)
	{
		callbacks += {
			board.Chain().processorAddedBroadcaster.connect<&Watcher::Added>(this),
			board.Chain().processorRemovedBroadcaster.connect<&Watcher::Removed>(this),
		};
		host.push_back(nullptr);		// the bypass, which is no setting of the board
		for (auto* parameter : board.Settings().processor.getParameters())
			host.push_back(dynamic_cast<juce::RangedAudioParameter*>(parameter));
		jassert((int)host.size() == kParameters);
	}

	~Watcher() override
	{
		stopTimer();
	}

	void Added(BaseProcessor*) { desk.fLayout++; }
	void Removed(const BaseProcessor* pedal)
	{
		listening.erase(IdOf(pedal));
		if (asker == IdOf(pedal)) {
			asker = 0;
			chooser = nullptr;
		}
		if (partsOf == IdOf(pedal))
			partsOf = 0;
		desk.fLayout++;
	}

	BaseProcessor* Find(uint64_t id)
	{
		ProcessorChain& chain = board.Chain();
		if (id == IdOf(&chain.getInputProcessor()))
			return &chain.getInputProcessor();
		if (id == IdOf(&chain.getOutputProcessor()))
			return &chain.getOutputProcessor();
		return FindPedal(id);
	}

	// Not the input or the output.
	BaseProcessor* FindPedal(uint64_t id)
	{
		for (BaseProcessor* pedal : board.Chain().getProcessors())
			if (IdOf(pedal) == id)
				return pedal;
		return nullptr;
	}

	juce::RangedAudioParameter* Find(const ControlKey& key)
	{
		if (key.pedal == 0)
			return key.number > 0 && key.number < kGlobals ? host[(size_t)key.number]
				: nullptr;
		BaseProcessor* pedal = FindPedal(key.pedal);
		if (pedal == nullptr || key.number < 0
			|| key.number >= pedal->getParameters().size())
			return nullptr;
		return dynamic_cast<juce::RangedAudioParameter*>(
			pedal->getParameters()[key.number]);
	}

	netlist::CircuitQuantity* FindPart(const ControlKey& key)
	{
		BaseProcessor* pedal = FindPedal(key.pedal);
		auto* parts = pedal == nullptr ? nullptr : pedal->getNetlistCircuitQuantities();
		const int at = key.number - kFirstPart;
		if (parts == nullptr || at < 0 || at >= (int)parts->size())
			return nullptr;
		return &parts->quantities[(size_t)at];
	}

	bool Has(const ConnectionInfo& cable)
	{
		if (cable.startProc == nullptr || cable.endProc == nullptr || cable.startPort < 0
			|| cable.startPort >= cable.startProc->getNumOutputs())
			return false;
		for (int i = 0; i < cable.startProc->getNumOutputConnections(cable.startPort);
				i++) {
			const ConnectionInfo& one = cable.startProc->getOutputConnection(
				cable.startPort, i);
			if (one.endProc == cable.endProc && one.endPort == cable.endPort)
				return true;
		}
		return false;
	}

	ConnectionInfo ToConnection(const Cable& cable)
	{
		return { Find(cable.from), cable.out, Find(cable.to), cable.in };
	}

	void Put(BaseProcessor* pedal, float x, float y)
	{
		// Right in the corner means to upstream that it has no place yet.
		pedal->setPosition({ juce::jmax(1, juce::roundToInt(x * kGrain)),
			juce::jmax(1, juce::roundToInt(y * kGrain)) }, { kGrain, kGrain });
	}

	void timerCallback() override { TakePicture(); }

	void Changed()
	{
		if (watching && juce::Time::getMillisecondCounter() - last > 10)
			TakePicture();
	}

	void Listen(uint64_t id, bool on);
	void TakePicture();
	Pedal ToPedal(BaseProcessor* pedal, bool fixed);
};

// Reads what a pedal shows besides its controls.
struct PedalFace {
	static bool Connected(const BaseProcessor* pedal, int input)
	{
		return pedal->inputsConnected.contains(input);
	}

	static void Listen(BaseProcessor* pedal, bool on)
	{
		if (auto* tuner = dynamic_cast<Tuner*>(pedal))
			tuner->tunerTask.setShouldBeRunning(on);
		else if (auto* scope = dynamic_cast<Oscilloscope*>(pedal)) {
			scope->scopeTask.setBounds({ 0, 0, kGrain, kGrain });
			scope->scopeTask.setShouldBeRunning(on);
		} else if (auto* midi = dynamic_cast<MidiModulator*>(pedal); midi != nullptr && !on)
			midi->isLearning = false;
	}

	static void Learn(BaseProcessor* pedal, bool on)
	{
		if (auto* midi = dynamic_cast<MidiModulator*>(pedal))
			midi->isLearning = on;
	}

	static void Meter(const std::array<std::atomic<float>, 2>& levels, Pedal& to)
	{
		to.face = Pedal::kMeter;
		for (const std::atomic<float>& level : levels)
			// Steps of a dB, so that silence and a steady tone draw nothing.
			to.facePoints.push_back(std::round(juce::Decibels::gainToDecibels(
				level.load(), -60.0f)));
	}

	static void Read(BaseProcessor* pedal, Pedal& to)
	{
		if (auto* input = dynamic_cast<InputProcessor*>(pedal))
			Meter(input->rmsLevels, to);
		else if (auto* output = dynamic_cast<OutputProcessor*>(pedal))
			Meter(output->rmsLevels, to);
		else if (auto* tuner = dynamic_cast<Tuner*>(pedal)) {
			to.face = Pedal::kTuner;
			const double frequency = tuner->tunerTask.getCurrentFreqHz();
			to.faceOn = frequency >= 20;
			if (!to.faceOn)
				return;
			const auto [note, cents] = chowdsp::TuningHelpers::frequencyHzToNoteAndCents(
				frequency);
			to.faceValue = (float)(int)cents;
			to.faceText = ToText(juce::MidiMessage::getMidiNoteName(note, true, true, 4)
				+ "  " + juce::String(frequency, 1) + " Hz");
		} else if (auto* scope = dynamic_cast<Oscilloscope*>(pedal)) {
			to.face = Pedal::kScope;
			const juce::Path path = scope->scopeTask.getScopePath();
			std::vector<float> all;
			for (juce::Path::Iterator it(path); it.next();)
				all.push_back(1 - 2 * it.y1 / kGrain);
			if (all.size() < 2)
				return;
			for (int i = 0; i < kScopePoints; i++)
				to.facePoints.push_back(all[(size_t)i * (all.size() - 1)
					/ (kScopePoints - 1)]);
		} else if (auto* levels = dynamic_cast<LevelDetective*>(pedal)) {
			to.face = Pedal::kLevels;
			for (int channel = 0; channel < 2; channel++)
				for (int i = 127; i >= 0; i--)
					to.facePoints.push_back(std::max(
						levels->levelVisualizer.peakAt(channel, 2 * i),
						levels->levelVisualizer.peakAt(channel, 2 * i + 1)));
		} else if (auto* midi = dynamic_cast<MidiModulator*>(pedal)) {
			to.face = Pedal::kMidi;
			to.faceValue = (float)midi->modControlValue.load() / 127;
			to.faceText = "CC " + std::to_string(
				chowdsp::AtomicRef { midi->mappedModController }.load());
			to.faceOn = midi->isLearning;
		}
	}

	static bool Conditioned(const GuitarMLAmp* amp)
	{
		return amp->modelArch == GuitarMLAmp::ModelArch::LSTM40Cond;
	}

	static std::string Cabinet(AmpIRs* cabinet)
	{
		return ToText(cabinet->irState.name);
	}

	static bool OwnCabinet(const AmpIRs* cabinet)
	{
		return cabinet->irState.paramIndex == AmpIRs::customIRIndex;
	}

	static juce::String CabinetFiles(AmpIRs* cabinet)
	{
		return cabinet->audioFormatManager.getWildcardForAllFormats();
	}
};

void
Desk::Watcher::Listen(uint64_t id, bool on)
{
	if (BaseProcessor* pedal = FindPedal(id))
		PedalFace::Listen(pedal, on);
	if (on)
		listening.insert(id);
	else
		listening.erase(id);
}

Pedal
Desk::Watcher::ToPedal(BaseProcessor* pedal, bool fixed)
{
	Pedal to;
	to.id = IdOf(pedal);
	to.name = ToText(pedal->getName());
	to.color = ToColor(pedal->getUIOptions().backgroundColour);
	to.light = ToColor(pedal->getUIOptions().powerColour);
	to.fixed = fixed;
	to.on = fixed || !pedal->isBypassed();
	const juce::Point<int> at = pedal->getPosition({ kGrain, kGrain });
	to.x = (float)at.x / kGrain;
	to.y = (float)at.y / kGrain;
	for (int i = 0; i < pedal->getNumInputs(); i++)
		to.in.push_back({ (Port::Kind)pedal->getInputPortType(i),
			ToText(pedal->getTooltipForPort(i, true)), PedalFace::Connected(pedal, i) });
	for (int i = 0; i < pedal->getNumOutputs(); i++)
		to.out.push_back({ (Port::Kind)pedal->getOutputPortType(i),
			ToText(pedal->getTooltipForPort(i, false)),
			pedal->getNumOutputConnections(i) > 0 });
	PedalFace::Read(pedal, to);
	if (fixed)
		return to;

	const int slot = pedal->getForwardingParameterSlotIndex();
	const auto hostOf = [slot](int number) {
		return slot < 0 || number >= ParamForwardManager::maxParameterCount ? -1
			: kGlobals + slot * ParamForwardManager::maxParameterCount + number;
	};
	to.host = hostOf(0);

	juce::AudioProcessorValueTreeState& settings = pedal->getVTS();
	juce::StringArray left = pedal->getUIOptions().paramIDsToSkip;
	left.add("on_off");
	juce::StringArray first;
	const juce::String name = pedal->getName();
	for (const Either& either : kEither) {
		if (name != either.pedal)
			continue;
		const bool on = settings.getRawParameterValue(either.on)->load() > 0.5f;
		const char* const shown = on ? either.yes : either.no;
		left.add(on ? either.no : either.yes);
		left.removeString(shown);
		if (either.first)
			first.add(shown);
	}
	juce::StringArray off;
	for (int i = 0; i < pedal->getNumInputs(); i++) {
		const auto* names = PedalFace::Connected(pedal, i)
			? pedal->getParametersToDisableWhenInputIsConnected(i)
			: pedal->getParametersToEnableWhenInputIsConnected(i);
		if (names != nullptr)
			for (const juce::String& one : *names)
				off.add(one);
	}
	if (name == "Crying Child"
		&& settings.getRawParameterValue("direct_control")->load() > 0.5f)
		off.addArray({ "attack", "release", "depth" });
	if (name == "Laser Trem") {
		auto* mode = dynamic_cast<juce::AudioParameterChoice*>(
			settings.getParameter("mode"));
		if (mode != nullptr && mode->getCurrentChoiceName() != "Spread")
			off.add("spread");
	}
	if (auto* panner = dynamic_cast<Panner*>(pedal); panner && !panner->getStereoMode())
		off.addArray({ "right_pan", "stereo_width" });

	auto* amp = dynamic_cast<GuitarMLAmp*>(pedal);
	if (amp != nullptr && !PedalFace::Conditioned(amp))
		off.add("condition");
	auto* cabinet = dynamic_cast<AmpIRs*>(pedal);

	const auto& parameters = pedal->getParameters();
	size_t firsts = 0;
	for (int i = 0; i < parameters.size(); i++) {
		auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(parameters[i]);
		if (parameter == nullptr || left.contains(parameter->paramID))
			continue;
		Control control = ToControl(parameter);
		control.key = { to.id, i };
		control.host = hostOf(i);
		control.enabled = !off.contains(parameter->paramID);
		if (cabinet != nullptr && parameter->paramID == "ir") {
			control.text = PedalFace::Cabinet(cabinet);
			if (PedalFace::OwnCabinet(cabinet))
				control.choice = (int)control.choices.size() - 1;
			control.choices.back() = "Open a file\u2026";
		}
		if (first.contains(parameter->paramID))
			to.controls.insert(to.controls.begin() + (long)firsts++, control);
		else
			to.controls.push_back(control);
	}
	if (amp != nullptr) {
		Control model;
		model.key = { to.id, kModel };
		model.kind = Control::kMenu;
		model.name = "Model";
		model.text = ToText(amp->getCurrentModelName());
		// As in GuitarMLAmp.cpp.
		model.choices = { "Blues Jr.", "TS9", "Mesa Mini Rectifier (Modern)",
			"Open a file\u2026" };
		model.choice = (int)(std::find(model.choices.begin(), model.choices.end() - 1,
			model.text) - model.choices.begin());
		to.controls.push_back(model);
	}
	return to;
}

void
Desk::Watcher::TakePicture()
{
	auto picture = std::make_shared<Picture>();
	ProcessorChain& chain = board.Chain();
	picture->done = desk.fDone;
	picture->pedals.push_back(ToPedal(&chain.getInputProcessor(), true));
	picture->pedals.push_back(ToPedal(&chain.getOutputProcessor(), true));
	// A new board, on which nothing was moved yet.
	if (picture->pedals[0].x == 0 && picture->pedals[0].y == 0) {
		picture->pedals[0].x = 0.01f;
		picture->pedals[0].y = 0.32f;
	}
	if (picture->pedals[1].x == 0 && picture->pedals[1].y == 0) {
		picture->pedals[1].x = 0.86f;
		picture->pedals[1].y = 0.32f;
	}
	for (BaseProcessor* pedal : chain.getProcessors()) {
		if (!listening.contains(IdOf(pedal)))
			Listen(IdOf(pedal), true);
		picture->pedals.push_back(ToPedal(pedal, false));
	}

	const auto cablesFrom = [&picture](const BaseProcessor* pedal) {
		for (int port = 0; port < pedal->getNumOutputs(); port++)
			for (int i = 0; i < pedal->getNumOutputConnections(port); i++) {
				const ConnectionInfo& one = pedal->getOutputConnection(port, i);
				picture->cables.push_back({ IdOf(one.startProc), one.startPort,
					IdOf(one.endProc), one.endPort });
			}
	};
	cablesFrom(&chain.getInputProcessor());
	for (const BaseProcessor* pedal : chain.getProcessors())
		cablesFrom(pedal);

	for (int i = 1; i < kGlobals; i++) {
		if (host[(size_t)i] == nullptr)
			continue;
		Control control = ToControl(host[(size_t)i]);
		control.key = { 0, i };
		control.host = i;
		picture->globals.push_back(control);
	}

	if (BaseProcessor* pedal = FindPedal(partsOf)) {
		picture->partsOf = partsOf;
		auto* parts = pedal->getNetlistCircuitQuantities();
		picture->partsNote = parts->extraNote;
		int number = kFirstPart;
		for (const netlist::CircuitQuantity& part : *parts) {
			Control control;
			control.key = { partsOf, number++ };
			control.name = part.name;
			control.text = ToText(netlist::toString(part));
			control.value = PartPlace(part, part.value.load());
			control.normal = PartPlace(part, part.defaultValue);
			picture->parts.push_back(control);
		}
	}

	if (const chowdsp::Preset* preset = board.Presets().getCurrentPreset())
		picture->preset = ToText(preset->getName());
	picture->changed = board.Presets().getIsDirty();
	picture->undo = board.Undo().canUndo();
	picture->redo = board.Undo().canRedo();
	last = juce::Time::getMillisecondCounter();

	std::lock_guard<std::mutex> lock(desk.fLock);
	desk.fPicture = picture;
}

// Upstream's pedals talk to their window through functions that belong to no pedal. This
// is the desk that made them talk. Only JUCE's thread uses it.
static std::function<void(const std::string&)> sTell;
static std::function<void(juce::FileChooser&)> sAskFile;
static std::function<void(BaseProcessor&)> sShowParts;

void
ErrorMessageView::showErrorMessage(const String& title, const String& message,
	const String&, Component*)
{
	juce::Logger::writeToLog(title + ": " + message);
	if (sTell)
		sTell(ToText(message.replace("\n\n", " ").replace("\n", " ")));
}

bool
ErrorMessageView::showYesNoBox(const String&, const String&, Component*)
{
	return false;
}

bool
AmpIRs::getCustomComponents(juce::OwnedArray<juce::Component>&,
	chowdsp::HostContextProvider&)
{
	return false;
}

Desk::Desk()
	:
	fBoard(Board::Make())
{
	juce::FileChooser::ask = [](juce::FileChooser& chooser) {
		if (sAskFile)
			sAskFile(chooser);
		else
			chooser.finish({});
	};
	netlist::showParts = [](BaseProcessor& pedal) {
		if (sShowParts)
			sShowParts(pedal);
	};
	Board::Run([this] { fWatcher = std::make_unique<Watcher>(*this, *fBoard); });
}

Desk::~Desk()
{
	// Everything that was asked for has run by then.
	Board::Run([this] { fWatcher.reset(); });
}

void
Desk::Ask(std::function<void(Board&)> work)
{
	const uint64_t number = ++fAsked;
	juce::MessageManager::callAsync([this, number, work = std::move(work)] {
		sTell = [this](const std::string& text) {
			std::lock_guard<std::mutex> lock(fLock);
			fMessage = text;
		};
		sAskFile = [this](juce::FileChooser& chooser) {
			fWatcher->chooser = &chooser;
			std::lock_guard<std::mutex> lock(fLock);
			fQuestion = ToText(chooser.filePatterns);
		};
		sShowParts = [this](BaseProcessor& pedal) { fWatcher->partsOf = IdOf(&pedal); };
		try {
			work(*fBoard);
		} catch (const std::exception& error) {
			sTell(error.what());
		}
		sTell = nullptr;
		sAskFile = nullptr;
		sShowParts = nullptr;
		fDone = number;
		fWatcher->Changed();
	});
}

// The sound.

void
Desk::Init(double rate, int block)
{
	fCopy.reset();
	fMixdown = false;
	fBoard->Init(rate, block);
}

void
Desk::StartMixdown(double rate, int block)
{
	const juce::MemoryBlock data = fBoard->Save();
	fCopy = Board::Make();
	fCopy->Load(data.getData(), data.getSize());
	fCopy->Init(rate, block);
	fMixdown = true;
}

void
Desk::Process(float* const* channels, int count, int samples, const MidiEvent* midi,
	int events, bool bypass, double tempo)
{
	(fMixdown ? fCopy : fBoard)->Process(channels, count, samples, midi, events, bypass,
		tempo);
}

int
Desk::Latency() const
{
	return fBoard->Latency();
}

std::vector<char>
Desk::Save()
{
	const juce::MemoryBlock data = fBoard->Save();
	return { data.begin(), data.end() };
}

bool
Desk::Load(const void* data, size_t size)
{
	return fBoard->Load(data, size);
}

void
Desk::Move(int parameter, float value)
{
	if (parameter > 0 && parameter < kParameters)
		if (auto* setting = fWatcher->host[(size_t)parameter]) {
			if (setting->getValue() != value)
				Turned(setting, value);
			if (!fMixdown)
				return;
			// The copy has the same ones in the same order.
			auto* copy = dynamic_cast<juce::RangedAudioParameter*>(
				fCopy->getParameters()[setting->getParameterIndex()]);
			if (copy != nullptr && copy->getValue() != value)
				Turned(copy, value);
		}
}

// The host.

std::vector<Desk::Parameter>
Desk::Parameters()
{
	std::vector<Parameter> all(kParameters);
	Board::Run([this, &all] {
		for (int i = 1; i < kParameters; i++) {
			juce::RangedAudioParameter* setting = fWatcher->host[(size_t)i];
			if (setting == nullptr)
				continue;
			Parameter& to = all[(size_t)i];
			auto* place = dynamic_cast<chowdsp::ForwardingParameter*>(setting);
			to.used = place == nullptr || place->getParam() != nullptr;
			if (!to.used)
				continue;
			to.name = ToText(setting->getName(100));
			to.value = setting->getValue();
			to.normal = setting->getDefaultValue();
			const int steps = setting->getNumSteps();
			to.steps = setting->isDiscrete() || steps < 100 ? steps - 1 : 0;
		}
	});
	return all;
}

std::string
Desk::TextOf(int parameter, float value)
{
	std::string text;
	Board::Run([&] {
		if (parameter > 0 && parameter < kParameters)
			if (auto* setting = fWatcher->host[(size_t)parameter])
				text = ToText(setting->getText(value, 100));
	});
	return text;
}

bool
Desk::ValueOf(int parameter, const std::string& text, float& value)
{
	bool good = false;
	Board::Run([&] {
		if (parameter <= 0 || parameter >= kParameters)
			return;
		if (auto* setting = fWatcher->host[(size_t)parameter]) {
			value = juce::jlimit(0.0f, 1.0f, setting->getValueForText(text));
			good = true;
		}
	});
	return good;
}

// The window.

void
Desk::Watch(bool on)
{
	Ask([this, on](Board&) {
		fWatcher->watching = on;
		if (on) {
			fWatcher->startTimer(kPictureTime);
			return;
		}
		fWatcher->stopTimer();
		fWatcher->partsOf = 0;
		for (const uint64_t id : std::set<uint64_t>(fWatcher->listening))
			fWatcher->Listen(id, false);
	});
}

std::shared_ptr<const Picture>
Desk::Look()
{
	std::lock_guard<std::mutex> lock(fLock);
	return fPicture;
}

std::string
Desk::Message()
{
	std::lock_guard<std::mutex> lock(fLock);
	return std::exchange(fMessage, {});
}

std::string
Desk::Question()
{
	std::lock_guard<std::mutex> lock(fLock);
	return std::exchange(fQuestion, {});
}

void
Desk::Answer(const std::string& path)
{
	Ask([this, path](Board&) {
		BaseProcessor* pedal = fWatcher->FindPedal(fWatcher->asker);
		juce::FileChooser* chooser = fWatcher->chooser;
		fWatcher->asker = 0;
		fWatcher->chooser = nullptr;
		if (pedal == nullptr)
			return;
		const juce::File file = path.empty() ? juce::File()
			: juce::File(juce::String::fromUTF8(path.c_str()));
		if (chooser != nullptr)
			chooser->finish(file);
		else if (auto* cabinet = dynamic_cast<AmpIRs*>(pedal); cabinet && !path.empty()) {
			auto stream = file.createInputStream();
			if (stream == nullptr)
				throw std::runtime_error("This file cannot be read: " + path);
			cabinet->loadIRFromStream(std::move(stream), {}, file);
		}
		fBoard->Presets().setIsDirty(true);
	});
}

void
Desk::Begin(const ControlKey& key)
{
	Ask([this, key](Board& board) {
		board.Undo().beginNewTransaction();
		if (auto* setting = fWatcher->Find(key))
			setting->beginChangeGesture();
	});
}

void
Desk::Turn(const ControlKey& key, float value)
{
	Ask([this, key, value](Board& board) {
		if (netlist::CircuitQuantity* part = fWatcher->FindPart(key)) {
			part->value = PartValue(*part, juce::jlimit(0.0f, 1.0f, value));
			part->needsUpdate = true;
			board.Presets().setIsDirty(true);
		} else if (auto* setting = fWatcher->Find(key))
			Turned(setting, value);
	});
}

void
Desk::End(const ControlKey& key)
{
	Ask([this, key](Board& board) {
		auto* setting = fWatcher->Find(key);
		if (setting == nullptr)
			return;
		setting->endChangeGesture();
		// Writes it down now, so that it belongs to this step of the undo.
		if (BaseProcessor* pedal = fWatcher->FindPedal(key.pedal))
			pedal->getVTS().copyState();
		else
			board.Settings().copyState();
	});
}

void
Desk::Set(const ControlKey& key, float value)
{
	Begin(key);
	Turn(key, value);
	End(key);
}

void
Desk::Choose(const ControlKey& key, int choice)
{
	Ask([this, key, choice](Board& board) {
		BaseProcessor* pedal = fWatcher->FindPedal(key.pedal);
		if (auto* amp = dynamic_cast<GuitarMLAmp*>(pedal); amp && key.number == kModel) {
			fWatcher->asker = key.pedal;
			amp->loadModel(choice);
			board.Presets().setIsDirty(true);
			return;
		}
		auto* setting = dynamic_cast<juce::AudioParameterChoice*>(fWatcher->Find(key));
		if (setting == nullptr)
			return;
		auto* cabinet = dynamic_cast<AmpIRs*>(pedal);
		if (cabinet != nullptr && setting->paramID == "ir"
			&& choice == setting->choices.size() - 1) {
			fWatcher->asker = key.pedal;
			fWatcher->chooser = nullptr;
			std::lock_guard<std::mutex> lock(fLock);
			fQuestion = ToText(PedalFace::CabinetFiles(cabinet));
			return;
		}
		board.Undo().beginNewTransaction();
		// The same one again, after a file of the user.
		if (cabinet != nullptr && setting->getIndex() == choice)
			cabinet->parameterChanged(setting->paramID, (float)choice);
		setting->beginChangeGesture();
		Turned(setting, setting->convertTo0to1((float)choice));
		setting->endChangeGesture();
		if (pedal != nullptr)
			pedal->getVTS().copyState();
		else
			board.Settings().copyState();
	});
}

void
Desk::TurnOn(uint64_t pedal, bool on)
{
	Set({ pedal, 0 }, on ? 1 : 0);
}

void
Desk::Learn(uint64_t id, bool on)
{
	Ask([this, id, on](Board&) {
		if (BaseProcessor* pedal = fWatcher->FindPedal(id))
			PedalFace::Learn(pedal, on);
	});
}

void
Desk::Add(const std::string& name, float x, float y)
{
	Ask([this, name, x, y](Board& board) {
		auto pedal = board.Chain().getProcStore().createProcByName(name);
		if (pedal == nullptr)
			return;
		fWatcher->Put(pedal.get(), x, y);
		board.Chain().getActionHelper().addProcessor(std::move(pedal));
	});
}

// Whether the sound goes in and out at the first ports, and all of it comes out there.
// The others, if any, are for modulation and levels.
static bool
IsThrough(const BaseProcessor& pedal)
{
	if (pedal.getNumInputs() == 0 || pedal.getNumOutputs() == 0
		|| pedal.getInputPortType(0) != PortType::audio)
		return false;
	for (int i = 0; i < pedal.getNumOutputs(); i++)
		if ((pedal.getOutputPortType(i) == PortType::audio) != (i == 0))
			return false;
	return true;
}

static void
Wire(Board& board, const ConnectionInfo& cable, bool remove = false)
{
	board.Undo().perform(new AddOrRemoveConnection(board.Chain(), ConnectionInfo(cable),
		remove));
}

void
Desk::AddToEnd(const std::string& name, float x, float y)
{
	Ask([this, name, x, y](Board& board) {
		ProcessorChain& chain = board.Chain();
		auto pedal = chain.getProcStore().createProcByName(name);
		if (pedal == nullptr)
			return;
		fWatcher->Put(pedal.get(), x, y);
		const bool through = IsThrough(*pedal);
		ConnectionInfo last {};
		const auto look = [&](BaseProcessor* one) {
			for (int port = 0; port < one->getNumOutputs(); port++)
				for (int i = 0; i < one->getNumOutputConnections(port); i++)
					if (one->getOutputConnection(port, i).endProc
							== &chain.getOutputProcessor())
						last = one->getOutputConnection(port, i);
		};
		look(&chain.getInputProcessor());
		for (BaseProcessor* one : chain.getProcessors())
			look(one);
		if (through && last.startProc != nullptr)
			chain.getActionHelper().replaceConnectionWithProcessor(std::move(pedal),
				last);
		else
			chain.getActionHelper().addProcessor(std::move(pedal));
	});
}

void
Desk::Insert(const Cable& cable, const std::string& name, float x, float y)
{
	Ask([this, cable, name, x, y](Board& board) {
		ConnectionInfo info = fWatcher->ToConnection(cable);
		auto pedal = board.Chain().getProcStore().createProcByName(name);
		if (pedal == nullptr || !fWatcher->Has(info))
			return;
		fWatcher->Put(pedal.get(), x, y);
		board.Chain().getActionHelper().replaceConnectionWithProcessor(std::move(pedal),
			info);
	});
}

void
Desk::PutInto(const Cable& cable, uint64_t id)
{
	Ask([this, cable, id](Board& board) {
		const ConnectionInfo info = fWatcher->ToConnection(cable);
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr || pedal == info.startProc || pedal == info.endProc
			|| !fWatcher->Has(info) || pedal->getNumInputs() == 0
			|| pedal->getNumOutputs() == 0)
			return;
		board.Undo().beginNewTransaction();
		Wire(board, info, true);
		Wire(board, { info.startProc, info.startPort, pedal, 0 });
		Wire(board, { pedal, 0, info.endProc, info.endPort });
	});
}

// What went into the pedal goes to where its sound went.
static void
TakeOut(Board& board, BaseProcessor* pedal)
{
	ProcessorChain& chain = board.Chain();
	ConnectionInfo from {};
	const auto look = [&](BaseProcessor* one) {
		for (int port = 0; port < one->getNumOutputs(); port++)
			for (int i = 0; i < one->getNumOutputConnections(port); i++) {
				const ConnectionInfo& cable = one->getOutputConnection(port, i);
				if (cable.endProc == pedal && cable.endPort == 0)
					from = cable;
			}
	};
	look(&chain.getInputProcessor());
	for (BaseProcessor* one : chain.getProcessors())
		look(one);
	std::vector<ConnectionInfo> to;
	if (pedal->getNumOutputs() > 0)
		for (int i = 0; i < pedal->getNumOutputConnections(0); i++)
			to.push_back(pedal->getOutputConnection(0, i));
	chain.getActionHelper().removeProcessor(pedal);
	if (from.startProc == nullptr)
		return;
	for (const ConnectionInfo& cable : to)
		Wire(board, { from.startProc, from.startPort, cable.endProc, cable.endPort });
}

void
Desk::Replace(uint64_t id, const std::string& name)
{
	Ask([this, id, name](Board& board) {
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr)
			return;
		if (name.empty()) {
			TakeOut(board, pedal);
			return;
		}
		auto other = board.Chain().getProcStore().createProcByName(name);
		if (other == nullptr || other->getNumInputs() != pedal->getNumInputs()
			|| other->getNumOutputs() != pedal->getNumOutputs())
			return;
		board.Chain().getActionHelper().replaceProcessor(std::move(other), pedal);
	});
}

void
Desk::Duplicate(uint64_t id)
{
	Ask([this, id](Board& board) {
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr)
			return;
		const juce::Point<int> at = pedal->getPosition({ kGrain, kGrain });
		board.Chain().getProcStore().duplicateProcessor(*pedal);
		fWatcher->Put(board.Chain().getProcessors().getLast(),
			(float)at.x / kGrain + 0.04f, (float)at.y / kGrain + 0.06f);
	});
}

void
Desk::Remove(const std::vector<uint64_t>& ids)
{
	Ask([this, ids](Board& board) {
		juce::Array<BaseProcessor*> pedals;
		for (const uint64_t id : ids)
			if (BaseProcessor* pedal = fWatcher->FindPedal(id))
				pedals.add(pedal);
		if (pedals.size() == 1)
			board.Chain().getActionHelper().removeProcessor(pedals[0]);
		else if (!pedals.isEmpty())
			board.Chain().getActionHelper().removeProcessorBatch(pedals);
	});
}

void
Desk::Place(uint64_t id, float x, float y)
{
	Ask([this, id, x, y](Board& board) {
		if (BaseProcessor* pedal = fWatcher->Find(id)) {
			fWatcher->Put(pedal, x, y);
			board.Presets().setIsDirty(true);
		}
	});
}

void
Desk::Connect(const Cable& cable)
{
	Ask([this, cable](Board& board) {
		ConnectionInfo info = fWatcher->ToConnection(cable);
		if (info.startProc == nullptr || info.endProc == nullptr
			|| cable.out < 0 || cable.out >= info.startProc->getNumOutputs()
			|| cable.in < 0 || cable.in >= info.endProc->getNumInputs()
			|| PedalFace::Connected(info.endProc, cable.in))
			return;
		board.Chain().getActionHelper().addConnection(std::move(info));
	});
}

void
Desk::Disconnect(const Cable& cable)
{
	Ask([this, cable](Board& board) {
		ConnectionInfo info = fWatcher->ToConnection(cable);
		if (fWatcher->Has(info))
			board.Chain().getActionHelper().removeConnection(std::move(info));
	});
}

void
Desk::Undo()
{
	Ask([](Board& board) { board.Undo().undo(); });
}

void
Desk::Redo()
{
	Ask([](Board& board) { board.Undo().redo(); });
}

void
Desk::OpenPreset(int number)
{
	Ask([number](Board& board) {
		if (number >= 0 && number < board.Presets().getNumPresets())
			board.Presets().loadPresetFromIndex(number);
	});
}

void
Desk::OpenPreset(const std::string& path)
{
	Ask([path](Board& board) {
		static_cast<PresetManager&>(board.Presets()).loadPresetSafe(
			std::make_unique<chowdsp::Preset>(
				juce::File(juce::String::fromUTF8(path.c_str()))), nullptr);
	});
}

void
Desk::SavePreset(const std::string& path)
{
	Ask([path](Board& board) {
		const juce::File file = juce::File(juce::String::fromUTF8(path.c_str()))
			.withFileExtension(PresetConstants::presetExt);
		if (!file.getParentDirectory().createDirectory()
			|| !file.getParentDirectory().hasWriteAccess())
			throw std::runtime_error("There is no writing into "
				+ ToText(file.getParentDirectory().getFullPathName()));
		board.Presets().chowdsp::PresetManager::saveUserPreset(file);
	});
}

static std::vector<MenuItem>
ToMenu(const juce::PopupMenu& menu, juce::Colour marked)
{
	std::vector<MenuItem> items;
	for (const juce::PopupMenu::Item& item : menu.items) {
		MenuItem to;
		to.name = ToText(item.text);
		to.enabled = item.isEnabled;
		to.id = item.isSeparator || item.isSectionHeader ? 0 : item.itemID;
		to.marked = item.isTicked || (item.colour == marked && to.id != 0);
		if (item.subMenu != nullptr)
			to.items = ToMenu(*item.subMenu, marked);
		items.push_back(to);
	}
	return items;
}

// Upstream numbers its items from 1, and leaves the one for the circuit at 0.
static constexpr int kPartsItem = 999;

std::vector<MenuItem>
Desk::MenuOf(uint64_t id)
{
	std::vector<MenuItem> items;
	Board::Run([&] {
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr)
			return;
		juce::PopupMenu menu;
		pedal->addToPopupMenu(menu);
		for (juce::PopupMenu::Item& item : menu.items)
			if (item.action != nullptr && item.itemID == 0)
				item.itemID = kPartsItem;
		items = ToMenu(menu, pedal->getUIOptions().powerColour);
	});
	return items;
}

void
Desk::PickMenu(uint64_t id, int number)
{
	Ask([this, id, number](Board&) {
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr)
			return;
		juce::PopupMenu menu;
		pedal->addToPopupMenu(menu);
		for (const juce::PopupMenu::Item& item : menu.items)
			if (item.action != nullptr && item.isEnabled
				&& item.itemID == (number == kPartsItem ? 0 : number)) {
				item.action();
				pedal->getVTS().copyState();
				return;
			}
	});
}

void
Desk::HideParts()
{
	Ask([this](Board&) { fWatcher->partsOf = 0; });
}

PedalInfo
Desk::InfoOf(uint64_t id)
{
	PedalInfo info;
	Board::Run([&] {
		BaseProcessor* pedal = fWatcher->FindPedal(id);
		if (pedal == nullptr)
			return;
		const auto& from = pedal->getUIOptions().info;
		info = { ToText(pedal->getName()), ToText(from.description),
			ToText(from.authors.joinIntoString(", ")), ToText(from.infoLink) };
	});
	return info;
}

std::vector<PresetName>
Desk::Presets()
{
	std::vector<PresetName> names;
	Board::Run([&] {
		std::map<juce::String, juce::String> groups;
		for (const chowdsp::Preset& preset : PresetManager::getFactoryPresets(
				fBoard->Chain().getProcStore()))
			groups[preset.getName()] = preset.getCategory();
		for (int i = 0; i < fBoard->Presets().getNumPresets(); i++) {
			const juce::String name = fBoard->Presets().getPresetName(i);
			names.push_back({ ToText(name), ToText(groups[name]) });
		}
	});
	return names;
}

const std::vector<PedalType>&
Desk::Types()
{
	static const std::vector<PedalType> types = [] {
		std::vector<PedalType> all;
		for (const ProcessorType type : { Drive, Tone, Modulation, Utility, Other })
			for (const auto& [name, entry] : ProcessorStore::getStoreMap())
				if (entry.info.type == type)
					all.push_back({ ToText(name),
						std::string(magic_enum::enum_name(type)),
						entry.info.numInputs, entry.info.numOutputs });
		return all;
	}();
	return types;
}

bool
Desk::Fits(const Picture& picture, const Cable& cable)
{
	for (const Cable& one : picture.cables)
		if (one.to == cable.to && one.in == cable.in)
			return false;
	// Does the sound of the end reach the start already?
	std::vector<uint64_t> reached = { cable.to };
	for (size_t i = 0; i < reached.size(); i++) {
		if (reached[i] == cable.from)
			return false;
		for (const Cable& one : picture.cables)
			if (one.from == reached[i]
				&& std::find(reached.begin(), reached.end(), one.to) == reached.end())
				reached.push_back(one.to);
	}
	return true;
}
