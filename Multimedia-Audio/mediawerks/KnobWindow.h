#ifndef ARDOUR_UI_KNOB_WINDOW_H
#define ARDOUR_UI_KNOB_WINDOW_H

#include <String.h>
#include <Window.h>

#include <atomic>
#include <map>
#include <vector>

#include "Engine.h"

class BTextControl;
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

	virtual	void				MessageReceived(BMessage* message);

	// All of these with the window locked.
			void				TakeTurned(std::map<int, float>& turned);
	// The entries that can be seen now. Surge XT has 774 in all.
			void				Seen(std::vector<int>& which) const;
			void				Follow(const std::vector<EngineKnob>& knobs);
			void				SetDetail(const char* detail);

private:
			KnobView*			fKnobs;
			BView*				fHeader;
			BTextControl*		fFind;		// NULL for a short list
			std::atomic<bool>	fClosing;
};

#endif
