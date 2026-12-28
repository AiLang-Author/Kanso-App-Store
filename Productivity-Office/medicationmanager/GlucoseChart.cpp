/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "GlucoseChart.h"

#include <InterfaceDefs.h>
#include <String.h>

#include "Format.h"

using namespace dose;

static const float kDotRadius = 3.0f;


// A blend of two system colors: amount 0 is a, 255 is b.
static rgb_color
Blend(rgb_color a, rgb_color b, int32 amount)
{
	rgb_color result;
	result.red = static_cast<uint8>((a.red * (255 - amount) + b.red * amount)
		/ 255);
	result.green = static_cast<uint8>((a.green * (255 - amount)
		+ b.green * amount) / 255);
	result.blue = static_cast<uint8>((a.blue * (255 - amount)
		+ b.blue * amount) / 255);
	result.alpha = 255;
	return result;
}


GlucoseChart::GlucoseChart()
	:
	BView("glucose_chart", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE
		| B_FRAME_EVENTS),
	fBook(NULL),
	fPeriod(kPeriodWeek),
	fFrom(0),
	fTo(1),
	fLow(kDefaultLowDeci),
	fHigh(kDefaultHighDeci),
	fMmol(false)
{
	SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
}


void
GlucoseChart::SetData(const Book* book, int32_t period, int64_t fromTime,
	int64_t toTime, int32_t lowDeci, int32_t highDeci, bool mmol)
{
	fBook = book;
	fPeriod = period;
	fFrom = fromTime;
	fTo = toTime > fromTime ? toTime : fromTime + 1;
	fLow = lowDeci;
	fHigh = highDeci;
	fMmol = mmol;
	Invalidate();
}


BSize
GlucoseChart::MinSize()
{
	return BSize(be_plain_font->StringWidth("m") * 40,
		be_plain_font->Size() * 12);
}


void
GlucoseChart::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	Invalidate();
}


// The highest value on the axis: room above the range and every reading.
int32_t
GlucoseChart::_TopDeci() const
{
	int32_t top = fHigh + fHigh / 4;
	if (fBook == NULL)
		return top;
	for (const Reading& reading : fBook->readings) {
		if (reading.time >= fFrom && reading.time < fTo
			&& reading.deciMgDl + 100 > top)
			top = reading.deciMgDl + 100;
	}
	return top;
}


float
GlucoseChart::_X(int64_t time) const
{
	const double share = static_cast<double>(time - fFrom)
		/ static_cast<double>(fTo - fFrom);
	return fPlot.left + static_cast<float>(share) * fPlot.Width();
}


float
GlucoseChart::_Y(int32_t deci) const
{
	const double share = static_cast<double>(deci) / _TopDeci();
	return fPlot.bottom - static_cast<float>(share) * fPlot.Height();
}


void
GlucoseChart::Draw(BRect)
{
	font_height height;
	GetFontHeight(&height);
	const float line = height.ascent + height.descent;
	const BRect bounds = Bounds();
	fPlot = bounds;
	fPlot.left += StringWidth("00.0") + 10.0f;
	fPlot.right -= 10.0f;
	fPlot.top += line / 2 + 4.0f;
	// Under the plot: a row for insulin marks, then the time labels.
	fPlot.bottom -= line * 2 + 12.0f;
	if (fPlot.Width() < 20.0f || fPlot.Height() < 20.0f)
		return;

	_DrawBand();
	_DrawAxes();
	_DrawTimeLabels();
	_DrawDoses();
	_DrawReadings();
	_DrawEmpty();
}


void
GlucoseChart::_DrawBand()
{
	const rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	SetHighColor(Blend(background, ui_color(B_SUCCESS_COLOR), 48));
	FillRect(BRect(fPlot.left, _Y(fHigh), fPlot.right, _Y(fLow)));
}


void
GlucoseChart::_DrawAxes()
{
	const rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
	const rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	SetHighColor(Blend(background, text, 64));
	const int32_t marks[] = { fLow, fHigh };
	for (int32_t deci : marks)
		StrokeLine(BPoint(fPlot.left, _Y(deci)), BPoint(fPlot.right, _Y(deci)));

	SetHighColor(Blend(background, text, 160));
	StrokeLine(fPlot.LeftBottom(), fPlot.RightBottom());
	StrokeLine(fPlot.LeftBottom(), fPlot.LeftTop());

	SetHighColor(text);
	SetLowColor(background);
	font_height height;
	GetFontHeight(&height);
	for (int32_t deci : marks) {
		char label[32];
		FormatGlucose(deci, fMmol, label, sizeof(label));
		DrawString(label, BPoint(fPlot.left - StringWidth(label) - 5.0f,
			_Y(deci) + height.ascent / 2 - 1.0f));
	}
}


void
GlucoseChart::_DrawTimeLabels()
{
	font_height height;
	GetFontHeight(&height);
	const float baseline = Bounds().bottom - height.descent - 2.0f;
	const rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
	const rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);

	if (fPeriod == kPeriodDay) {
		// Every 6 hours.
		for (int32 hour = 0; hour <= 24; hour += 6) {
			const int64_t time = fFrom + hour * 3600;
			char label[16];
			FormatMinute(hour == 24 ? 0 : hour * 60, label, sizeof(label));
			const float x = _X(time);
			SetHighColor(Blend(background, text, 64));
			StrokeLine(BPoint(x, fPlot.top), BPoint(x, fPlot.bottom));
			SetHighColor(text);
			DrawString(label, BPoint(x - StringWidth(label) / 2, baseline));
		}
		return;
	}

	// Each day of a week, or every seventh day of a month, by its date.
	const int64_t firstDay = LocalDay(fFrom);
	const int64_t lastDay = LocalDay(fTo - 1);
	const int64_t step = fPeriod == kPeriodMonth ? 7 : 1;
	for (int64_t day = firstDay; day <= lastDay + 1; day++) {
		const float x = _X(LocalMidnight(day));
		SetHighColor(Blend(background, text, 40));
		StrokeLine(BPoint(x, fPlot.top), BPoint(x, fPlot.bottom));
		if ((day - firstDay) % step != 0 || day > lastDay)
			continue;
		BString label;
		int64_t year;
		int32_t month;
		int32_t dayOfMonth;
		CivilFromDay(day, year, month, dayOfMonth);
		static const char* kNames[] = {
			"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
		};
		if (fPeriod == kPeriodWeek)
			label << kNames[Weekday(day)] << " ";
		label << month << "/" << dayOfMonth;
		SetHighColor(text);
		DrawString(label.String(), BPoint(x + 3.0f, baseline));
	}
}


// A sensor's readings as a line, broken where it has a gap; meter readings
// as dots, joined only when there is no sensor line. Out of range is the
// failure color.
void
GlucoseChart::_DrawReadings()
{
	if (fBook == NULL)
		return;
	const rgb_color normal = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	const rgb_color outside = ui_color(B_FAILURE_COLOR);
	// More than half an hour between sensor readings is a gap.
	const int64_t kGap = 30 * 60;

	bool anySensor = false;
	for (const Reading& reading : fBook->readings) {
		if (reading.tag == kTagSensor && reading.time >= fFrom
			&& reading.time < fTo) {
			anySensor = true;
			break;
		}
	}

	SetPenSize(2.0f);
	SetHighColor(normal);
	bool first = true;
	BPoint last;
	int64_t lastTime = 0;
	// Readings are kept oldest first.
	for (const Reading& reading : fBook->readings) {
		if (reading.time < fFrom || reading.time >= fTo)
			continue;
		if (anySensor && reading.tag != kTagSensor)
			continue;
		const BPoint point(_X(reading.time), _Y(reading.deciMgDl));
		const bool gap = anySensor && reading.time - lastTime > kGap;
		if (!first && !gap)
			StrokeLine(last, point);
		last = point;
		lastTime = reading.time;
		first = false;
	}
	SetPenSize(1.0f);

	for (const Reading& reading : fBook->readings) {
		if (reading.time < fFrom || reading.time >= fTo)
			continue;
		const bool inRange = reading.deciMgDl >= fLow
			&& reading.deciMgDl <= fHigh;
		if (reading.tag == kTagSensor) {
			// Out-of-range stretches of the line get their own color.
			if (!inRange) {
				SetHighColor(outside);
				FillEllipse(BPoint(_X(reading.time), _Y(reading.deciMgDl)),
					1.5f, 1.5f);
			}
			continue;
		}
		SetHighColor(inRange ? normal : outside);
		FillEllipse(BPoint(_X(reading.time), _Y(reading.deciMgDl)),
			kDotRadius, kDotRadius);
		if (anySensor) {
			// A meter dot on a sensor line gets a ring to stand out.
			SetHighColor(ui_color(B_DOCUMENT_TEXT_COLOR));
			StrokeEllipse(BPoint(_X(reading.time), _Y(reading.deciMgDl)),
				kDotRadius + 1.0f, kDotRadius + 1.0f);
		}
	}
}


void
GlucoseChart::_DrawDoses()
{
	if (fBook == NULL)
		return;
	font_height height;
	GetFontHeight(&height);
	const float top = fPlot.bottom + 4.0f;
	const float baseline = top + height.ascent + 4.0f;
	SetHighColor(ui_color(B_LINK_TEXT_COLOR));
	float lastLabelEnd = -1.0f;
	for (const Dose& dose : fBook->doses) {
		if (dose.time < fFrom || dose.time >= fTo)
			continue;
		const Med* med = FindMed(*fBook, dose.medId);
		if (med == NULL || med->kind != kInsulinMed)
			continue;
		const float x = _X(dose.time);
		FillTriangle(BPoint(x, top), BPoint(x - 4.0f, top + 7.0f),
			BPoint(x + 4.0f, top + 7.0f));
		BString units;
		AppendAmount(units, dose.amount);
		const float width = StringWidth(units.String());
		// Units that would overlap the last ones are left to the list.
		if (x + 6.0f > lastLabelEnd && x + 6.0f + width < Bounds().right) {
			DrawString(units.String(), BPoint(x + 6.0f, baseline));
			lastLabelEnd = x + 6.0f + width + 4.0f;
		}
	}
}


void
GlucoseChart::_DrawEmpty()
{
	if (fBook != NULL) {
		for (const Reading& reading : fBook->readings) {
			if (reading.time >= fFrom && reading.time < fTo)
				return;
		}
	}
	const char* text = "No glucose readings in this period.";
	SetHighColor(ui_color(B_DOCUMENT_TEXT_COLOR));
	DrawString(text, BPoint(fPlot.left + (fPlot.Width()
		- StringWidth(text)) / 2, fPlot.top + fPlot.Height() / 2));
}
