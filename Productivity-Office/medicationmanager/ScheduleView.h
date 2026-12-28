/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The Schedule tab: what is due each day of a day, week or month, what
 * was taken, and the totals for the period in doses, units, mg and vials.
 */
#ifndef PEPTIDE_DOSE_SCHEDULE_VIEW_H
#define PEPTIDE_DOSE_SCHEDULE_VIEW_H

#include <GroupView.h>
#include <String.h>

#include <vector>

#include "Tracker.h"

class BButton;
class BMenuField;
class BStringView;
class BTextView;
class TrackerHost;

class ScheduleView : public BGroupView {
public:
	enum Period {
		kDay = 0,
		kWeek = 1,
		kMonth = 2
	};

							ScheduleView(TrackerHost* host);

	virtual	void			AttachedToWindow();
	virtual	void			MessageReceived(BMessage* message);
	virtual	void			Pulse();

			void			Refresh();
			int32			CurrentPeriod() const { return fPeriod; }
			void			SetPeriod(int32 period);

private:
	struct Bold {
		int32	start;
		int32	end;
	};

			void			_GoToday();
			void			_Move(int32 steps);
			void			_Range(int64_t& from, int64_t& to) const;
			void			_AppendBold(BString& text, const BString& part);
			void			_AppendDay(BString& text, int64_t day,
								int64_t today);
			void			_AppendLow(BString& text, int64_t today);
			void			_AppendTotals(BString& text, int64_t from,
								int64_t to);
			void			_Show(const BString& text);

			TrackerHost*	fHost;
			int32			fPeriod;
			int64_t			fFirstDay;
			int64_t			fShownToday;
			std::vector<Bold> fBold;

			BMenuField*		fPeriodField;
			BButton*		fEarlier;
			BButton*		fToday;
			BButton*		fLater;
			BStringView*	fRangeLabel;
			BTextView*		fText;
};

#endif	// PEPTIDE_DOSE_SCHEDULE_VIEW_H
