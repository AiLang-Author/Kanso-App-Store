#pragma once

#include "Desk.h"

#include "public.sdk/source/vst/vsteditcontroller.h"

#include <memory>

// The two halves of a plug-in only meet through messages. This finds the board by the
// number in such a message.
int64_t Publish(const std::shared_ptr<Desk>& desk);
std::shared_ptr<Desk> Published(int64_t number);

class BoardController : public Steinberg::Vst::EditController,
	public Steinberg::Vst::IMidiMapping {
public:
	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state)
		SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 bus,
		Steinberg::int16 channel, Steinberg::Vst::CtrlNumber controller,
		Steinberg::Vst::ParamID& id) SMTG_OVERRIDE;

	OBJ_METHODS(BoardController, EditController)
	DEFINE_INTERFACES
		DEF_INTERFACE(IMidiMapping)
	END_DEFINE_INTERFACES(EditController)
	REFCOUNT_METHODS(EditController)

	// For the window. It turns the board itself, and tells the host with these.
	std::shared_ptr<Desk> TheDesk() const { return std::atomic_load(&fDesk); }
	bool Bypassed() { return getParamNormalized(0) > 0.5; }
	void Begin(int parameter);
	void Turn(int parameter, float value);
	void End(int parameter);
	void Set(int parameter, float value);

	// After pedals came or went. The host gets their names and values.
	void ReadBoard();
	// What the host cannot see otherwise: the board is not as it was saved, there is
	// another delay, or other pedals.
	void Check();
	void MakeDirty() { setDirty(true); }

private:
	std::shared_ptr<Desk>	fDesk;
	uint64_t				fLayout = 0;
	int						fLatency = -1;
};
