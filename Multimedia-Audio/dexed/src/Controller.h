#pragma once

#include "Synth.h"

#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

#include <memory>

// The two halves of a plug-in only meet through messages. This finds the sound by the
// number in such a message.
int64_t Publish(const std::shared_ptr<Synth>& sound);
std::shared_ptr<Synth> Published(int64_t number);

class DexedController : public Steinberg::Vst::EditController,
	public Steinberg::Vst::IMidiMapping {
public:
	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state)
		SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 bus,
		Steinberg::int16 channel, Steinberg::Vst::CtrlNumber number,
		Steinberg::Vst::ParamID& id) SMTG_OVERRIDE;

	// For the window, in the units of the settings.
	double Value(int id) { return Plain(id, getParamNormalized(id)); }
	void Begin(int id) { beginEdit(id); }
	void Turn(int id, double plain);
	void End(int id) { endEdit(id); }
	void Set(int id, double plain);

	Voice Current();
	unsigned OperatorsOff();
	// The number is where in the bank of the extra it comes from, or -1.
	void Open(const Voice& voice, Extra extra);
	void OpenFrom(const Bank& bank, int number);
	void Keep(const Extra& extra);

	std::shared_ptr<Synth> Sound() const { return std::atomic_load(&fSound); }

	OBJ_METHODS(DexedController, EditController)
	DEFINE_INTERFACES
		DEF_INTERFACE(IMidiMapping)
	END_DEFINE_INTERFACES(EditController)
	REFCOUNT_METHODS(EditController)

private:
	std::shared_ptr<Synth>	fSound;
};
