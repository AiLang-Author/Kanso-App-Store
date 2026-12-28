#include "Rig.h"

#include "ResamplingNAM.h"
#include "ToneStack.h"

#include "../AudioDSPTools/dsp/NoiseGate.h"
#include "../AudioDSPTools/dsp/RecursiveLinearFilter.h"
#include "../NeuralAmpModelerCore/NAM/activations.h"
#include "../NeuralAmpModelerCore/NAM/get_dsp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <limits>
#include <utility>
#include <xmmintrin.h>

static const int kMostFrames = 2048;	// at once
static const double kLowestFrequency = 5;
static const double kTargetLoudness = -18;

typedef std::array<double, kMostFrames> Buffer;

// What has no file, but remembers what it heard.
struct Rig::Parts {
	Parts()
	{
		trigger.AddListener(&gate[0]);
		trigger.AddListener(&gate[1]);
	}

	dsp::noise_gate::Trigger			trigger;
	dsp::noise_gate::Gain				gate[2];
	dsp::tone_stack::BasicNamToneStack	tone;
	recursive_linear_filter::HighPass	highPass;
	Buffer								input{};
	Buffer								amp[2]{};
	Buffer								cabInput{};
	Buffer								cab[2]{};
};

static double
Factor(double decibel)
{
	return std::pow(10.0, decibel / 20);
}

Rig::Rig()
	:
	fParts(std::make_unique<Parts>())
{
	nam::activations::Activation::enable_fast_tanh();
	for (int i = 0; i < kSettingCount; i++)
		fValues[i] = kSettings[i].normal;
	Reset(fRate);
}

Rig::~Rig() = default;

void
Rig::Set(int id, double value)
{
	value = std::clamp(value, kSettings[id].least, kSettings[id].most);
	if (fValues[id].exchange(value) == value)
		return;
	if (id == kBass || id == kMiddle || id == kTreble)
		fToneChanged = true;
	else if (id == kSlim)
		fSlimChanged = true;
	else
		fChanged = true;
}

static std::unique_ptr<nam::DSP>
Checked(std::unique_ptr<nam::DSP> model)
{
	if (model == nullptr)
		throw std::runtime_error("The file has no model.");
	if (model->NumInputChannels() != 1 || model->NumOutputChannels() < 1
		|| model->NumOutputChannels() > 2)
		throw std::runtime_error("The model needs one input and one or two outputs. This "
			"one has " + std::to_string(model->NumInputChannels()) + " and "
			+ std::to_string(model->NumOutputChannels()) + ".");
	return model;
}

// Another one when the file was written again.
static std::string
StampOf(const std::string& path)
{
	std::error_code problem;
	const auto time = std::filesystem::last_write_time(path, problem);
	if (problem)
		return "";
	return path + "|" + std::to_string(time.time_since_epoch().count()) + "|"
		+ std::to_string(std::filesystem::file_size(path, problem));
}

static std::string
Plain(const std::string& path, const std::exception& problem)
{
	std::string text = problem.what();
	std::error_code error;
	if (!std::filesystem::exists(path, error))
		text = "The file is not there.";
	else if (text.find("json.exception") != std::string::npos)
		text = "The file is damaged, or it is no capture.";
	return std::filesystem::path(path).filename().string() + ": " + text;
}

std::string
Rig::LoadAmp(const std::string& path)
{
	std::unique_ptr<ResamplingNAM> made;
	Info info;
	const std::string stamp = StampOf(path);
	try {
		double rate;
		{
			std::lock_guard<std::mutex> lock(fLock);
			rate = fRate;
		}
		if (!path.empty()) {
			made = std::make_unique<ResamplingNAM>(
				Checked(nam::get_dsp(std::filesystem::path(path))), rate);
			info.rate = made->GetEncapsulatedSampleRate();
			info.loudness = made->HasLoudness();
			info.inputLevel = made->HasInputLevel();
			info.outputLevel = made->HasOutputLevel();
			if (nam::SlimmableModel* slim = made->GetSlimmableModel()) {
				info.slim = true;
				slim->SetSlimmableSize(fValues[kSlim]);
			}
		}
		std::lock_guard<std::mutex> lock(fLock);
		if (made != nullptr && fRate != rate)
			made->Reset(fRate, kMostFrames);
		info.amp = path;
		info.cab = fInfo.cab;
		info.cabProblem = fInfo.cabProblem;
		fInfo = info;
		fStamp[0] = stamp;
		std::swap(fNextAmp, made);
		fAmpWaits = true;
		// The slider may have moved in the meantime.
		fSlimChanged = info.slim;
		SetTiming(fNextAmp.get(), fCabWaits ? fNextCab.model.get() : fCab.model.get());
	} catch (const std::exception& problem) {
		return Plain(path, problem);
	}
	return "";
}

std::string
Rig::LoadCab(const std::string& path)
{
	Cab made;
	const std::string stamp = StampOf(path);
	try {
		double rate;
		{
			std::lock_guard<std::mutex> lock(fLock);
			rate = fRate;
		}
		if (!path.empty()) {
			const std::filesystem::path file(path);
			nam::dspData data;
			made.model = std::make_unique<ResamplingNAM>(Checked(nam::get_dsp(file, data)),
				rate);
			if (made.model->NumOutputChannels() == 1)
				made.right = std::make_unique<ResamplingNAM>(nam::get_dsp(data), rate);
			std::string ending = file.extension().string();
			std::transform(ending.begin(), ending.end(), ending.begin(),
				[](unsigned char c) { return (char)std::tolower(c); });
			made.wav = ending == ".wav";
		}
		std::lock_guard<std::mutex> lock(fLock);
		if (fRate != rate) {
			for (ResamplingNAM* model : { made.model.get(), made.right.get() })
				if (model != nullptr)
					model->Reset(fRate, kMostFrames);
		}
		fInfo.cab = path;
		fInfo.cabProblem = "";
		fStamp[1] = stamp;
		std::swap(fNextCab, made);
		fCabWaits = true;
		SetTiming(fAmpWaits ? fNextAmp.get() : fAmp.get(), fNextCab.model.get());
	} catch (const std::exception& problem) {
		return Plain(path, problem);
	}
	return "";
}

void
Rig::Miss(bool cab, const std::string& path, const std::string& problem)
{
	std::lock_guard<std::mutex> lock(fLock);
	(cab ? fInfo.cab : fInfo.amp) = path;
	(cab ? fInfo.cabProblem : fInfo.ampProblem) = problem;
}

bool
Rig::Has(bool cab, const std::string& path) const
{
	const std::string stamp = StampOf(path);
	std::lock_guard<std::mutex> lock(fLock);
	return path == (cab ? fInfo.cab : fInfo.amp) && stamp == fStamp[cab]
		&& (cab ? fInfo.cabProblem : fInfo.ampProblem).empty();
}

Rig::Info
Rig::About() const
{
	std::lock_guard<std::mutex> lock(fLock);
	return fInfo;
}

void
Rig::Tidy()
{
	std::unique_ptr<ResamplingNAM> amp;
	Cab cab;
	std::lock_guard<std::mutex> lock(fLock);
	// After TakeNew() these are the ones from before.
	if (!fAmpWaits)
		std::swap(amp, fNextAmp);
	if (!fCabWaits)
		std::swap(cab, fNextCab);
	if (fSlimChanged.exchange(false)) {
		// The model may be in use, it is made for that.
		ResamplingNAM* now = fAmpWaits ? fNextAmp.get() : fAmp.get();
		if (now != nullptr && now->GetSlimmableModel() != nullptr)
			now->GetSlimmableModel()->SetSlimmableSize(fValues[kSlim]);
	}
}

void
Rig::Reset(double rate)
{
	std::lock_guard<std::mutex> lock(fLock);
	fRate = rate;
	for (ResamplingNAM* model : { fAmp.get(), fCab.model.get(), fCab.right.get(),
			fAmpWaits ? fNextAmp.get() : nullptr, fCabWaits ? fNextCab.model.get() : nullptr,
			fCabWaits ? fNextCab.right.get() : nullptr })
		if (model != nullptr)
			model->Reset(rate, kMostFrames);
	fParts = std::make_unique<Parts>();
	fParts->tone.Reset(rate, kMostFrames);
	fChanged = true;
	fToneChanged = true;
	SetTiming(fAmpWaits ? fNextAmp.get() : fAmp.get(),
		fCabWaits ? fNextCab.model.get() : fCab.model.get());
}

// With the lock.
void
Rig::SetTiming(const ResamplingNAM* amp, const ResamplingNAM* cab)
{
	int latency = 0;
	// Two seconds more, for the high pass.
	double tail = 2 * fRate;
	for (const ResamplingNAM* model : { amp, fValues[kCabOn] >= 0.5 ? cab : nullptr }) {
		if (model == nullptr)
			continue;
		latency += model->GetLatency();
		tail += const_cast<ResamplingNAM*>(model)->GetPrewarmSamples();
	}
	fLatency = latency;
	fTail = (int)std::min(tail, (double)std::numeric_limits<int>::max());
}

void
Rig::TakeNew()
{
	std::unique_lock<std::mutex> lock(fLock, std::try_to_lock);
	if (!lock.owns_lock())
		return;
	bool changed = fChanged.exchange(false);
	if (fAmpWaits) {
		std::swap(fAmp, fNextAmp);
		fAmpWaits = false;
		changed = true;
	}
	if (fCabWaits) {
		std::swap(fCab, fNextCab);
		fCabWaits = false;
		changed = true;
	}
	if (changed) {
		SetGains();
		SetTiming(fAmp.get(), fCab.model.get());
	}
}

void
Rig::SetGains()
{
	double input = fValues[kInput];
	double output = fValues[kOutput];
	if (fAmp != nullptr) {
		if (fValues[kCalibrate] >= 0.5 && fAmp->HasInputLevel())
			input += fValues[kCalibration] - fAmp->GetInputLevel();
		const int mode = (int)std::lround(fValues[kOutputMode]);
		if (mode == kNormalized && fAmp->HasLoudness())
			output += kTargetLoudness - fAmp->GetLoudness();
		else if (mode == kCalibrated && fAmp->HasOutputLevel())
			output += fAmp->GetOutputLevel() - fValues[kCalibration];
	}
	// As loud as in older versions of the original.
	if (fCab.model != nullptr && fCab.wav && fValues[kCabOn] >= 0.5)
		output += -18 + 20 * std::log10(48000 / fCab.model->GetEncapsulatedSampleRate());
	fInputGain = Factor(input);
	fOutputGain = Factor(output);
}

void
Rig::Process(const double* const* in, int ins, double* const* out, int outs, int frames)
{
	// Numbers too small to hear cost the processor a lot of time.
	const unsigned int before = _mm_getcsr();
	_mm_setcsr(before | 0x8040);
	TakeNew();
	if (fToneChanged.exchange(false)) {
		fParts->tone.SetParam("bass", fValues[kBass]);
		fParts->tone.SetParam("middle", fValues[kMiddle]);
		fParts->tone.SetParam("treble", fValues[kTreble]);
	}
	for (int done = 0; done < frames; done += kMostFrames) {
		const double* from[2] = {};
		double* to[2] = {};
		for (int ch = 0; ch < ins; ch++)
			from[ch] = in[ch] + done;
		for (int ch = 0; ch < outs; ch++)
			to[ch] = out[ch] + done;
		ProcessPiece(from, ins, to, outs, std::min(frames - done, kMostFrames));
	}
	_mm_setcsr(before);
}

void
Rig::ProcessPiece(const double* const* in, int ins, double* const* out, int outs,
	int frames)
{
	Parts& parts = *fParts;
	for (int i = 0; i < frames; i++)
		parts.input[i] = fInputGain * (ins == 2 ? 0.5 * (in[0][i] + in[1][i]) : in[0][i]);
	Peak(0, parts.input.data(), frames);

	double* input[] = { parts.input.data() };
	double** sound = input;
	const bool gate = fValues[kGateOn] >= 0.5;
	if (gate) {
		parts.trigger.SetParams(dsp::noise_gate::TriggerParams(0.01, fValues[kGate], 0.1,
			0.005, 0.01, 0.05));
		parts.trigger.SetSampleRate(fRate);
		sound = parts.trigger.Process(sound, 1, frames);
	}

	double* amp[] = { parts.amp[0].data(), parts.amp[1].data() };
	const int sides = fAmp != nullptr ? fAmp->NumOutputChannels() : 1;
	if (fAmp != nullptr)
		fAmp->process(sound, amp, frames);
	else
		std::copy(sound[0], sound[0] + frames, amp[0]);

	// The gate listens to the input, and turns the amp down.
	if (gate) {
		for (int ch = 0; ch < sides; ch++) {
			double* side[] = { parts.amp[ch].data() };
			amp[ch] = parts.gate[ch].Process(side, 1, frames)[0];
		}
	}
	sound = fValues[kToneOn] >= 0.5 ? parts.tone.Process(amp, sides, frames) : amp;

	int channels = sides;
	double* cab[] = { parts.cab[0].data(), parts.cab[1].data() };
	if (fCab.model != nullptr && fValues[kCabOn] >= 0.5) {
		if (fCab.model->NumOutputChannels() == 2) {
			double* one[] = { sound[0] };
			if (sides == 2) {
				for (int i = 0; i < frames; i++)
					parts.cabInput[i] = 0.5 * (sound[0][i] + sound[1][i]);
				one[0] = parts.cabInput.data();
			}
			fCab.model->process(one, cab, frames);
			channels = 2;
		} else {
			fCab.model->process(sound, cab, frames);
			if (sides == 2)
				fCab.right->process(sound + 1, cab + 1, frames);
		}
		sound = cab;
	}

	parts.highPass.SetParams(recursive_linear_filter::HighPassParams(fRate,
		kLowestFrequency));
	sound = parts.highPass.Process(sound, channels, frames);
	for (int ch = 0; ch < outs; ch++) {
		const double* side = sound[ch % channels];
		for (int i = 0; i < frames; i++)
			out[ch][i] = fOutputGain * (outs == 1 && channels == 2
				? 0.5 * (sound[0][i] + sound[1][i]) : side[i]);
		Peak(1 + ch, out[ch], frames);
	}
	if (outs == 1)
		Peak(2, out[0], frames);
}

void
Rig::Peak(int which, const double* samples, int frames)
{
	double most = fPeak[which];
	for (int i = 0; i < frames; i++)
		most = std::max(most, std::fabs(samples[i]));
	fPeak[which] = most;
}
