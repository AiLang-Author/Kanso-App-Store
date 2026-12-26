#ifndef ARDOUR_UI_ARRANGE_H
#define ARDOUR_UI_ARRANGE_H

#include <View.h>

#include "Song.h"

class BBitmap;

class ArrangeView : public BView {
public:
								ArrangeView(Studio* studio);
	virtual						~ArrangeView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* message);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);

			Hit					HitAt(BPoint where) const;
			float				MaxScroll() const;
			float				MaxScrollY() const;

private:
			float				ContentWidth() const;
			BRect				Scrollbar() const;
			BRect				ScrollbarY() const;
			BRect				ThumbY() const;
			float				ThumbWidth() const;
			float				BeatToX(float beat) const;
			float				XToBeat(float x) const;
			void				DrawClip(const Clip& clip, int index);
			void				DrawWave(const Clip& clip, BRect body);
			void				DrawMidiNotes(const Clip& clip, BRect body);
			void				DrawLane(int track, int lane, BRect rect);
			int					AutoPointAt(int track, const AutoLane& spec,
									BPoint where, float top, float bottom) const;
			int					PlaceAutoPoint(Song& song, int track,
									const AutoLane& spec, float beat, float value);
			int					TouchAuto(Song& song, int track,
									const AutoLane& spec, float beat, float value);
			void				DeleteAutoPoint(int index);
			float				LaneValue(float y, float top, float bottom) const;
			void				PaintArrange();
			bool				PrepareBuffer(BRect bounds);
			BRect				Band() const;
			void				SelectBand();

			Studio*				fStudio;
			BView*				fDraw;
			BBitmap*			fBuffer;
			BView*				fBufferView;
			int					fAuto;
			bool				fReadout;
			float				fReadBeat;
			float				fReadValue;
			// Where the clips of a drag were when it began.
			struct MoveFrom {
				int				index;
				float			startBeat;
				int				track;
			};
			std::vector<MoveFrom>	fMoveFrom;
			// The selection box: the corner it began at, as a beat and a
			// height that scroll along, the pointer, and what was selected
			// before and stays.
			float				fBandBeat;
			float				fBandY;
			BPoint				fBandNow;
			std::vector<int>	fBandKeep;
};

#endif
