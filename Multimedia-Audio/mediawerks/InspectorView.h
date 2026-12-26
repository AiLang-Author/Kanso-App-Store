#ifndef ARDOUR_UI_INSPECTOR_H
#define ARDOUR_UI_INSPECTOR_H

#include <View.h>
#include <set>
#include <string>
#include <vector>

#include "Song.h"

class BBitmap;

enum {
	kTabInstruments = 0,
	kTabEffects,
	kTabLoops,
	kTabFiles
};

struct BrowserRow {
	int			folder;
	// Full path of a file row, or NULL. Points into the view or the song.
	const char*	path;
	int			depth;
	int			effect;
	bool		audio;
	const char*	name;
};

class InspectorView : public BView {
public:
								InspectorView(Studio* studio);
	virtual						~InspectorView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* message);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				FrameResized(float width, float height);

			Hit					HitAt(BPoint where) const;
			void				ShowFiles();
			// Reads Files, Samples, Stems and the mixdowns again.
			void				RescanFolders();

private:
			BRect				TabRect(int tab) const;
			float				ListTop() const;
			void				BuildRows(std::vector<BrowserRow>& rows) const;
			void				ScanFolder(int folder);
			void				BuildSessionRows(std::vector<BrowserRow>& rows) const;
			int					RowAt(BPoint where) const;
			bool				FolderOpen(const BrowserRow& row) const;
			void				PushDisk(std::vector<BrowserRow>& rows,
									int folder) const;
			float				MaxScroll(int count) const;
			float				ListRight(float maxScroll) const;
			BRect				ScrollbarRect() const;
			BRect				ThumbRect(float maxScroll) const;
			void				ClampScroll();
			void				PaintInspector();
			bool				PrepareBuffer(BRect bounds);

			Studio*				fStudio;
			BView*				fDraw;
			BBitmap*			fBuffer;
			BView*				fBufferView;
			int					fTab;
			bool				fFolderOpen[11];
			bool				fPoolOpen[kFolderCount];
			bool				fRootOpen;
			// What is on the disk, for the folders that list a disk folder.
			std::vector<PoolItem>	fOnDisk[kFolderCount];
			// Paths of the disk folders that are open.
			std::set<std::string>	fOpenDirs;
			bool				fDragShown;
			float				fScroll;
			bool				fScrolling;
			float				fScrollGrab;
			float				fScrollY;
};

#endif
