// Voice Noise Suppression as a VST3 for Kanso.

#pragma once

#include "Ids.h"

#include "common/RnNoiseCommonPlugin.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"

#include <atomic>
#include <memory>

class LatencyTeller;

class SuppressPlugin : public Steinberg::Vst::SingleComponentEffect {
public:
	SuppressPlugin();

	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements(
		Steinberg::Vst::SpeakerArrangement* in, Steinberg::int32 ins,
		Steinberg::Vst::SpeakerArrangement* out, Steinberg::int32 outs) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size)
		SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getProcessContextRequirements() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool active) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;

	// For the window.
	double Rate() const { return processSetup.sampleRate; }
	bool RateFits() const;
	// How sure it was at most, from 0 to 1, that it heard a voice since the last call.
	// Less than 0 when nothing was played.
	float TakeVoice() { return fVoice.exchange(-1); }
	bool Open() const { return fOpen; }

	// Asks the host to read the latency again.
	void TellLatency();

private:
	void TakeChanges(Steinberg::Vst::IParameterChanges* changes);
	void StartMixdown(const Steinberg::Vst::ProcessData& data);
	void Watch(float voice, int frames);

	std::unique_ptr<RnNoiseCommonPlugin>	fEngine;
	int										fChannels = 2;
	// The settings as the sound has them. Those in the window may be a moment ahead.
	std::atomic<double>						fNow[kSettingCount];
	bool									fMixdown = false;
	Steinberg::int64						fNext = 0;
	Steinberg::int64						fSinceVoice = 0;	// in samples
	std::atomic<float>						fVoice{-1};
	std::atomic<bool>						fOpen{false};
	LatencyTeller*							fTeller = nullptr;
};
