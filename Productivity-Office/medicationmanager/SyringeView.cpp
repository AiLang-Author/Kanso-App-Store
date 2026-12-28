/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "SyringeView.h"

#include <InterfaceDefs.h>


SyringeView::SyringeView()
	:
	BView("syringe", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSyringe(0),
	fFillNl(0),
	fOverfull(false)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
SyringeView::SetFill(int32_t syringe, int64_t fillNl, bool overfull)
{
	if (syringe < 0 || syringe >= dose::kSyringeCount)
		syringe = 0;
	if (syringe == fSyringe && fillNl == fFillNl && overfull == fOverfull)
		return;
	fSyringe = syringe;
	fFillNl = fillNl;
	fOverfull = overfull;
	Invalidate();
}


BSize
SyringeView::MinSize()
{
	font_height height;
	GetFontHeight(&height);
	float line = height.ascent + height.descent + height.leading;
	return BSize(StringWidth("0000") * 12, line * 5);
}


BSize
SyringeView::PreferredSize()
{
	BSize size = MinSize();
	size.width *= 1.5f;
	return size;
}


void
SyringeView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	Invalidate();
}


float
SyringeView::XForVolume(BRect barrel, int64_t volumeNl) const
{
	const dose::Syringe& syringe = dose::kSyringes[fSyringe];
	if (volumeNl > syringe.capacityNl)
		volumeNl = syringe.capacityNl;
	// Screen coordinates are float: the one conversion of a volume.
	return barrel.left + barrel.Width() * static_cast<float>(volumeNl)
		/ static_cast<float>(syringe.capacityNl);
}


void
SyringeView::DrawMarks(BRect barrel)
{
	const dose::Syringe& syringe = dose::kSyringes[fSyringe];
	font_height height;
	GetFontHeight(&height);
	const float minor = barrel.Height() * 0.25f;
	const float major = barrel.Height() * 0.5f;
	const int64_t marks = syringe.capacityNl / syringe.markNl;

	SetHighUIColor(B_PANEL_TEXT_COLOR);
	for (int64_t i = 0; i <= marks; i++) {
		const int64_t volume = i * syringe.markNl;
		const float x = XForVolume(barrel, volume);
		const bool labelled = i % syringe.labelEvery == 0;
		StrokeLine(BPoint(x, barrel.top),
			BPoint(x, barrel.top + (labelled ? major : minor)));
		if (!labelled)
			continue;

		char label[32];
		if (syringe.unitsPerMl > 0) {
			dose::FormatFixed(dose::MulDivRound(volume, syringe.unitsPerMl,
				dose::kNlPerMl), 0, label, sizeof(label));
		} else {
			dose::FormatFixed(dose::MulDivRound(volume, 1, 1000), 3, label,
				sizeof(label));
		}
		const float width = StringWidth(label);
		DrawString(label, BPoint(x - width / 2,
			barrel.bottom + height.ascent + height.leading + 2));
	}
}


void
SyringeView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	font_height height;
	GetFontHeight(&height);
	const float line = height.ascent + height.descent + height.leading;
	const dose::Syringe& syringe = dose::kSyringes[fSyringe];

	// Needle at the left, zero mark next to it, plunger to the right, as
	// the syringe is held to read it.
	const float needle = bounds.Width() * 0.08f;
	const float rod = bounds.Width() * 0.12f;
	BRect barrel(bounds.left + needle + line, bounds.top + line * 0.75f,
		bounds.right - rod - line, bounds.top + line * 2.75f);
	const float middle = (barrel.top + barrel.bottom) / 2;

	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);

	// Needle and hub.
	SetHighColor(text);
	StrokeLine(BPoint(bounds.left + line / 2, middle),
		BPoint(barrel.left - line / 2, middle));
	FillRect(BRect(barrel.left - line / 2, middle - line / 4, barrel.left,
		middle + line / 4));

	// Barrel.
	SetHighUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	FillRect(barrel);

	// Liquid to the fill mark.
	if (fFillNl > 0) {
		BRect liquid = barrel;
		liquid.right = XForVolume(barrel, fFillNl);
		liquid.InsetBy(0, 1);
		SetHighUIColor(fOverfull ? B_FAILURE_COLOR : B_CONTROL_HIGHLIGHT_COLOR);
		FillRect(liquid);
	}

	SetHighColor(text);
	StrokeRect(barrel);
	DrawMarks(barrel);

	// Finger flange and the plunger, its stopper on the fill mark.
	StrokeLine(BPoint(barrel.right, barrel.top - line / 2),
		BPoint(barrel.right, barrel.bottom + line / 2));
	const float stopper = XForVolume(barrel, fFillNl);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	FillRect(BRect(stopper, barrel.top + 1, stopper + line / 3,
		barrel.bottom - 1));
	StrokeLine(BPoint(stopper + line / 3, middle),
		BPoint(bounds.right - line, middle));
	StrokeLine(BPoint(bounds.right - line, barrel.top),
		BPoint(bounds.right - line, barrel.bottom));

	// What the syringe reads, under its marks.
	char reading[64];
	if (fFillNl > 0)
		dose::FormatOnSyringe(syringe, fFillNl, reading, sizeof(reading));
	else
		reading[0] = '\0';
	DrawString(syringe.name, BPoint(barrel.left,
		bounds.bottom - height.descent));
	if (reading[0] != '\0') {
		const float width = StringWidth(reading);
		DrawString(reading, BPoint(barrel.right - width,
			bounds.bottom - height.descent));
	}
	(void)updateRect;
}
