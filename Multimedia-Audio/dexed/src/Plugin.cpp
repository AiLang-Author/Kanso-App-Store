// Dexed as a VST3 for Kanso: the half that makes the sound, and the list of both.

#include "Controller.h"
#include "State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kProcessorId(0x5f0c2d1e, 0x7b9a4c63, 0x9e41d7a2, 0x30b86f15);
static const FUID kControllerId(0x8d27e64b, 0x16f34a0d, 0xb35c82e9, 0x47a1d05c);

static const size_t kMostEvents = 4096;		// in one block

class DexedProcessor : public AudioEffect {
public:
	DexedProcessor()
	{
		setControllerClass(kControllerId);
		fEvents.reserve(kMostEvents);
		// As upstream, the first voice of its own bank.
		Extra extra;
		extra.bank = OwnBanks()[0];
		const Voice voice = extra.bank.Get(0);
		extra.name = voice.name;
		fSound->SetExtra(extra);
		for (int i = 0; i < kSettingCount; i++)
			fValues[i] = Normalized(i, i < kVoiceBytes ? voice.bytes[i]
				: About(i).normal);
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new DexedProcessor);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::initialize(context);
		if (result != kResultOk)
			return result;
		addEventInput(STR16("Notes"), 16);
		addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
		return kResultOk;
	}

	tresult PLUGIN_API connect(IConnectionPoint* other) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::connect(other);
		if (result != kResultOk)
			return result;
		if (IPtr<IMessage> message = owned(allocateMessage())) {
			message->setMessageID(kSoundMessage);
			message->getAttributes()->setInt(kSoundNumber, Publish(fSound));
			sendMessage(message);
		}
		return kResultOk;
	}

	tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 ins,
		SpeakerArrangement* out, int32 outs) SMTG_OVERRIDE
	{
		if (ins != 0 || outs != 1
			|| (out[0] != SpeakerArr::kMono && out[0] != SpeakerArr::kStereo))
			return kResultFalse;
		return AudioEffect::setBusArrangements(in, ins, out, outs);
	}

	tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE
	{
		return size == kSample32 ? kResultTrue : kResultFalse;
	}

	// A note may take minutes to fade, so nobody knows.
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE { return kInfiniteTail; }

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active)
			Restart();
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		fEvents.clear();
		if (fStale.exchange(false))
			SetAll();
		StartMixdown(data);
		TakeChanges(data.inputParameterChanges);
		TakeNotes(data.inputEvents);
		std::stable_sort(fEvents.begin(), fEvents.end(),
			[](const Event& a, const Event& b) { return a.at < b.at; });
		float* out = nullptr;
		if (data.numSamples > 0 && data.numOutputs > 0 && data.outputs[0].numChannels > 0
			&& data.outputs[0].channelBuffers32 != nullptr)
			out = data.outputs[0].channelBuffers32[0];
		if (out == nullptr) {
			fSound->Process(fEvents, nullptr, 0);
			return kResultOk;
		}
		fSound->Process(fEvents, out, data.numSamples);
		// A DX7 has one channel.
		for (int32 i = 1; i < data.outputs[0].numChannels; i++)
			if (data.outputs[0].channelBuffers32[i] != nullptr)
				std::copy_n(out, data.numSamples, data.outputs[0].channelBuffers32[i]);
		data.outputs[0].silenceFlags = 0;
		return kResultOk;
	}

	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		std::vector<double> values;
		Extra extra;
		if (!ReadState(state, values, extra))
			return kResultFalse;
		std::string problem;
		if (!fSound->Retune(extra.scale, extra.keys, problem)) {
			extra.scale = extra.scaleName = extra.keys = extra.keysName = "";
			fSound->Retune("", "", problem);
		}
		fSound->SetExtra(extra);
		for (int i = 0; i < kSettingCount; i++)
			fValues[i] = values[i];
		fStale = true;
		return kResultOk;
	}

	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
	{
		const std::vector<double> values(std::begin(fValues), std::end(fValues));
		return WriteState(state, values, fSound->GetExtra()) ? kResultOk : kResultFalse;
	}

private:
	using Event = ::Event;

	void SetAll()
	{
		for (int i = 0; i < kSettingCount; i++)
			fSound->Set(i, Plain(i, fValues[i]));
	}

	void Restart()
	{
		SetAll();
		fSound->Init(processSetup.sampleRate);
	}

	// A host does not stop the plug-in between playing and a mixdown. Without a fresh
	// start old notes would be in it, and the LFO somewhere else each time.
	void StartMixdown(const ProcessData& data)
	{
		const ProcessContext* now = data.processContext;
		const bool runs = data.processMode == kOffline && now != nullptr
			&& (now->state & ProcessContext::kPlaying) != 0;
		// Some mixdowns begin a little before the song, others right at its start.
		if (runs && (!fMixdown || now->projectTimeSamples != fNext
				|| now->projectTimeSamples == 0)) {
			Restart();
			fSound->Align(now->projectTimeSamples);
		}
		fMixdown = runs;
		if (runs)
			fNext = now->projectTimeSamples + data.numSamples;
	}

	void Add(const Event& event)
	{
		if (fEvents.size() < kMostEvents)
			fEvents.push_back(event);
	}

	void TakeChanges(IParameterChanges* changes)
	{
		const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
		for (int32 i = 0; i < count; i++) {
			IParamValueQueue* queue = changes->getParameterData(i);
			const int32 points = queue != nullptr ? queue->getPointCount() : 0;
			if (points < 1)
				continue;
			const ParamID id = queue->getParameterId();
			int32 offset;
			ParamValue value;
			if (id < (ParamID)kSettingCount) {
				if (queue->getPoint(points - 1, offset, value) != kResultTrue)
					continue;
				fValues[id] = std::clamp(value, 0.0, 1.0);
				fSound->Set(id, Plain(id, fValues[id]));
			} else if (id >= kMidiFirst && id < kMidiEnd) {
				for (int32 k = 0; k < points; k++)
					if (queue->getPoint(k, offset, value) == kResultTrue)
						AddMidi(id, offset, std::clamp(value, 0.0, 1.0));
			}
		}
	}

	void AddMidi(ParamID id, int offset, double value)
	{
		static const Event::Kind kKinds[] = { Event::kWheel, Event::kBreath,
			Event::kFoot, Event::kPortaTime, Event::kPortaSwitch, Event::kPedal,
			Event::kTouch, Event::kSoundOff, Event::kReset, Event::kNotesOff };
		if (id >= kMidiBend)
			Add({ Event::kBend, offset, (int)(id - kMidiBend),
				(int)std::lround(value * 16383), 0 });
		else
			Add({ kKinds[id - kMidiFirst], offset, 0, (int)std::lround(value * 127),
				0 });
	}

	void TakeNotes(IEventList* events)
	{
		const int32 count = events != nullptr ? events->getEventCount() : 0;
		for (int32 i = 0; i < count; i++) {
			Steinberg::Vst::Event event;
			if (events->getEvent(i, event) != kResultOk)
				continue;
			if (event.type == Steinberg::Vst::Event::kNoteOnEvent)
				Add({ Event::kNoteOn, event.sampleOffset, event.noteOn.channel & 15,
					event.noteOn.pitch & 127,
					(int)std::lround(std::clamp(event.noteOn.velocity, 0.f, 1.f) * 127) });
			else if (event.type == Steinberg::Vst::Event::kNoteOffEvent)
				Add({ Event::kNoteOff, event.sampleOffset, event.noteOff.channel & 15,
					event.noteOff.pitch & 127, 0 });
		}
	}

	std::atomic<double>		fValues[kSettingCount];
	std::atomic<bool>		fStale{true};		// fValues came from a song
	std::shared_ptr<Synth>	fSound = std::make_shared<Synth>();
	std::vector<Event>		fEvents;
	bool					fMixdown = false;
	int64					fNext = 0;	// where the mixdown goes on, in samples
};

BEGIN_FACTORY_DEF("Digital Suburban", "https://asb2m10.github.io/dexed", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "Dexed", Vst::kDistributable, "Instrument|Synth",
	DEXED_PORT_VERSION, kVstVersionString, DexedProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, "Dexed Controller", 0, "",
	DEXED_PORT_VERSION, kVstVersionString, DexedController::Create)

END_FACTORY
