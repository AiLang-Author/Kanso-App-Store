#ifndef ARDOUR_UI_TRACKLIST_H
#define ARDOUR_UI_TRACKLIST_H

#include <View.h>

#include "Commands.h"
#include "Song.h"

class BBitmap;

enum {
	kBtnMute = 0,
	kBtnSolo,
	kBtnRec,
	kBtnIn
};

class TrackListView : public BView {
public:
								TrackListView(Studio* studio);
	virtual						~TrackListView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MessageReceived(BMessage* message);

			BRect				ButtonRect(int track, int which) const;
			int					IndexAt(BPoint where) const;

private:
			BRect				MidiRect(int track) const;
			BRect				InstrumentRect(int track) const;
			bool				HasInstrument(const Track& track) const;
			bool				HasPlaylistLine(int index) const;
			void				PaintTracks();
			bool				PrepareBuffer(BRect bounds);

			Studio*				fStudio;
			BView*				fDraw;
			BBitmap*			fBuffer;
			BView*				fBufferView;
};

#endif
