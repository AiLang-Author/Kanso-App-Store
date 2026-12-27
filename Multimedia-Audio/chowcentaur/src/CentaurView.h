#pragma once

#include "Ids.h"

#include "public.sdk/source/vst/vsteditcontroller.h"

class PedalView;

// What the host sees of the window: gives it a BView.
class CentaurView : public Steinberg::Vst::EditorView {
public:
	explicit CentaurView(Steinberg::Vst::EditController* controller);
	~CentaurView() override;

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

	PedalView* fView;
};
