// CHOW Tape as a VST3 for Kanso: the half that makes the sound, and the list of both.

#include "Controller.h"
#include "State.h"
#include "Tape.h"

#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kProcessorId(0x997f57ce, 0x605c43c7, 0xa61a9d11, 0xf1af65ea);
static const FUID kControllerId(0xdad7e64f, 0x643c4b20, 0xbc544928, 0xf6146c3a);

class TapeProcessor : public AudioEffect {
public:
	TapeProcessor()
	{
		setControllerClass(kControllerId);
		for (int i = 0; i < kSettingCount; i++)
			Put(i, Normalized(i, kSettings[i].normal));
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new TapeProcessor);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::initialize(context);
		if (result != kResultOk)
			return result;
		addAudioInput(STR16("Input"), SpeakerArr::kStereo);
		addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
		return kResultOk;
	}

	tresult PLUGIN_API connect(IConnectionPoint* other) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::connect(other);
		if (result != kResultOk)
			return result;
		if (IPtr<IMessage> message = owned(allocateMessage())) {
			message->setMessageID(kShowMessage);
			message->getAttributes()->setInt(kShowNumber, Publish(fShow));
			sendMessage(message);
		}
		return kResultOk;
	}

	tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 ins,
		SpeakerArrangement* out, int32 outs) SMTG_OVERRIDE
	{
		if (ins != 1 || outs != 1)
			return kResultFalse;
		bool mono = in[0] == SpeakerArr::kMono;
		if (!mono && in[0] != SpeakerArr::kStereo)
			return kResultFalse;
		if (out[0] != SpeakerArr::kStereo && !(mono && out[0] == SpeakerArr::kMono))
			return kResultFalse;
		return AudioEffect::setBusArrangements(in, ins, out, outs);
	}

	tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE
	{
		return size == kSample32 ? kResultTrue : kResultFalse;
	}

	uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE
	{
		return tape::Tape::Latency(processSetup.sampleRate, fPlain);
	}

	// The low notes in the filters.
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE
	{
		return (uint32)(0.5 * processSetup.sampleRate);
	}

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active) {
			SpeakerArrangement out = SpeakerArr::kStereo;
			getBusArrangement(kOutput, 0, out);
			fStereo = out != SpeakerArr::kMono;
			Restart(processSetup.processMode == kOffline);
			fShow->latency = getLatencySamples();
		}
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		if (TakeChanges(data.inputParameterChanges))
			fShow->latency = getLatencySamples();
		if (const ProcessContext* now = data.processContext) {
			if ((now->state & ProcessContext::kTempoValid) != 0)
				fShow->tempo = (float)now->tempo;
			if ((now->state & ProcessContext::kTimeSigValid) != 0
				&& now->timeSigDenominator > 0)
				fShow->beats = 4.0f * now->timeSigNumerator
					/ now->timeSigDenominator;
		}
		StartMixdown(data);
		if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
			return kResultOk;
		const int ins = data.inputs[0].numChannels;
		const int outs = data.outputs[0].numChannels;
		float** in = data.inputs[0].channelBuffers32;
		float** out = data.outputs[0].channelBuffers32;
		if (ins < 1 || outs < (fStereo ? 2 : 1) || in == nullptr || out == nullptr)
			return kResultOk;

		const float* from[2] = { in[0], in[ins > 1 ? 1 : 0] };
		fTape.SetOffline(data.processMode == kOffline);
		fTape.Process(from, out, data.numSamples, fPlain);
		data.outputs[0].silenceFlags = 0;
		return kResultOk;
	}

	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		ParamValue values[kSettingCount];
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
	void Restart(bool offline)
	{
		fTape.Init(processSetup.sampleRate, fStereo, offline, fPlain, fShow.get());
	}

	// A host does not stop the plug-in between playing and a mixdown. Without a fresh
	// start wow and flutter would be somewhere else in each mixdown of a song.
	void StartMixdown(const ProcessData& data)
	{
		const ProcessContext* now = data.processContext;
		const bool runs = data.processMode == kOffline && now != nullptr
			&& (now->state & ProcessContext::kPlaying) != 0;
		if (runs && (!fMixdown || now->projectTimeSamples != fNext))
			Restart(true);
		fMixdown = runs;
		if (runs)
			fNext = now->projectTimeSamples + data.numSamples;
	}

	void Put(int id, double value)
	{
		fValues[id] = std::clamp(value, 0.0, 1.0);
		fPlain[id] = Plain(id, fValues[id]);
	}

	bool TakeChanges(IParameterChanges* changes)
	{
		const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
		bool some = false;
		for (int32 i = 0; i < count; i++) {
			IParamValueQueue* queue = changes->getParameterData(i);
			if (queue == nullptr || queue->getPointCount() < 1)
				continue;
			const ParamID id = queue->getParameterId();
			int32 offset;
			ParamValue value;
			if (id < kSettingCount && queue->getPoint(queue->getPointCount() - 1,
					offset, value) == kResultTrue) {
				Put(id, value);
				some = true;
			}
		}
		return some;
	}

	ParamValue				fValues[kSettingCount];
	float					fPlain[kSettingCount];
	bool					fStereo = true;
	std::shared_ptr<Show>	fShow = std::make_shared<Show>();
	tape::Tape				fTape;
	bool					fMixdown = false;
	int64					fNext = 0;		// where the mixdown goes on, in samples
};

BEGIN_FACTORY_DEF("chowdsp", "https://github.com/jatinchowdhury18/AnalogTapeModel", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "CHOW Tape Model", Vst::kDistributable, "Fx|Distortion",
	CHOW_TAPE_VERSION, kVstVersionString, TapeProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, "CHOW Tape Model Controller", 0, "",
	CHOW_TAPE_VERSION, kVstVersionString, TapeController::Create)

END_FACTORY
