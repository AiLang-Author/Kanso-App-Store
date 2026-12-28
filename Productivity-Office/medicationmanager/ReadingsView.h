/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The Readings tab: record a glucose reading, see a day, week or month of
 * them as numbers and as a chart with insulin doses, and export every
 * dose and reading as CSV.
 */
#ifndef MEDICATION_MANAGER_READINGS_VIEW_H
#define MEDICATION_MANAGER_READINGS_VIEW_H

#include <GroupView.h>

#include <vector>

#include "Tracker.h"

class BButton;
class BFilePanel;
class BListView;
class BMenuField;
class BStringView;
class BTextControl;
class BTextView;
class GlucoseChart;
class TrackerHost;

class ReadingsView : public BGroupView {
public:
							ReadingsView(TrackerHost* host,
								const BMessage& settings);
	virtual					~ReadingsView();

	virtual	void			AttachedToWindow();
	virtual	void			MessageReceived(BMessage* message);

			void			Refresh();
			void			SaveTo(BMessage& settings) const;

private:
			void			_BuildLayout();
			void			_Restore(const BMessage& settings);
			void			_Record();
			void			_ApplyRange();
			void			_SetUnits(bool mmol);
			void			_SetPeriod(int32 period);
			void			_Move(int32 steps);
			void			_Times(int64_t& from, int64_t& to) const;
			void			_ShowStats(int64_t from, int64_t to);
			void			_ShowList(int64_t from, int64_t to);
			void			_ShowRangeFields();
			void			_AskRemove();
			void			_Remove(int64_t readingId);
			void			_AskExport();
			void			_Export(BMessage* message);
			void			_AskImport();
			void			_Import(BMessage* message);
			void			_AppendSensorDay(int64_t day, int64_t from,
								int64_t to);

			TrackerHost*	fHost;
			bool			fMmol;
			int32_t			fLow;
			int32_t			fHigh;
			int32			fPeriod;
			int64_t			fFirstDay;
			int32			fTag;
			std::vector<int64_t> fListIds;
			BFilePanel*		fSavePanel;
			BFilePanel*		fOpenPanel;

			BTextControl*	fValue;
			BStringView*	fUnitLabel;
			BMenuField*		fTagField;
			BTextControl*	fWhen;
			BTextControl*	fNote;
			BButton*		fRecord;

			BMenuField*		fPeriodField;
			BButton*		fEarlier;
			BButton*		fToday;
			BButton*		fLater;
			BStringView*	fRangeLabel;
			BMenuField*		fUnitsField;
			BTextControl*	fLowField;
			BTextControl*	fHighField;

			BTextView*		fStats;
			GlucoseChart*	fChart;
			BListView*		fList;
			BButton*		fRemove;
			BButton*		fExport;
			BButton*		fImport;
};

#endif	// MEDICATION_MANAGER_READINGS_VIEW_H
