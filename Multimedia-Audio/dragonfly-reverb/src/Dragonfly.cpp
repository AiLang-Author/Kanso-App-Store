// Dragonfly Reverb as a VST3 for Kanso: the two halves a host asks for. Compiled
// once for each of the four, with another Model.h.

#include "Model.h"
#include "Reverb.h"
#include "ReverbView.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kProcessorId(REVERB_PROCESSOR_ID);
static const FUID kControllerId(REVERB_CONTROLLER_ID);

static const int32 kStateVersion = 1;
static const int32 kBlock = 256;

// A state is the version, the number of settings, and each from 0 to 1.
static bool
ReadState(IBStream* state, ParamValue* values)
{
	if (state == nullptr)
		return false;
	IBStreamer stream(state, kLittleEndian);
	int32 version = 0;
	int32 count = 0;
	if (!stream.readInt32(version) || version != kStateVersion
		|| !stream.readInt32(count) || count != paramCount)
		return false;
	double read[paramCount];
	for (double& value : read) {
		if (!stream.readDouble(value) || !(value >= 0 && value <= 1))
			return false;
	}
	std::copy(read, read + paramCount, values);
	return true;
}

class ReverbProcessor : public AudioEffect {
public:
	ReverbProcessor()
	{
		setControllerClass(kControllerId);
		for (int i = 0; i < paramCount; i++)
			fValues[i] = Normalized(i, NormalValues()[i]);
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new ReverbProcessor);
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

	// The low notes of the hall fade up to 2.5 times slower than Decay says.
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE
	{
		double seconds = 1;
		if (kDecay >= 0)
			seconds += 2.5 * Plain(kDecay, fValues[kDecay]);
		return (uint32)(seconds * processSetup.sampleRate);
	}

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active) {
			float now[paramCount];
			Now(now);
			fReverb.Init(processSetup.sampleRate, now);
		}
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		TakeChanges(data.inputParameterChanges);
		if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
			return kResultOk;
		const int ins = data.inputs[0].numChannels;
		const int outs = data.outputs[0].numChannels;
		float** in = data.inputs[0].channelBuffers32;
		float** out = data.outputs[0].channelBuffers32;
		if (ins < 1 || outs < 1 || in == nullptr || out == nullptr)
			return kResultOk;

		float now[paramCount];
		Now(now);
		if (outs >= 2) {
			const float* from[2] = { in[0], in[ins > 1 ? 1 : 0] };
			fReverb.Process(from, out, data.numSamples, now);
		} else {
			float left[kBlock];
			float right[kBlock];
			for (int32 at = 0; at < data.numSamples; at += kBlock) {
				const int32 count = std::min(data.numSamples - at, kBlock);
				const float* from[2] = { in[0] + at, in[ins > 1 ? 1 : 0] + at };
				float* to[2] = { left, right };
				fReverb.Process(from, to, count, now);
				for (int32 i = 0; i < count; i++)
					out[0][at + i] = (left[i] + right[i]) / 2;
			}
		}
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
		bool good = stream.writeInt32(kStateVersion)
			&& stream.writeInt32(paramCount);
		for (int i = 0; i < paramCount && good; i++)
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
			if (id < paramCount && queue->getPoint(queue->getPointCount() - 1,
					offset, value) == kResultTrue)
				fValues[id] = std::clamp(value, 0.0, 1.0);
		}
	}

	void Now(float* values) const
	{
		for (int i = 0; i < paramCount; i++)
			values[i] = Plain(i, fValues[i]);
	}

	ParamValue	fValues[paramCount];
	Reverb		fReverb;
};

class ReverbController : public EditController {
public:
	static FUnknown* Create(void*)
	{
		return static_cast<IEditController*>(new ReverbController);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = EditController::initialize(context);
		if (result != kResultOk)
			return result;
		for (int i = 0; i < paramCount; i++) {
			const Param& param = PARAMS[i];
			String128 name;
			String128 unit;
			UString(name, 128).fromAscii(param.name);
			UString(unit, 128).fromAscii(param.unit);
			if (ChoiceCount(i) > 0) {
				StringListParameter* list = new StringListParameter(name, i);
				for (int k = 0; k < ChoiceCount(i); k++) {
					String128 choice;
					UString(choice, 128).fromAscii(ChoiceName(i, k));
					list->appendString(choice);
				}
				const ParamValue normal = Normalized(i, NormalValues()[i]);
				list->getInfo().defaultNormalizedValue = normal;
				list->setNormalized(normal);
				parameters.addParameter(list);
				continue;
			}
			RangeParameter* knob = new RangeParameter(name, i, unit,
				param.range_min, param.range_max, NormalValues()[i]);
			const float range = param.range_max - param.range_min;
			knob->setPrecision(range > 200 ? 0 : range > 20 ? 1 : 2);
			parameters.addParameter(knob);
		}
		return kResultOk;
	}

	tresult PLUGIN_API setComponentState(IBStream* state) SMTG_OVERRIDE
	{
		ParamValue values[paramCount];
		if (!ReadState(state, values))
			return kResultFalse;
		for (int i = 0; i < paramCount; i++)
			setParamNormalized(i, values[i]);
		fPreset = MatchingPreset(this);
		return kResultOk;
	}

	// Only the preset the settings started from, for the list in the window.
	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		if (state == nullptr)
			return kInvalidArgument;
		IBStreamer stream(state, kLittleEndian);
		int32 preset = 0;
		if (!stream.readInt32(preset) || preset < -1 || preset >= kPresetCount)
			return kResultFalse;
		fPreset = preset;
		return kResultOk;
	}

	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
	{
		if (state == nullptr)
			return kInvalidArgument;
		IBStreamer stream(state, kLittleEndian);
		return stream.writeInt32(fPreset) ? kResultOk : kResultFalse;
	}

	IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE
	{
		if (name != nullptr && std::strcmp(name, ViewType::kEditor) == 0)
			return new ReverbView(this, &fPreset);
		return nullptr;
	}

private:
	int	fPreset = kFirstPreset;
};

BEGIN_FACTORY_DEF("Dragonfly", "https://github.com/michaelwillis/dragonfly-reverb",
	"")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, DISTRHO_PLUGIN_NAME, Vst::kDistributable, "Fx|Reverb",
	DRAGONFLY_VERSION, kVstVersionString, ReverbProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, DISTRHO_PLUGIN_NAME " Controller", 0, "",
	DRAGONFLY_VERSION, kVstVersionString, ReverbController::Create)

END_FACTORY
