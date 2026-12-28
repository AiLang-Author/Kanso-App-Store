#pragma once

#include "Model.h"

#include "public.sdk/source/vst/vsteditcontroller.h"

// Between what a setting means and the 0 to 1 that hosts and songs use.
static inline double
Normalized(int id, double plain)
{
	return (plain - PARAMS[id].range_min)
		/ (PARAMS[id].range_max - PARAMS[id].range_min);
}

static inline float
Plain(int id, double normalized)
{
	const double plain = PARAMS[id].range_min
		+ normalized * (PARAMS[id].range_max - PARAMS[id].range_min);
	return ChoiceCount(id) > 0 ? (float)(int)(plain + 0.5) : (float)plain;
}

// The preset that has all these settings, or -1. The levels do not count: a preset
// does not change them.
int MatchingPreset(Steinberg::Vst::EditController* controller);

class PanelView;

// What the host sees of the window: gives it a BView.
class ReverbView : public Steinberg::Vst::EditorView {
public:
	// The preset belongs to the controller and stays when the window goes.
	ReverbView(Steinberg::Vst::EditController* controller, int* preset);
	~ReverbView() override;

	Steinberg::tresult PLUGIN_API isPlatformTypeSupported(
		Steinberg::FIDString type) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API attached(void* parent,
		Steinberg::FIDString type) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API removed() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canResize() SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API checkSizeConstraint(
		Steinberg::ViewRect* rect) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* rect) SMTG_OVERRIDE;

private:
	void Close();

	PanelView*	fView;
	int*		fPreset;
};
