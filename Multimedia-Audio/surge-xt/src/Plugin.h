// Surge XT as a VST3 for Kanso. The sound and its settings are one object: the settings
// change their names and meaning with the sound, so only the engine knows them.

#pragma once

#include "Synth.h"

#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"

#include <atomic>
#include <memory>
#include <string>
#include <vector>

class SurgePlugin : public Steinberg::Vst::SingleComponentEffect,
	public Steinberg::Vst::IMidiMapping {
public:
	SurgePlugin();

	static Steinberg::FUnknown* Create(void*);

	// The half that makes the sound.
	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements(
		Steinberg::Vst::SpeakerArrangement* in, Steinberg::int32 ins,
		Steinberg::Vst::SpeakerArrangement* out, Steinberg::int32 outs) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size)
		SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getProcessContextRequirements() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool active) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;

	// The half that a host shows.
	Steinberg::int32 PLUGIN_API getParameterCount() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getParameterInfo(Steinberg::int32 index,
		Steinberg::Vst::ParameterInfo& info) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getParamStringByValue(Steinberg::Vst::ParamID id,
		Steinberg::Vst::ParamValue value, Steinberg::Vst::String128 text) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getParamValueByString(Steinberg::Vst::ParamID id,
		Steinberg::Vst::TChar* text, Steinberg::Vst::ParamValue& value) SMTG_OVERRIDE;
	Steinberg::Vst::ParamValue PLUGIN_API normalizedParamToPlain(
		Steinberg::Vst::ParamID, Steinberg::Vst::ParamValue value) SMTG_OVERRIDE
	{
		return value;
	}
	Steinberg::Vst::ParamValue PLUGIN_API plainParamToNormalized(
		Steinberg::Vst::ParamID, Steinberg::Vst::ParamValue value) SMTG_OVERRIDE
	{
		return value;
	}
	Steinberg::Vst::ParamValue PLUGIN_API getParamNormalized(Steinberg::Vst::ParamID id)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID id,
		Steinberg::Vst::ParamValue value) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 bus,
		Steinberg::int16 channel, Steinberg::Vst::CtrlNumber number,
		Steinberg::Vst::ParamID& id) SMTG_OVERRIDE;

	// For the window.
	Synth* Sound() const { return fSound.get(); }
	void Begin(int id) { beginEdit(id); }
	void Turn(int id, double value);
	void End(int id) { endEdit(id); }
	// After another sound was opened, or something that is no setting was changed.
	void TellHost();
	void Touched() { setDirty(true); }

	OBJ_METHODS(SurgePlugin, SingleComponentEffect)
	DEFINE_INTERFACES
		DEF_INTERFACE(IMidiMapping)
	END_DEFINE_INTERFACES(SingleComponentEffect)
	REFCOUNT_METHODS(SingleComponentEffect)

private:
	void StartMixdown(const Steinberg::Vst::ProcessData& data);
	void TakeChanges(Steinberg::Vst::IParameterChanges* changes);
	void TakeNotes(Steinberg::Vst::IEventList* events);
	void Add(const NoteEvent& event);

	std::unique_ptr<Synth>	fSound;
	std::vector<int>		fIds;		// the settings that the host sees
	std::vector<NoteEvent>	fEvents;
	Tempo					fTempo;
	bool					fMixdown = false;
	Steinberg::int64		fNext = 0;	// where the mixdown goes on, in samples
};
