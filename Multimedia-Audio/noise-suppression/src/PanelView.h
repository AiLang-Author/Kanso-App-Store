#pragma once

#include "Plugin.h"

class SuppressPanel;

// What the host sees of the window: gives it a BView.
class PanelView : public Steinberg::Vst::EditorView {
public:
	explicit PanelView(SuppressPlugin* plugin);
	~PanelView() override;

	Steinberg::tresult PLUGIN_API isPlatformTypeSupported(
		Steinberg::FIDString type) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API attached(void* parent,
		Steinberg::FIDString type) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API removed() SMTG_OVERRIDE;

private:
	void Close();

	SuppressPlugin*	fPlugin;
	SuppressPanel*	fView = nullptr;
};
