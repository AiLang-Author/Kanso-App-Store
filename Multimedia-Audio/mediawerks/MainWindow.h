#ifndef ARDOUR_UI_MAIN_WINDOW_H
#define ARDOUR_UI_MAIN_WINDOW_H

#include <MessageRunner.h>
#include <Window.h>
#include <deque>
#include <vector>

#include "Song.h"

struct EnginePlacement;
struct EngineWork;

class ArrangeView;
class BFilePanel;

// What an export writes. The first and last are engine_export()'s modes.
enum {
	kExportMix = 0,
	kExportClip = 1,
	kExportStems = 2
};
class BMenuBar;
class BMenu;
class BMenuItem;
class InspectorView;
class MixerView;
class TrackListView;
class TransportView;

struct EngineImport;

class MainWindow : public BWindow, public Studio {
public:
								MainWindow();
	virtual						~MainWindow();

	virtual	void				Show();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				FrameResized(float newWidth, float newHeight);
	virtual	bool				QuitRequested();

	virtual	Song&				GetSong();
	virtual	float				ScrollX() const;
	virtual	void				SetScrollX(float x);
	virtual	void				SetScrollY(float y);
			void				RevealTrack(int track);
			void				ZoomTo(float width, float scroll);
			void				ZoomToSpan(float start, float end);
			void				MarkMenu(BMenu* menu, bool haveClip);
	virtual	void				MenusBeginning();
	virtual	void				InvalidateSong();
	virtual	void				InvalidateArrange();
	virtual	void				InvalidateMixer();
	virtual	bool				IsPlaying() const;
	virtual	void				TogglePlay();
	virtual	void				Play();
	virtual	void				Pause();
	virtual	void				Stop();
	virtual	void				Rewind();
	virtual	void				Seek(int direction);
	virtual	void				GoToEnd();
	virtual	Drag&				GetDrag();
	virtual	void				EndDrag(BPoint screen);
	virtual	Hit					HitTest(BPoint screen) const;
	virtual	void				SetMixerHeight(float h);
	virtual	float				MixerHeight() const;
	virtual	bool				MixerOpen() const;
	virtual	void				SetMixerOpen(bool open);
	virtual	bool				MixerDetached() const;
	virtual	void				DetachMixer(BPoint origin);
	virtual	void				MoveDetachedMixer(BPoint origin);
	virtual	void				EndConsoleDrag(BPoint screen);
	virtual	void				AddTrack();
	virtual	void				PushUndo();
	virtual	void				Undo();
	virtual	void				Redo();
	virtual	bool				CanUndo() const;
	virtual	bool				CanRedo() const;
	virtual	void				CommitEdit();
	virtual	void				Cut();
	virtual	void				CombineClip(int index);
	virtual	void				AddAutoPoint(int track, float beat, float value,
									int kind = 0);
	virtual	void				BakeAutoShape(int shape, float start);
	virtual	void				PaintClip(int track, float beat);
			void				CopySelection();
			void				CutSelection();
			// beat < 0 pastes at the playhead. A right-click passes the
			// clicked beat so the clip lands there.
			void				PasteClipboard(float beat = -1.f);
			void				AdjustRegionGain(const char* action);

private:
			class				MixerWindow;

			void				BuildMenus();
			void				HandleMenuAction(const char* action,
									BMessage* message = NULL);
			void				ToggleRecordArm();
			void				SetEditRange(float start, float end);
			void				ApplyPunch(double start, double end, int on);
			void				SelectBetween(float start, float end);
			void				ToggleTracks(bool Track::*what,
									bool (*set)(const char* track, int on));
			template<class Edit>
			void				EditClips(Edit edit);
			template<class Work>
			void				EngineClips(Work work);
			void				SyncEngine();
			Song				Before();
			void				TakeClips(const Song& before);
			void				TakeMixer();
			void				HoldTimeline();
			void				TakePlaylists(const Song& before);
			void				FillPlaylistMenu(BMenu* menu);
	virtual	void				ShowPlaylistMenu(BPoint screen);
			void				MoveRangeEdge(bool startEdge, bool forward);
			void				Relayout();
			void				SyncPaint();
			void				AttachMixer();
			bool				DockContains(BPoint screen) const;
			void				KeepMixerInReach();
			void				Nudge(float direction);
			void				SetPlayhead(float beat, bool locate = true);
			void				ApplyEdit(const Song& before);
			void				MarkClean();
			void				SyncDirty();
			void				DeleteSelectedClip();
			void				ToggleInput();
			float				MenuHeight() const;
			void				UpdateTitle();
			void				RestartAudio();
			void				TellAudioProblem();
			void				NoteDirty();
			void				RemoveInsert(int index, int slot);
			void				ApplyHistory(const Song& state);
			void				ReloadRegionBeats();
			void				ApplyTimeline();
			void				ApplyLoop();
			void				ClearArrangement();
			void				InsertTracks(int position, int count,
									const char* name, int type,
									const char* instrument, int channels);
			// Queues files for the import thread. The window stays free, and
			// each clip appears when its file is ready. An empty track only
			// lists the files under Media.
			void				StartImport(const std::vector<BString>& files,
									const BString& track, float beat);
			bool				PlaceMidi(EngineImport* read,
									const char* path, const char* track,
									float beat);
			BString				AddTrackForFile(const char* path);
			void				DropFiles(const std::vector<BString>& files,
									const Hit& hit);
			void				NextImport();
			// Writes a mixdown (0) or stems (2) on a thread of its own.
			void				AskExport(int mode,
									const BString& region = BString(),
									const BString& clip = BString());
			void				ExportChosen(BMessage* message);
			void				StartExport(int mode, const BString& path,
									const char* region);
			// Long work on clips, on a thread. The window stays free, and the
			// result comes as one undo step.
			void				StartWork(EngineWork* work);
			void				FinishWork(BMessage* message);
			int					FindClip(const char* regionId) const;
			void				ShowProgress(const char* title,
									const BString& text);
			// Asks to save unsaved changes. False means stay here.
			bool				SaveFirst();
			// True, with an alert, while an import or export needs the session.
			bool				ImportBusy();
			void				AddMedia(const BString& path);
			void				AddPlacedClip(int track, float beat,
									const EnginePlacement& placed, int peakId = -2);
			int					SelectedAudioTrack();
			void				LoadArrangement(bool keep = false);
			void				ReloadKept();
			void				InvalidatePlayhead(float fromBeat, float toBeat);
			void				NotifyMidiNotes();
			void				NotifyMidiHead(bool follow);
			void				OpenSession(const char* name, const char* folder);
			void				ShowOpenPanel();
			void				ShowImportPanel();
			bool				ActivateDialog(BWindow* window);

			Song				fSong;
			Drag				fDrag;
			float				fScrollX;
			// What toggle-zoom goes back to. Width 0 is nothing yet.
			float				fLastZoom;
			float				fLastScroll;
			// Where the playhead was when playback began.
			float				fRollStart;
			bool				fAutoReturn;
			// This roll goes back when it stops, whatever Auto Return says.
			bool				fReturnOnce;
			float				fMixerHeight;
			bool				fMixerOpen;
			bool				fMixerDetached;
			struct ImportItem {
				BString			path;
				BString			track;
				float			beat;
				bool			newTrack;
			};
			// Files waiting for the import thread, which has one at a time.
			std::deque<ImportItem>	fImports;
			bool				fImporting;
			// The file being read gets an audio track of its own.
			bool				fImportNewTrack;
			BString				fImportFailed;
			BWindow*			fImportWindow;
			bool				fPlaying;
			bool				fShowTips;
			BMessageRunner*		fRunner;
			BMessageRunner*		fPluginRunner;
			BMessageRunner*		fBackupRunner;

			BMenuBar*			fMenu;
			BMenuItem*			fMixerItem;
			BMenuItem*			fTipsItem;
			TransportView*		fTransport;
			TrackListView*		fTracks;
			ArrangeView*		fArrange;
			InspectorView*		fInspector;
			MixerView*			fMixer;
			MixerWindow*		fMixerWindow;
			BView*				fSplit;

			BString				fSessionName;
			BString				fSessionFolder;
			bool				fDirty;
			bool				fSuspendUndo;
			size_t				fCleanUndo;
			bool				fCleanLost;
			std::vector<Song>	fUndo;
			std::vector<Song>	fRedo;
			BFilePanel*			fOpenPanel;
			BFilePanel*			fImportPanel;
			BFilePanel*			fExportPanel;
			BString				fExportFolder;
			BWindow*			fNewDialog;
			BWindow*			fRecentDialog;
			BWindow*			fSaveAsDialog;
			BWindow*			fPromptDialog;
			BWindow*			fAddDialog;
			BWindow*			fSongDialog;
			BWindow*			fOptionsDialog;
			BWindow*			fMidiDialog;
			int					fMidiTrack;
			int					fMidiKey;
			std::vector<char>	fMidiShown;
			BWindow*			fConnectionDialog;
			std::vector<Clip>	fClipboard;
			// The track of the clip clicked last when they were copied.
			int					fClipboardTrack;
			BMenu*				fPlaylistMenu;
			bool				fPunchOn;
			float				fPunchStart;
			float				fPunchEnd;
};

#endif
