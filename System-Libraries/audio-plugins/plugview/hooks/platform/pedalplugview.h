// HaikuCairoPlugView for editors whose pointer hooks do not carry modifier keys
// and double clicks: Rations Pedals and Big Bubble Muff.

#pragma once

#include "platform/haikuplugview.h"

#include "pluginterfaces/base/keycodes.h"

namespace Steinberg
{

class PedalPlugView : public HaikuCairoPlugView
{
public:
	using HaikuCairoPlugView::HaikuCairoPlugView;

protected:
	virtual void onMouseDown(int, int, int) {}
	virtual void onMouseMove(int, int) {}
	virtual void onMouseWheel(int, int, int) {}

	// VST3 modifier flags held during the last pointer event.
	int16 pointerModifiers() const { return fMods; }

private:
	void onMouseDown(int x, int y, int button, unsigned mods, bool) final
	{
		Fine(mods);
		onMouseDown(x, y, button);
	}
	void onMouseMove(int x, int y, unsigned mods) final
	{
		Fine(mods);
		onMouseMove(x, y);
	}
	void onMouseWheel(int x, int y, int delta, unsigned mods) final
	{
		Fine(mods);
		onMouseWheel(x, y, delta);
	}

	// Rations Pedals learn from key events that Shift is held for a fine drag.
	// Big Bubble Muff asks pointerModifiers().
	void Fine(unsigned mods)
	{
		fMods = (mods & kPointerShift) != 0 ? kShiftKey : 0;
#ifdef RPEDALS_HAIKU_VIEW
		onKeyDownNative(0, 0, fMods);
#endif
	}

	int16 fMods = 0;
};

} // namespace Steinberg
