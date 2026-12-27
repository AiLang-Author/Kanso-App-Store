// The pedals' editor in a native view. The view itself is the one of NAMp
// Rations, by the same author (Multimedia-Audio/namp/haiku). Its pointer hooks
// carry modifier keys and double clicks; the pedals' hooks do not.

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

private:
	void onMouseDown(int x, int y, int button, unsigned, bool) final
	{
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

	// The editor learns from key events that Shift is held for a fine drag.
	void Fine(unsigned mods)
	{
		onKeyDownNative(0, 0, (mods & kPointerShift) != 0 ? kShiftKey : 0);
	}
};

} // namespace Steinberg
