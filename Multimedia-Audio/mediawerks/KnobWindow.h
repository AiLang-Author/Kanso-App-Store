#ifndef ARDOUR_UI_KNOB_WINDOW_H
#define ARDOUR_UI_KNOB_WINDOW_H

#include <String.h>
#include <Window.h>

#include <atomic>
#include <map>
#include <vector>

#include "Engine.h"

class KnobView;

// The window of a plug-in that has none of its own: one row for every
// setting. It never calls the engine. The main window's timer locks it, takes
// what was turned with TakeTurned() and shows what the engine has with
// Follow(), so automation, undo and the console are followed too.
class KnobWindow : public BWindow {
public:
								KnobWindow(BPoint leftTop, const char* title,
									const char* name, const char* detail,
									rgb_color header,
									const std::vector<EngineKnob>& knobs);

	virtual	bool				QuitRequested();
			bool				Closing() const { return fClosing; }

	// All three with the window locked.
			void				TakeTurned(std::map<int, float>& turned);
			void				Follow(const std::vector<EngineKnob>& knobs);
			void				SetDetail(const char* detail);

private:
			KnobView*			fKnobs;
			BView*				fHeader;
			std::atomic<bool>	fClosing;
};

#endif
