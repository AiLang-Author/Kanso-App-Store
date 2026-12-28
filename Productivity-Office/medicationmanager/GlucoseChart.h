/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Glucose readings over a period as points joined by a line, the target
 * range as a band behind them, and insulin doses as marks along the
 * bottom with their units.
 */
#ifndef MEDICATION_MANAGER_GLUCOSE_CHART_H
#define MEDICATION_MANAGER_GLUCOSE_CHART_H

#include <View.h>

#include "Tracker.h"

class GlucoseChart : public BView {
public:
							GlucoseChart();

	// What to draw. book must outlive the next Draw; the window keeps it.
			void			SetData(const dose::Book* book, int32_t period,
								int64_t fromTime, int64_t toTime,
								int32_t lowDeci, int32_t highDeci,
								bool mmol);

	virtual	void			Draw(BRect updateRect);
	virtual	void			FrameResized(float width, float height);
	virtual	BSize			MinSize();

private:
			float			_X(int64_t time) const;
			float			_Y(int32_t deci) const;
			int32_t			_TopDeci() const;
			void			_DrawBand();
			void			_DrawAxes();
			void			_DrawTimeLabels();
			void			_DrawReadings();
			void			_DrawDoses();
			void			_DrawEmpty();

			const dose::Book* fBook;
			int32_t			fPeriod;
			int64_t			fFrom;
			int64_t			fTo;
			int32_t			fLow;
			int32_t			fHigh;
			bool			fMmol;
			BRect			fPlot;
};

#endif	// MEDICATION_MANAGER_GLUCOSE_CHART_H
