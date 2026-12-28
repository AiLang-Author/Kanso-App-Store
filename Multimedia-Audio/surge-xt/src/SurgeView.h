#pragma once

#include "Plugin.h"

class SurgePanel;

// What the host sees of the window: gives it a BView.
class SurgeView : public Steinberg::Vst::EditorView {
public:
	explicit SurgeView(SurgePlugin* plugin);
	~SurgeView() override;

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

	SurgePlugin*	fSurge;
	SurgePanel*			fView = nullptr;
};
