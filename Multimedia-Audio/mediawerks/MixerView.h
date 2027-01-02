#ifndef ARDOUR_UI_MIXER_H
#define ARDOUR_UI_MIXER_H

#include <Point.h>
#include <View.h>

#include "Song.h"

class BBitmap;

class MixerView : public BView {
public:
								MixerView(Studio* studio);
	virtual						~MixerView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* message);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MessageReceived(BMessage* message);

			Hit					HitAt(BPoint where) const;
			void				NoteInsertRemoved(int track, int slot);
			void				PumpMeters();
			// Reads the open plug-in's first knobs from the engine: its own
			// window or automation may have turned them. Call it on the main
			// window's thread. PumpMeters() draws what changed.
			void				FollowKnobs();

private:
			int					OpenIndex() const;
			float				Pitch(int index) const;
			float				TracksWidth() const;
			float				TracksRight() const;
			float				MaxScroll() const;
			float				Scroll() const;
			void				ScrollStrips(float to);
			void				Reveal(int index);
			BRect				ScrollRect() const;
			BRect				ThumbRect() const;
			void				DragThumb(float x);
			bool				ChannelHas(int index, BPoint where) const;
			bool				MeterShown(int index) const;
			BRect				ChannelRect(int index) const;
			BRect				NarrowRect(int index) const;
			BRect				EditorRect(int index) const;
			BRect				PanRect(int index) const;
			BRect				FaderRect(int index) const;
			BRect				MeterRect(int index) const;
			BRect				FxRect(int index) const;
			BRect				SendRect(int index) const;
			float				InputBlock(int index) const;
			BRect				InputRect(int index) const;
			BRect				RouteRow(int index, int slot) const;
			BRect				ChainRow(int index, int visual) const;
			BRect				CloseRect(int index) const;
			BRect				KnobRow(int index, int knob) const;
			int					ChainSlotAt(int index, float y) const;
			int					Filled(const Track& track, int* slots) const;
			float				MeterLevel(int index) const;
			void				DrawMeter(int index);
			void				PaintMixer();
			void				PaintStrip(int index);
			bool				PrepareBuffer(BRect bounds);
			BRect				BarRect() const;
			BRect				DockRect() const;
			void				ToggleDock();
			void				ReorderChain(int track, int fromSlot, int toSlot);
			void				ResetKnobs(Track& track, int slot);

			Studio*				fStudio;
			BView*				fDraw;
			BBitmap*			fBuffer;
			BView*				fBufferView;
			BPoint				fPull;
			bool				fDockHot;
			int					fOpen;
			int					fPage;
			int					fEdit;
			int					fKnob;
			// The knobs as last painted.
			float				fShown[3];
			float				fScroll;
			// Where the thumb of the scroll bar is held, or -1.
			float				fThumbGrab;
};

#endif
