#pragma once

#include "Controller.h"

class PanelView;

// What the host sees of the window: gives it a BView.
class DexedView : public Steinberg::Vst::EditorView {
public:
	explicit DexedView(DexedController* controller);
	~DexedView() override;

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

	DexedController*	fDexed;
	PanelView*			fView = nullptr;
};
