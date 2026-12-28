/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Draws the chosen syringe with its marks and how far to fill it.
 */
#ifndef PEPTIDE_DOSE_SYRINGE_VIEW_H
#define PEPTIDE_DOSE_SYRINGE_VIEW_H

#include <View.h>

#include "DoseMath.h"

class SyringeView : public BView {
public:
							SyringeView();

	// fillNl is one draw. 0 shows an empty syringe.
			void			SetFill(int32_t syringe, int64_t fillNl,
								bool overfull);

	virtual	void			Draw(BRect updateRect);
	virtual	void			FrameResized(float width, float height);
	virtual	BSize			MinSize();
	virtual	BSize			PreferredSize();

private:
			float			XForVolume(BRect barrel, int64_t volumeNl) const;
			void			DrawMarks(BRect barrel);

			int32_t			fSyringe;
			int64_t			fFillNl;
			bool			fOverfull;
};

#endif	// PEPTIDE_DOSE_SYRINGE_VIEW_H
