// Neural Amp Modeler as a VST3 for Kanso.

#pragma once

#include "Rig.h"

#include "public.sdk/source/vst/vstsinglecomponenteffect.h"

#include <condition_variable>
#include <string>
#include <thread>
#include <vector>

class NamPlugin : public Steinberg::Vst::SingleComponentEffect {
public:
	NamPlugin();

	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements(
		Steinberg::Vst::SpeakerArrangement* in, Steinberg::int32 ins,
		Steinberg::Vst::SpeakerArrangement* out, Steinberg::int32 outs) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size)
		SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getProcessContextRequirements() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool active) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;

	// For the window.
	Rig& Sound() { return fRig; }
	double Value(int id) { return PlainOf(id, getParamNormalized(id)); }
	void Turn(int id, double part);
	// Opens a file in a thread of its own. An empty path takes the file out.
	void Open(bool cab, const std::string& path);
	bool Opening(bool cab) const { return fOpening[cab]; }
	// The problem with the file that was opened last, once.
	std::string TakeProblem();

private:
	void Work();
	void TakeChanges(Steinberg::Vst::IParameterChanges* changes);
	void StartMixdown(const Steinberg::Vst::ProcessData& data);
	void Delay(double* const* sound, int channels, int frames);

	Rig							fRig;
	std::atomic<bool>			fBypass{false};
	bool						fMixdown = false;
	Steinberg::int64			fNext = 0;

	// Copies in double precision, and the plain sound for Bypass.
	std::vector<double>			fIn[2];
	std::vector<double>			fOut[2];
	std::vector<double>			fLate[2];
	size_t						fLateAt = 0;

	std::thread					fWorker;
	std::mutex					fWorkLock;
	std::condition_variable		fWake;
	bool						fQuit = false;
	bool						fAsked[2] = {};
	std::string					fPath[2];
	std::string					fProblem;
	std::atomic<bool>			fOpening[2] = {};
};
