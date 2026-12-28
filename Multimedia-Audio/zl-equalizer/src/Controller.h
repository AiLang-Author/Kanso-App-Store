#pragma once

#include "Equalizer.h"
#include "Graph.h"

#include "public.sdk/source/vst/vsteditcontroller.h"

#include <memory>

// The two halves of a plug-in only meet through messages. This finds the sound by the
// number in such a message.
int64_t Publish(const std::shared_ptr<Equalizer>& sound);
std::shared_ptr<Equalizer> Published(int64_t number);

class EqController : public Steinberg::Vst::EditController {
public:
	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name)
		SMTG_OVERRIDE;

	// For the window, in the units of the settings.
	double Value(int id) { return Plain(id, getParamNormalized(id)); }
	void Begin(int id) { beginEdit(id); }
	void Turn(int id, double plain);
	void End(int id) { endEdit(id); }
	void Set(int id, double plain);

	int AddBand(int type, double frequency, double gain);	// or -1 when all are used
	void RemoveBand(int band);
	void SetDynamic(int band, bool on);
	void SetLearn(int band, bool on);
	void CheckLatency();

	int* Look() { return fLook; }
	std::shared_ptr<Equalizer> Sound() const { return std::atomic_load(&fSound); }

private:
	void TurnSide(int id, double plain);

	int							fLook[kLookCount];
	int							fLatency = -1;
	std::shared_ptr<Equalizer>	fSound;
};
