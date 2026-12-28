#include "Plugin.h"

#ifndef NAM_NO_WINDOW
#include "AmpView.h"
#endif

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kPluginId(0x8f21c6d4, 0x5ab94e07, 0x92e3d17f, 0x4b60a8ce);

// The state is written as the original does it.
static const char* const kStateHeader = "###NeuralAmpModeler###";
static const char* const kStateVersion = "0.8.2";
static const int32 kMostText = 8192;

static const int kFrames = 2048;		// what is worked on at once
static const size_t kMostLate = 1 << 14;	// more than any latency of the rig

NamPlugin::NamPlugin()
{
	for (int ch = 0; ch < 2; ch++) {
		fIn[ch].resize(kFrames);
		fOut[ch].resize(kFrames);
		fLate[ch].resize(kMostLate);
	}
}

FUnknown*
NamPlugin::Create(void*)
{
	return static_cast<IAudioProcessor*>(new NamPlugin);
}

tresult PLUGIN_API
NamPlugin::initialize(FUnknown* context)
{
	tresult result = SingleComponentEffect::initialize(context);
	if (result != kResultOk)
		return result;
	addAudioInput(STR16("Input"), SpeakerArr::kStereo);
	addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
	for (int i = 0; i < kSettingCount; i++) {
		const Setting& setting = kSettings[i];
		String128 name, unit;
		UString(name, 128).fromAscii(setting.name);
		UString(unit, 128).fromAscii(setting.unit);
		Parameter* made;
		if (i == kOutputMode) {
			StringListParameter* list = new StringListParameter(name, i);
			list->appendString(STR16("Raw"));
			list->appendString(STR16("Normalized"));
			list->appendString(STR16("Calibrated"));
			list->getInfo().defaultNormalizedValue = PartOf(i, setting.normal);
			list->setNormalized(PartOf(i, setting.normal));
			made = list;
		} else {
			made = new RangeParameter(name, i, unit, setting.least, setting.most,
				setting.normal, setting.steps);
			made->setPrecision(setting.steps > 0 ? 0 : i == kSlim ? 2 : 1);
		}
		parameters.addParameter(made);
	}
	parameters.addParameter(STR16("Bypass"), nullptr, 1, 0,
		ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypass);
	fWorker = std::thread(&NamPlugin::Work, this);
	return kResultOk;
}

tresult PLUGIN_API
NamPlugin::terminate()
{
	if (fWorker.joinable()) {
		{
			std::lock_guard<std::mutex> lock(fWorkLock);
			fQuit = true;
		}
		fWake.notify_one();
		fWorker.join();
	}
	return SingleComponentEffect::terminate();
}

// Opens files, frees old ones, and tells the host when the latency is another one. The
// sound may not do any of this itself.
void
NamPlugin::Work()
{
	int told = -1;
	int again = 0;
	std::unique_lock<std::mutex> lock(fWorkLock);
	while (!fQuit) {
		fWake.wait_for(lock, std::chrono::milliseconds(100));
		for (int cab = 0; cab < 2; cab++) {
			if (!fAsked[cab] || fQuit)
				continue;
			fAsked[cab] = false;
			const std::string path = fPath[cab];
			lock.unlock();
			const std::string problem = cab ? fRig.LoadCab(path) : fRig.LoadAmp(path);
			if (problem.empty())
				setDirty(true);
			lock.lock();
			if (!problem.empty())
				fProblem = problem;
			// Someone may have asked for the next one already.
			if (!fAsked[cab])
				fOpening[cab] = false;
		}
		lock.unlock();
		fRig.Tidy();
		// Ardour does not listen while it opens a song, so it is told a few times.
		const int latency = fRig.Latency();
		if (latency != told) {
			told = latency;
			again = 5;
		}
		if (again > 0 && componentHandler != nullptr) {
			again--;
			componentHandler->restartComponent(kLatencyChanged);
		}
		lock.lock();
	}
}

void
NamPlugin::Open(bool cab, const std::string& path)
{
	{
		std::lock_guard<std::mutex> lock(fWorkLock);
		fPath[cab] = path;
		fAsked[cab] = true;
		fOpening[cab] = true;
	}
	fWake.notify_one();
}

std::string
NamPlugin::TakeProblem()
{
	std::lock_guard<std::mutex> lock(fWorkLock);
	return std::exchange(fProblem, "");
}

tresult PLUGIN_API
NamPlugin::setBusArrangements(SpeakerArrangement* in, int32 ins, SpeakerArrangement* out,
	int32 outs)
{
	if (ins != 1 || outs != 1
		|| (in[0] != SpeakerArr::kMono && in[0] != SpeakerArr::kStereo)
		|| (out[0] != SpeakerArr::kMono && out[0] != SpeakerArr::kStereo)
		|| (in[0] == SpeakerArr::kStereo && out[0] == SpeakerArr::kMono))
		return kResultFalse;
	return SingleComponentEffect::setBusArrangements(in, ins, out, outs);
}

tresult PLUGIN_API
NamPlugin::canProcessSampleSize(int32 size)
{
	return size == kSample32 || size == kSample64 ? kResultTrue : kResultFalse;
}

uint32 PLUGIN_API
NamPlugin::getLatencySamples()
{
	return fRig.Latency();
}

uint32 PLUGIN_API
NamPlugin::getTailSamples()
{
	return fRig.Tail();
}

uint32 PLUGIN_API
NamPlugin::getProcessContextRequirements()
{
	return kNeedTransportState;
}

tresult PLUGIN_API
NamPlugin::setActive(TBool active)
{
	if (active) {
		fRig.Reset(processSetup.sampleRate);
		for (std::vector<double>& late : fLate)
			std::fill(late.begin(), late.end(), 0);
		fMixdown = false;
	}
	return SingleComponentEffect::setActive(active);
}

tresult PLUGIN_API
NamPlugin::process(ProcessData& data)
{
	TakeChanges(data.inputParameterChanges);
	if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
		return kResultOk;
	const int ins = std::min<int>(data.inputs[0].numChannels, 2);
	const int outs = std::min<int>(data.outputs[0].numChannels, 2);
	if (ins < 1 || outs < 1 || data.inputs[0].channelBuffers32 == nullptr
		|| data.outputs[0].channelBuffers32 == nullptr)
		return kResultOk;
	data.outputs[0].silenceFlags = 0;
	StartMixdown(data);

	const bool wide = data.symbolicSampleSize == kSample64;
	const bool bypass = fBypass;
	double* in[] = { fIn[0].data(), fIn[1].data() };
	double* out[] = { fOut[0].data(), fOut[1].data() };
	for (int done = 0; done < data.numSamples; done += kFrames) {
		const int frames = std::min<int>(data.numSamples - done, kFrames);
		for (int ch = 0; ch < ins; ch++) {
			if (wide)
				std::copy_n(data.inputs[0].channelBuffers64[ch] + done, frames, in[ch]);
			else
				std::copy_n(data.inputs[0].channelBuffers32[ch] + done, frames, in[ch]);
		}
		fRig.Process(in, ins, out, outs, frames);
		Delay(in, ins, frames);
		for (int ch = 0; ch < outs; ch++) {
			const double* from = bypass ? in[std::min(ch, ins - 1)] : out[ch];
			if (wide)
				std::copy_n(from, frames, data.outputs[0].channelBuffers64[ch] + done);
			else
				std::copy_n(from, frames, data.outputs[0].channelBuffers32[ch] + done);
		}
	}
	return kResultOk;
}

// The plain sound comes as late as the amp does.
void
NamPlugin::Delay(double* const* sound, int channels, int frames)
{
	const size_t latency = std::min<size_t>(fRig.Latency(), kMostLate - 1);
	for (int ch = 0; ch < channels; ch++) {
		for (int i = 0; i < frames; i++) {
			const size_t at = (fLateAt + i) % kMostLate;
			fLate[ch][at] = sound[ch][i];
			sound[ch][i] = fLate[ch][(at + kMostLate - latency) % kMostLate];
		}
	}
	fLateAt = (fLateAt + frames) % kMostLate;
}

// A host does not stop the plug-in between playing and a mixdown. The same song must
// sound the same each time, so the rig forgets what it heard before.
void
NamPlugin::StartMixdown(const ProcessData& data)
{
	const ProcessContext* now = data.processContext;
	const bool runs = data.processMode == kOffline && now != nullptr
		&& (now->state & ProcessContext::kPlaying) != 0;
	// Some mixdowns begin a little before the song, others right at its start.
	if (runs && (!fMixdown || now->projectTimeSamples != fNext
			|| now->projectTimeSamples == 0))
		fRig.Reset(processSetup.sampleRate);
	fMixdown = runs;
	if (runs)
		fNext = now->projectTimeSamples + data.numSamples;
}

void
NamPlugin::TakeChanges(IParameterChanges* changes)
{
	const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
	for (int32 i = 0; i < count; i++) {
		IParamValueQueue* queue = changes->getParameterData(i);
		if (queue == nullptr || queue->getPointCount() < 1)
			continue;
		const ParamID id = queue->getParameterId();
		int32 at;
		ParamValue value;
		if (queue->getPoint(queue->getPointCount() - 1, at, value) != kResultTrue)
			continue;
		value = std::clamp(value, 0.0, 1.0);
		if (id == kBypass)
			fBypass = value >= 0.5;
		else if (id < kSettingCount)
			fRig.Set(id, PlainOf(id, value));
	}
}

void
NamPlugin::Turn(int id, double part)
{
	part = std::clamp(part, 0.0, 1.0);
	setParamNormalized(id, part);
	performEdit(id, part);
}

static bool
ReadText(IBStreamer& stream, std::string& text)
{
	int32 size = 0;
	if (!stream.readInt32(size) || size < 0 || size > kMostText)
		return false;
	text.assign(size, 0);
	return stream.readRaw(text.data(), size) == size;
}

static bool
WriteText(IBStreamer& stream, const std::string& text)
{
	const int32 size = (int32)text.size();
	return stream.writeInt32(size) && stream.writeRaw(text.data(), size) == size;
}

tresult PLUGIN_API
NamPlugin::setState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	std::string header, version, path[2];
	double read[kSettingCount];
	if (!ReadText(stream, header) || header != kStateHeader || !ReadText(stream, version)
		|| !ReadText(stream, path[0]) || !ReadText(stream, path[1]))
		return kResultFalse;
	for (double& value : read)
		if (!stream.readDouble(value) || !std::isfinite(value))
			return kResultFalse;
	int32 bypass = 0;
	stream.readInt32(bypass);

	for (int i = 0; i < kSettingCount; i++) {
		fRig.Set(i, read[i]);
		setParamNormalized(i, PartOf(i, fRig.Get(i)));
	}
	fBypass = bypass != 0;
	setParamNormalized(kBypass, bypass != 0 ? 1 : 0);

	// Undo comes here too, and most often the files are still the same.
	for (int cab = 0; cab < 2; cab++) {
		if (fRig.Has(cab, path[cab]))
			continue;
		const std::string problem = cab ? fRig.LoadCab(path[cab]) : fRig.LoadAmp(path[cab]);
		if (problem.empty())
			continue;
		// It must not play the one from before. The song keeps the name.
		if (cab)
			fRig.LoadCab("");
		else
			fRig.LoadAmp("");
		fRig.Miss(cab, path[cab], problem);
	}
	return kResultOk;
}

tresult PLUGIN_API
NamPlugin::getState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	const Rig::Info now = fRig.About();
	bool good = WriteText(stream, kStateHeader) && WriteText(stream, kStateVersion)
		&& WriteText(stream, now.amp) && WriteText(stream, now.cab);
	for (int i = 0; i < kSettingCount && good; i++)
		good = stream.writeDouble(PlainOf(i, getParamNormalized(i)));
	good = good && stream.writeInt32(getParamNormalized(kBypass) >= 0.5);
	return good ? kResultOk : kResultFalse;
}

IPlugView* PLUGIN_API
NamPlugin::createView(FIDString name)
{
#ifndef NAM_NO_WINDOW
	if (name != nullptr && std::strcmp(name, ViewType::kEditor) == 0)
		return new AmpView(this);
#endif
	(void)name;
	return nullptr;
}

BEGIN_FACTORY_DEF("Steven Atkinson", "https://www.neuralampmodeler.com", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kPluginId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "Neural Amp Modeler", 0, "Fx|Distortion",
	NAM_PORT_VERSION, kVstVersionString, NamPlugin::Create)

END_FACTORY
