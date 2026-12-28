// ZL Equalizer as a VST3 for Kanso: the half that makes the sound, and the list of both.

#include "Controller.h"
#include "State.h"

#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kProcessorId(0x835e2b7f, 0x24ca5ea6, 0xcd8329b2, 0xe643c0dd);
static const FUID kControllerId(0x3caa39c2, 0x22fd0c05, 0x824266ff, 0x1c60ae71);

class EqProcessor : public AudioEffect {
public:
	EqProcessor()
		: fValues(kSettingCount)
	{
		setControllerClass(kControllerId);
		for (int i = 0; i < kSettingCount; i++)
			Put(i, Normalized(i, About(i).normal));
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new EqProcessor);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::initialize(context);
		if (result != kResultOk)
			return result;
		addAudioInput(STR16("Input"), SpeakerArr::kStereo);
		addAudioInput(STR16("Side-chain"), SpeakerArr::kStereo, kAux, 0);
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
		if (ins < 1 || ins > 2 || outs != 1 || in[0] != out[0])
			return kResultFalse;
		for (int32 i = 0; i < ins; i++)
			if (in[i] != SpeakerArr::kMono && in[i] != SpeakerArr::kStereo
				&& !(i == 1 && in[i] == SpeakerArr::kEmpty))
				return kResultFalse;
		return AudioEffect::setBusArrangements(in, ins, out, outs);
	}

	tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE
	{
		return size == kSample32 ? kResultTrue : kResultFalse;
	}

	uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE { return fSound->Latency(); }

	// The low notes in the filters.
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE
	{
		return (uint32)(0.5 * processSetup.sampleRate);
	}

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active)
			Restart();
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		TakeChanges(data.inputParameterChanges);
		if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
			return kResultOk;
		StartMixdown(data);
		const AudioBusBuffers& in = data.inputs[0];
		AudioBusBuffers& out = data.outputs[0];
		if (in.numChannels < 1 || out.numChannels < 1 || in.channelBuffers32 == nullptr
			|| out.channelBuffers32 == nullptr)
			return kResultOk;
		float** side = nullptr;
		int sides = 0;
		if (data.numInputs > 1 && data.inputs[1].channelBuffers32 != nullptr) {
			side = data.inputs[1].channelBuffers32;
			sides = data.inputs[1].numChannels;
			for (int i = 0; i < sides; i++)
				if (side[i] == nullptr)
					sides = 0;
		}
		fSound->Process(in.channelBuffers32, in.numChannels, side, sides,
			out.channelBuffers32, out.numChannels, data.numSamples);
		out.silenceFlags = 0;
		return kResultOk;
	}

	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		std::vector<double> values;
		if (!ReadState(state, values))
			return kResultFalse;
		for (int i = 0; i < kSettingCount; i++)
			Put(i, values[i]);
		return kResultOk;
	}

	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
	{
		if (state == nullptr)
			return kInvalidArgument;
		IBStreamer stream(state, kLittleEndian);
		bool good = stream.writeInt32(kStateVersion)
			&& stream.writeInt32(kSettingCount);
		for (int i = 0; i < kSettingCount && good; i++)
			good = stream.writeDouble(fValues[i]);
		return good ? kResultOk : kResultFalse;
	}

private:
	void Restart()
	{
		fSound->Init(processSetup.sampleRate, processSetup.maxSamplesPerBlock);
	}

	// A host does not stop the plug-in between playing and a mixdown. Without a fresh
	// start the dynamic bands would be somewhere else in each mixdown of a song.
	void StartMixdown(const ProcessData& data)
	{
		const ProcessContext* now = data.processContext;
		const bool runs = data.processMode == kOffline && now != nullptr
			&& (now->state & ProcessContext::kPlaying) != 0;
		if (runs && (!fMixdown || now->projectTimeSamples != fNext))
			Restart();
		fMixdown = runs;
		if (runs)
			fNext = now->projectTimeSamples + data.numSamples;
	}

	void Put(int id, double value)
	{
		fValues[id] = std::clamp(value, 0.0, 1.0);
		fSound->Set(id, Plain(id, fValues[id]));
	}

	void TakeChanges(IParameterChanges* changes)
	{
		const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
		for (int32 i = 0; i < count; i++) {
			IParamValueQueue* queue = changes->getParameterData(i);
			if (queue == nullptr || queue->getPointCount() < 1)
				continue;
			const ParamID id = queue->getParameterId();
			int32 offset;
			ParamValue value;
			if (id < (ParamID)kSettingCount && queue->getPoint(
					queue->getPointCount() - 1, offset, value) == kResultTrue)
				Put(id, value);
		}
	}

	std::vector<double>			fValues;
	std::shared_ptr<Equalizer>	fSound = std::make_shared<Equalizer>();
	bool						fMixdown = false;
	int64						fNext = 0;	// where the mixdown goes on, in samples
};

BEGIN_FACTORY_DEF("ZL", "https://github.com/ZL-Audio/ZLEqualizer", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "ZL Equalizer", Vst::kDistributable, "Fx|EQ",
	ZL_EQUALIZER_VERSION, kVstVersionString, EqProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, "ZL Equalizer Controller", 0, "",
	ZL_EQUALIZER_VERSION, kVstVersionString, EqController::Create)

END_FACTORY
