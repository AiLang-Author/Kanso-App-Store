/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The Log tab: every dose taken, newest first. Take a dose of any
 * medication now, or remove a dose recorded by mistake.
 */
#ifndef PEPTIDE_DOSE_LOG_VIEW_H
#define PEPTIDE_DOSE_LOG_VIEW_H

#include <GroupView.h>

#include <vector>

#include "Tracker.h"

class BButton;
class BListView;
class BMenuField;
class TrackerHost;

class LogView : public BGroupView {
public:
							LogView(TrackerHost* host);

	virtual	void			AttachedToWindow();
	virtual	void			MessageReceived(BMessage* message);

			void			Refresh();

private:
			void			_RefreshMenu();
			void			_RefreshList();
			void			_TakeDose();
			void			_AskRemove();
			void			_Remove(int64_t doseId);

			TrackerHost*	fHost;
			int64_t			fMedId;
			std::vector<int64_t> fListIds;

			BMenuField*		fMedField;
			BButton*		fTake;
			BListView*		fList;
			BButton*		fRemove;
};

#endif	// PEPTIDE_DOSE_LOG_VIEW_H
