#pragma once

#include "Presets.h"
#include "Show.h"

#include "public.sdk/source/vst/vsteditcontroller.h"

#include <memory>

// The two halves of a plug-in only meet through messages. This finds what the sound
// shows by the number in such a message.
int64_t Publish(const std::shared_ptr<Show>& show);
std::shared_ptr<Show> Published(int64_t number);

// What a setting is called, with its unit: "120 Hz", "75%".
void ValueText(int id, double normalized, char* text, size_t size);

class TapeController : public Steinberg::Vst::EditController {
public:
	static Steinberg::FUnknown* Create(void*);

	Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state)
		SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name)
		SMTG_OVERRIDE;

	// For the window. A turn goes to the others in the mix group too.
	void Begin(int id);
	void Turn(int id, double normalized);
	void End(int id);
	void TakePreset(int preset);
	void CheckLatency();

	int Preset() const { return fPreset; }		// or -1
	// Whether nothing was turned since the preset was chosen.
	bool IsPreset(int preset);
	std::shared_ptr<Show> Shown() const { return std::atomic_load(&fShow); }

private:
	template <typename Call> void InGroup(Call call);
	void JoinGroup();

	int						fPreset = 0;
	int						fLatency = -1;
	std::shared_ptr<Show>	fShow;
};
