#include "Plugin.h"

#include "SurgeView.h"

#include "base/source/fstreamer.h"
#include "base/source/fstring.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <dlfcn.h>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kPluginId(0x2c9d41e7, 0x86f54b1a, 0xa07be35c, 0xd4186f92);

static const size_t kMostEvents = 8192;		// in one block

// The controls of a MIDI keyboard come from the host as settings, 130 for each channel.
static const int kMidiFirst = 10000;
static const int kPerChannel = 130;
static const int kMidiCount = 16 * kPerChannel;

static const int32 kMostState = 64 * 1024 * 1024;	// some sounds have wavetables

static void
ToHost(const std::string& text, String128 out)
{
	String wide;
	wide.fromUTF8(text.c_str());
	wide.copyTo16(out, 0, 127);
}

// The sounds and wavetables are in the folder of the plug-in.
static std::string
DataFolder()
{
	Dl_info info;
	if (dladdr(reinterpret_cast<const void*>(&DataFolder), &info) == 0
		|| info.dli_fname == nullptr)
		return "";
	fs::path path(info.dli_fname);
	return (path.parent_path().parent_path() / "Resources" / "Data").string();
}

SurgePlugin::SurgePlugin()
{
	fEvents.reserve(kMostEvents);
}

FUnknown*
SurgePlugin::Create(void*)
{
	return static_cast<IAudioProcessor*>(new SurgePlugin);
}

tresult PLUGIN_API
SurgePlugin::initialize(FUnknown* context)
{
	tresult result = SingleComponentEffect::initialize(context);
	if (result != kResultOk)
		return result;
	addEventInput(STR16("Notes"), 16);
	addAudioInput(STR16("Side input"), SpeakerArr::kStereo, kAux, 0);
	addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
	try {
		fSound = std::make_unique<Synth>(DataFolder());
	} catch (const std::exception&) {
		return kResultFalse;
	}
	for (int i = 0; i < kMacros; i++)
		fIds.push_back(kMacroFirst + i);
	for (int i = 0; i < fSound->CountSettings(); i++)
		if (fSound->Has(i))
			fIds.push_back(i);
	return kResultOk;
}

tresult PLUGIN_API
SurgePlugin::setBusArrangements(SpeakerArrangement* in, int32 ins,
	SpeakerArrangement* out, int32 outs)
{
	// The buses never change. MediaWerks asks for a side input without channels as long as
	// nothing is connected, and would lose the sound of a synth that said yes.
	return ins == 1 && in[0] == SpeakerArr::kStereo && outs == 1
		&& out[0] == SpeakerArr::kStereo ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API
SurgePlugin::canProcessSampleSize(int32 size)
{
	return size == kSample32 ? kResultTrue : kResultFalse;
}

// A note or an echo may go on for ever, so nobody knows.
uint32 PLUGIN_API
SurgePlugin::getTailSamples()
{
	return kInfiniteTail;
}

uint32 PLUGIN_API
SurgePlugin::getProcessContextRequirements()
{
	return kNeedTempo | kNeedProjectTimeMusic | kNeedTimeSignature | kNeedTransportState;
}

tresult PLUGIN_API
SurgePlugin::setActive(TBool active)
{
	if (active)
		fSound->Start(processSetup.sampleRate);
	else
		fSound->Stop();
	return SingleComponentEffect::setActive(active);
}

tresult PLUGIN_API
SurgePlugin::process(ProcessData& data)
{
	fEvents.clear();
	if (const ProcessContext* now = data.processContext) {
		if ((now->state & ProcessContext::kTempoValid) != 0 && now->tempo > 0)
			fTempo.tempo = now->tempo;
		if ((now->state & ProcessContext::kTimeSigValid) != 0
			&& now->timeSigNumerator > 0 && now->timeSigDenominator > 0) {
			fTempo.numerator = now->timeSigNumerator;
			fTempo.denominator = now->timeSigDenominator;
		}
		fTempo.playing = (now->state & ProcessContext::kPlaying) != 0;
		if ((now->state & ProcessContext::kProjectTimeMusicValid) != 0)
			fTempo.position = now->projectTimeMusic;
		else
			fTempo.position = now->projectTimeSamples * fTempo.tempo
				/ (60 * processSetup.sampleRate);
	}
	StartMixdown(data);
	TakeChanges(data.inputParameterChanges);
	TakeNotes(data.inputEvents);
	std::stable_sort(fEvents.begin(), fEvents.end(),
		[](const NoteEvent& a, const NoteEvent& b) { return a.at < b.at; });
	if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2
		|| data.outputs[0].channelBuffers32 == nullptr
		|| data.outputs[0].channelBuffers32[0] == nullptr
		|| data.outputs[0].channelBuffers32[1] == nullptr) {
		fSound->Process(fEvents, fTempo, nullptr, nullptr, nullptr, nullptr, 0);
		return kResultOk;
	}
	const float* in[2] = {};
	if (data.numInputs > 0 && data.inputs[0].numChannels > 0
		&& data.inputs[0].channelBuffers32 != nullptr) {
		in[0] = data.inputs[0].channelBuffers32[0];
		in[1] = data.inputs[0].channelBuffers32[data.inputs[0].numChannels > 1 ? 1 : 0];
	}
	fSound->Process(fEvents, fTempo, in[0], in[1], data.outputs[0].channelBuffers32[0],
		data.outputs[0].channelBuffers32[1], data.numSamples);
	data.outputs[0].silenceFlags = 0;
	return kResultOk;
}

// A host does not stop the plug-in between playing and a mixdown.
void
SurgePlugin::StartMixdown(const ProcessData& data)
{
	const ProcessContext* now = data.processContext;
	const bool runs = data.processMode == kOffline && now != nullptr
		&& (now->state & ProcessContext::kPlaying) != 0;
	// Some mixdowns begin a little before the song, others right at its start.
	if (runs && (!fMixdown || now->projectTimeSamples != fNext
			|| now->projectTimeSamples == 0))
		fSound->Restart(now->projectTimeSamples);
	fMixdown = runs;
	if (runs)
		fNext = now->projectTimeSamples + data.numSamples;
}

void
SurgePlugin::Add(const NoteEvent& event)
{
	if (fEvents.size() < kMostEvents)
		fEvents.push_back(event);
}

void
SurgePlugin::TakeChanges(IParameterChanges* changes)
{
	const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
	for (int32 i = 0; i < count; i++) {
		IParamValueQueue* queue = changes->getParameterData(i);
		const int32 points = queue != nullptr ? queue->getPointCount() : 0;
		const int id = queue != nullptr ? (int)queue->getParameterId() : -1;
		for (int32 k = 0; k < points; k++) {
			int32 at;
			ParamValue value;
			if (queue->getPoint(k, at, value) != kResultTrue)
				continue;
			value = std::clamp(value, 0.0, 1.0);
			const int midi = id - kMidiFirst;
			if (midi < 0) {
				Add({ NoteEvent::kSetting, at, 0, id, value });
				continue;
			}
			if (midi >= kMidiCount)
				continue;
			const int number = midi % kPerChannel;
			const NoteEvent::Kind kind = number == kPitchBend ? NoteEvent::kBend
				: number == kAfterTouch ? NoteEvent::kPressure : NoteEvent::kControl;
			Add({ kind, at, midi / kPerChannel, number, value });
		}
	}
}

void
SurgePlugin::TakeNotes(IEventList* events)
{
	const int32 count = events != nullptr ? events->getEventCount() : 0;
	for (int32 i = 0; i < count; i++) {
		Event event;
		if (events->getEvent(i, event) != kResultOk)
			continue;
		if (event.type == Event::kNoteOnEvent)
			Add({ NoteEvent::kNoteOn, event.sampleOffset, event.noteOn.channel & 15,
				event.noteOn.pitch & 127, std::clamp(event.noteOn.velocity, 0.f, 1.f) });
		else if (event.type == Event::kNoteOffEvent)
			Add({ NoteEvent::kNoteOff, event.sampleOffset, event.noteOff.channel & 15,
				event.noteOff.pitch & 127,
				std::clamp(event.noteOff.velocity, 0.f, 1.f) });
		else if (event.type == Event::kPolyPressureEvent)
			Add({ NoteEvent::kKeyPressure, event.sampleOffset,
				event.polyPressure.channel & 15, event.polyPressure.pitch & 127,
				std::clamp(event.polyPressure.pressure, 0.f, 1.f) });
	}
}

tresult PLUGIN_API
SurgePlugin::setState(IBStream* stream)
{
	if (stream == nullptr || !fSound)
		return kResultFalse;
	IBStreamer in(stream, kLittleEndian);
	int32 size = 0;
	if (!in.readInt32(size) || size <= 0 || size > kMostState)
		return kResultFalse;
	std::string state(size, 0);
	if (in.readRaw(state.data(), size) != size)
		return kResultFalse;
	fSound->SetState(state);
	return kResultOk;
}

tresult PLUGIN_API
SurgePlugin::getState(IBStream* stream)
{
	if (stream == nullptr || !fSound)
		return kResultFalse;
	const std::string state = fSound->State();
	IBStreamer out(stream, kLittleEndian);
	const int32 size = (int32)state.size();
	return size > 0 && out.writeInt32(size) && out.writeRaw(state.data(), size) == size
		? kResultOk : kResultFalse;
}

int32 PLUGIN_API
SurgePlugin::getParameterCount()
{
	return (int32)fIds.size() + kMidiCount;
}

tresult PLUGIN_API
SurgePlugin::getParameterInfo(int32 index, ParameterInfo& info)
{
	if (index < 0 || index >= getParameterCount())
		return kInvalidArgument;
	info = {};
	info.unitId = kRootUnitId;
	const int midi = index - (int)fIds.size();
	if (midi >= 0) {
		info.id = kMidiFirst + midi;
		// Hosts know these by their name, and leave them out of their lists.
		ToHost("MIDI CC " + std::to_string(midi / kPerChannel + 1) + "|"
			+ std::to_string(midi % kPerChannel), info.title);
		info.flags = ParameterInfo::kIsHidden;
		info.defaultNormalizedValue = midi % kPerChannel == kPitchBend ? 8192.0 / 16383
			: 0;
		return kResultOk;
	}
	const int id = fIds[index];
	info.id = id;
	info.flags = ParameterInfo::kCanAutomate;
	SurgeSynthesizer& engine = fSound->Engine();
	if (id >= kMacroFirst) {
		const int macro = id - kMacroFirst;
		ToHost("Macro " + std::to_string(macro + 1) + " "
			+ engine.storage.getPatch().CustomControllerLabel[macro], info.title);
		return kResultOk;
	}
	const ::Parameter* setting = engine.storage.getPatch().param_ptr[id];
	std::string name = setting->get_full_name();
	if (setting->scene > 0)
		name = (setting->scene == 1 ? "A " : "B ") + name;
	ToHost(name, info.title);
	info.defaultNormalizedValue = setting->get_default_value_f01();
	if (setting->ctrltype == ct_none)
		info.flags = ParameterInfo::kIsHidden;
	return kResultOk;
}

tresult PLUGIN_API
SurgePlugin::getParamStringByValue(ParamID id, ParamValue value, String128 text)
{
	if (!fSound->Has((int)id))
		return kResultFalse;
	if ((int)id >= kMacroFirst) {
		char out[32];
		snprintf(out, sizeof(out), "%.1f %%", value * 100);
		ToHost(out, text);
		return kResultOk;
	}
	ToHost(fSound->Engine().storage.getPatch().param_ptr[id]->get_display(true,
		(float)value), text);
	return kResultOk;
}

tresult PLUGIN_API
SurgePlugin::getParamValueByString(ParamID id, TChar* text, ParamValue& value)
{
	if (!fSound->Has((int)id))
		return kResultFalse;
	String narrow(text);
	narrow.toMultiByte(kCP_Utf8);
	if ((int)id >= kMacroFirst) {
		value = std::clamp(atof(narrow.text8()) / 100, 0.0, 1.0);
		return kResultOk;
	}
	::Parameter* setting = fSound->Engine().storage.getPatch().param_ptr[id];
	pdata plain;
	std::string problem;
	if (!setting->set_value_from_string_onto(narrow.text8(), plain, problem))
		return kResultFalse;
	value = setting->value_to_normalized(setting->valtype == vt_float ? plain.f
		: setting->valtype == vt_int ? (float)plain.i : (float)plain.b);
	return kResultOk;
}

ParamValue PLUGIN_API
SurgePlugin::getParamNormalized(ParamID id)
{
	if ((int)id >= kMidiFirst)
		return (id - kMidiFirst) % kPerChannel == kPitchBend ? 8192.0 / 16383 : 0;
	return fSound ? fSound->Get((int)id) : 0;
}

// The engine gets its changes with the sound, at the right time.
tresult PLUGIN_API
SurgePlugin::setParamNormalized(ParamID id, ParamValue)
{
	return (int)id >= kMidiFirst || (fSound && fSound->Has((int)id)) ? kResultTrue
		: kResultFalse;
}

tresult PLUGIN_API
SurgePlugin::getMidiControllerAssignment(int32 bus, int16 channel, CtrlNumber number,
	ParamID& id)
{
	if (bus != 0 || channel < 0 || channel > 15 || number < 0 || number >= kPerChannel)
		return kResultFalse;
	id = kMidiFirst + channel * kPerChannel + number;
	return kResultTrue;
}

IPlugView* PLUGIN_API
SurgePlugin::createView(FIDString name)
{
	if (name == nullptr || std::strcmp(name, ViewType::kEditor) != 0 || !fSound)
		return nullptr;
	return new SurgeView(this);
}

void
SurgePlugin::Turn(int id, double value)
{
	fSound->Set(id, value);
	performEdit(id, value);
}

void
SurgePlugin::TellHost()
{
	if (componentHandler != nullptr)
		componentHandler->restartComponent(kParamValuesChanged | kParamTitlesChanged);
	setDirty(true);
}

BEGIN_FACTORY_DEF("Surge Synth Team", "https://surge-synthesizer.github.io", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kPluginId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "Surge XT", 0, "Instrument|Synth",
	SURGE_PORT_VERSION, kVstVersionString, SurgePlugin::Create)

END_FACTORY
