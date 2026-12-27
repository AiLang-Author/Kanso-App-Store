// ChowCentaur as a VST3 for Kanso: the two halves a host asks for.

#include "CentaurDsp.h"
#include "CentaurView.h"
#include "Ids.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <cstring>
#include <xmmintrin.h>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const int32 kStateVersion = 1;

static bool
ReadState(IBStream* state, ParamValue* values)
{
	if (state == nullptr)
		return false;
	IBStreamer stream(state, kLittleEndian);
	int32 version = 0;
	if (!stream.readInt32(version) || version != kStateVersion)
		return false;
	double read[kSettingCount];
	for (int i = 0; i < kSettingCount; i++) {
		if (!stream.readDouble(read[i]) || !(read[i] >= 0 && read[i] <= 1))
			return false;
	}
	std::copy(read, read + kSettingCount, values);
	return true;
}

class CentaurProcessor : public AudioEffect {
public:
	CentaurProcessor()
	{
		setControllerClass(kControllerId);
		std::copy(kNormal, kNormal + kSettingCount, fValues);
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new CentaurProcessor);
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

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active)
			fPedal.Init(processSetup.sampleRate, Now());
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		TakeChanges(data.inputParameterChanges);
		if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
			return kResultOk;
		int ins = data.inputs[0].numChannels;
		int outs = std::min<int>(data.outputs[0].numChannels, 2);
		float** in = data.inputs[0].channelBuffers32;
		float** out = data.outputs[0].channelBuffers32;
		if (ins < 1 || outs < 1 || in == nullptr || out == nullptr)
			return kResultOk;

		// Numbers too small to hear cost the processor a lot of time.
		unsigned int before = _mm_getcsr();
		_mm_setcsr(before | 0x8040);
		int channels = std::min(ins, outs);
		fPedal.Process(in, out, channels, data.numSamples, Now());
		for (int ch = channels; ch < outs; ch++)
			std::memcpy(out[ch], out[0], sizeof(float) * data.numSamples);
		_mm_setcsr(before);
		data.outputs[0].silenceFlags = 0;
		return kResultOk;
	}

	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		return ReadState(state, fValues) ? kResultOk : kResultFalse;
	}

	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
	{
		if (state == nullptr)
			return kInvalidArgument;
		IBStreamer stream(state, kLittleEndian);
		bool good = stream.writeInt32(kStateVersion);
		for (int i = 0; i < kSettingCount && good; i++)
			good = stream.writeDouble(fValues[i]);
		return good ? kResultOk : kResultFalse;
	}

private:
	void TakeChanges(IParameterChanges* changes)
	{
		int32 count = changes != nullptr ? changes->getParameterCount() : 0;
		for (int32 i = 0; i < count; i++) {
			IParamValueQueue* queue = changes->getParameterData(i);
			if (queue == nullptr || queue->getPointCount() < 1)
				continue;
			ParamID id = queue->getParameterId();
			int32 offset;
			ParamValue value;
			if (id < kSettingCount && queue->getPoint(queue->getPointCount() - 1,
					offset, value) == kResultTrue)
				fValues[id] = std::clamp(value, 0.0, 1.0);
		}
	}

	centaur::Settings Now() const
	{
		centaur::Settings now;
		now.gain = fValues[kGain];
		now.treble = fValues[kTreble];
		now.level = fValues[kLevel];
		now.neural = fValues[kNeural] >= 0.5;
		now.bypass = fValues[kBypass] >= 0.5;
		now.mono = fValues[kMono] >= 0.5;
		return now;
	}

	ParamValue		fValues[kSettingCount];
	centaur::Pedal	fPedal;
};

class CentaurController : public EditController {
public:
	static FUnknown* Create(void*)
	{
		return static_cast<IEditController*>(new CentaurController);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = EditController::initialize(context);
		if (result != kResultOk)
			return result;
		AddKnob(STR16("Gain"), kGain);
		AddKnob(STR16("Treble"), kTreble);
		AddKnob(STR16("Level"), kLevel);
		StringListParameter* mode = new StringListParameter(STR16("Mode"),
			kNeural);
		mode->appendString(STR16("Traditional"));
		mode->appendString(STR16("Neural"));
		parameters.addParameter(mode);
		parameters.addParameter(STR16("Bypass"), nullptr, 1, 0,
			ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypass);
		parameters.addParameter(STR16("Mono"), nullptr, 1, 0,
			ParameterInfo::kCanAutomate, kMono);
		return kResultOk;
	}

	tresult PLUGIN_API setComponentState(IBStream* state) SMTG_OVERRIDE
	{
		ParamValue values[kSettingCount];
		if (!ReadState(state, values))
			return kResultFalse;
		for (int i = 0; i < kSettingCount; i++)
			setParamNormalized(i, values[i]);
		return kResultOk;
	}

	IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE
	{
		if (name != nullptr && std::strcmp(name, ViewType::kEditor) == 0)
			return new CentaurView(this);
		return nullptr;
	}

private:
	// From 0 to 10, as on the pedal.
	void AddKnob(const TChar* name, ParamID id)
	{
		RangeParameter* knob = new RangeParameter(name, id, nullptr, 0, 10,
			10 * kNormal[id]);
		knob->setPrecision(1);
		parameters.addParameter(knob);
	}
};

BEGIN_FACTORY_DEF("chowdsp", "https://github.com/jatinchowdhury18/KlonCentaur", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "ChowCentaur", Vst::kDistributable, "Fx|Distortion",
	CENTAUR_VERSION, kVstVersionString, CentaurProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, "ChowCentaur Controller", 0, "",
	CENTAUR_VERSION, kVstVersionString, CentaurController::Create)

END_FACTORY
