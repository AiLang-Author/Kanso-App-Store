#include "Plugin.h"

#include "PanelView.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <rnnoise.h>

#include <Looper.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <xmmintrin.h>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kPluginId(0x5be1d07a, 0x93c84f26, 0xb4176ad9, 0x20ef8c53);

static const int32 kStateVersion = 1;

// RNNoise is almost never fully sure, so all would be silent above this. The limit is that
// of the original.
static const double kMostThreshold = 0.99;

static thread_local float tHeard = -1;

extern "C" float
WatchedProcessFrame(DenoiseState* state, float* out, const float* in)
{
	const float voice = rnnoise_process_frame(state, out, in);
	tHeard = std::max(tHeard, voice);
	return voice;
}

static uint32_t
Blocks(int least, int most, double value)
{
	return least + (uint32_t)lround((most - least) * value);
}

// "Open early" changes the latency. The sound notices that first, but only another thread may
// tell the host.
class LatencyTeller : public BLooper {
public:
	explicit LatencyTeller(SuppressPlugin* plugin)
		:
		BLooper("latency teller"),
		fPlugin(plugin)
	{
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what == kMsgLatency)
			fPlugin->TellLatency();
		else
			BLooper::MessageReceived(message);
	}

	static const uint32 kMsgLatency = 'late';

private:
	SuppressPlugin* fPlugin;
};

SuppressPlugin::SuppressPlugin()
{
	for (int i = 0; i < kSettingCount; i++)
		fNow[i] = kNormal[i];
}

FUnknown*
SuppressPlugin::Create(void*)
{
	return static_cast<IAudioProcessor*>(new SuppressPlugin);
}

tresult PLUGIN_API
SuppressPlugin::initialize(FUnknown* context)
{
	tresult result = SingleComponentEffect::initialize(context);
	if (result != kResultOk)
		return result;
	addAudioInput(STR16("Input"), SpeakerArr::kStereo);
	addAudioOutput(STR16("Output"), SpeakerArr::kStereo);

	struct { const TChar* name; ParamID id; const TChar* unit; double from, to; int32 steps; }
	ranges[] = {
		{ STR16("Threshold"), kThreshold, STR16("%"), 0, 100, 0 },
		{ STR16("Hold"), kHold, STR16("ms"), kLeastHold * 10, kMostHold * 10,
			kMostHold - kLeastHold },
		{ STR16("Early"), kEarly, STR16("ms"), 0, kMostEarly * 10, kMostEarly },
		{ STR16("Mix"), kMix, STR16("%"), 0, 100, 0 }
	};
	for (const auto& range : ranges) {
		RangeParameter* made = new RangeParameter(range.name, range.id, range.unit,
			range.from, range.to, range.from + kNormal[range.id] * (range.to - range.from),
			range.steps);
		made->setPrecision(0);
		parameters.addParameter(made);
	}
	parameters.addParameter(STR16("Bypass"), nullptr, 1, 0,
		ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypass);
	fTeller = new LatencyTeller(this);
	fTeller->Run();
	return kResultOk;
}

tresult PLUGIN_API
SuppressPlugin::terminate()
{
	if (fTeller != nullptr && fTeller->Lock())
		fTeller->Quit();
	fTeller = nullptr;
	return SingleComponentEffect::terminate();
}

void
SuppressPlugin::TellLatency()
{
	if (componentHandler != nullptr)
		componentHandler->restartComponent(kLatencyChanged);
}

tresult PLUGIN_API
SuppressPlugin::setBusArrangements(SpeakerArrangement* in, int32 ins,
	SpeakerArrangement* out, int32 outs)
{
	// One channel may go in and come out as two.
	if (ins != 1 || outs != 1
		|| (in[0] != SpeakerArr::kMono && in[0] != SpeakerArr::kStereo)
		|| (out[0] != SpeakerArr::kMono && out[0] != SpeakerArr::kStereo)
		|| (in[0] == SpeakerArr::kStereo && out[0] == SpeakerArr::kMono))
		return kResultFalse;
	fChannels = in[0] == SpeakerArr::kMono ? 1 : 2;
	return SingleComponentEffect::setBusArrangements(in, ins, out, outs);
}

tresult PLUGIN_API
SuppressPlugin::canProcessSampleSize(int32 size)
{
	return size == kSample32 ? kResultTrue : kResultFalse;
}

bool
SuppressPlugin::RateFits() const
{
	return processSetup.sampleRate == RnNoiseCommonPlugin::k_denoiseSampleRate;
}

uint32 PLUGIN_API
SuppressPlugin::getLatencySamples()
{
	return RateFits() ? RnNoiseCommonPlugin::getLatencySamples(
		Blocks(0, kMostEarly, fNow[kEarly])) : 0;
}

uint32 PLUGIN_API
SuppressPlugin::getProcessContextRequirements()
{
	return kNeedTransportState;
}

tresult PLUGIN_API
SuppressPlugin::setActive(TBool active)
{
	if (active) {
		fEngine = std::make_unique<RnNoiseCommonPlugin>(fChannels);
		fEngine->init();
		fMixdown = false;
		fOpen = false;
		fSinceVoice = INT32_MAX;
	} else
		fEngine.reset();
	return SingleComponentEffect::setActive(active);
}

tresult PLUGIN_API
SuppressPlugin::process(ProcessData& data)
{
	const uint32 latency = getLatencySamples();
	TakeChanges(data.inputParameterChanges);
	if (getLatencySamples() != latency && fTeller != nullptr)
		fTeller->PostMessage(LatencyTeller::kMsgLatency);
	if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
		return kResultOk;
	float** in = data.inputs[0].channelBuffers32;
	float** out = data.outputs[0].channelBuffers32;
	const int outs = std::min<int>(data.outputs[0].numChannels, 2);
	if (in == nullptr || out == nullptr || !fEngine
		|| data.inputs[0].numChannels < fChannels || outs < fChannels)
		return kResultOk;
	data.outputs[0].silenceFlags = 0;

	if (!RateFits()) {
		for (int ch = 0; ch < fChannels; ch++)
			std::memmove(out[ch], in[ch], sizeof(float) * data.numSamples);
	} else {
		// Numbers too small to hear cost the processor a lot of time.
		const unsigned int before = _mm_getcsr();
		_mm_setcsr(before | 0x8040);
		StartMixdown(data);
		tHeard = -1;
		// Bypassed, the sound is as late as otherwise and the engine goes on listening.
		fEngine->process(in, out, data.numSamples,
			(float)std::min(fNow[kThreshold].load(), kMostThreshold),
			Blocks(kLeastHold, kMostHold, fNow[kHold]), Blocks(0, kMostEarly, fNow[kEarly]),
			fNow[kBypass] >= 0.5 ? 1 : (float)(1 - fNow[kMix]));
		Watch(tHeard, data.numSamples);
		_mm_setcsr(before);
	}
	for (int ch = fChannels; ch < outs; ch++)
		std::memcpy(out[ch], out[0], sizeof(float) * data.numSamples);
	return kResultOk;
}

// A host does not stop the plug-in between playing and a mixdown. The same song must
// sound the same each time, so the network forgets what it heard before.
void
SuppressPlugin::StartMixdown(const ProcessData& data)
{
	const ProcessContext* now = data.processContext;
	const bool runs = data.processMode == kOffline && now != nullptr
		&& (now->state & ProcessContext::kPlaying) != 0;
	// Some mixdowns begin a little before the song, others right at its start.
	if (runs && (!fMixdown || now->projectTimeSamples != fNext
			|| now->projectTimeSamples == 0))
		fEngine->reset();
	fMixdown = runs;
	if (runs)
		fNext = now->projectTimeSamples + data.numSamples;
}

// For the window: the rule by which the engine opens and closes.
void
SuppressPlugin::Watch(float voice, int frames)
{
	if (voice < 0)
		return;
	if (voice >= std::min(fNow[kThreshold].load(), kMostThreshold))
		fSinceVoice = 0;
	else
		fSinceVoice = std::min<int64>(fSinceVoice + frames, INT32_MAX);
	fOpen = fSinceVoice <= (int64)Blocks(kLeastHold, kMostHold, fNow[kHold])
		* (int64)RnNoiseCommonPlugin::k_denoiseBlockSize;
	fVoice = std::max(voice, fVoice.load());
}

void
SuppressPlugin::TakeChanges(IParameterChanges* changes)
{
	const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
	for (int32 i = 0; i < count; i++) {
		IParamValueQueue* queue = changes->getParameterData(i);
		if (queue == nullptr || queue->getPointCount() < 1)
			continue;
		const ParamID id = queue->getParameterId();
		int32 at;
		ParamValue value;
		if (id < kSettingCount && queue->getPoint(queue->getPointCount() - 1, at, value)
				== kResultTrue)
			fNow[id] = std::clamp(value, 0.0, 1.0);
	}
}

tresult PLUGIN_API
SuppressPlugin::setState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	int32 version = 0;
	double read[kSettingCount];
	if (!stream.readInt32(version) || version != kStateVersion)
		return kResultFalse;
	for (double& value : read)
		if (!stream.readDouble(value) || !(value >= 0 && value <= 1))
			return kResultFalse;
	for (int i = 0; i < kSettingCount; i++) {
		fNow[i] = read[i];
		setParamNormalized(i, read[i]);
	}
	return kResultOk;
}

tresult PLUGIN_API
SuppressPlugin::getState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	bool good = stream.writeInt32(kStateVersion);
	for (int i = 0; i < kSettingCount && good; i++)
		good = stream.writeDouble(getParamNormalized(i));
	return good ? kResultOk : kResultFalse;
}

IPlugView* PLUGIN_API
SuppressPlugin::createView(FIDString name)
{
	if (name == nullptr || std::strcmp(name, ViewType::kEditor) != 0)
		return nullptr;
	return new PanelView(this);
}

BEGIN_FACTORY_DEF("werman", "https://github.com/werman/noise-suppression-for-voice", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kPluginId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "Voice Noise Suppression", 0, "Fx|Restoration",
	SUPPRESS_VERSION, kVstVersionString, SuppressPlugin::Create)

END_FACTORY
