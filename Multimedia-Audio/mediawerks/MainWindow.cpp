#include "MainWindow.h"
#include "Options.h"
#include "Paths.h"

#include <Alert.h>
#include <AppDefs.h>
#include <Button.h>
#include <MessageRunner.h>
#include <OS.h>
#include <StatusBar.h>
#include <Application.h>
#include <Entry.h>
#include <FilePanel.h>
#include <InterfaceDefs.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Node.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <Invoker.h>
#include <PopUpMenu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ArrangeView.h"
#include "Commands.h"
#include "Dialogs.h"
#include "Engine.h"
#include "FaderScale.h"
#include "Peaks.h"
#include "PluginHost.h"
#include "SetupWindows.h"
#include "InspectorView.h"
#include "MixerView.h"
#include "TrackListView.h"
#include "TransportView.h"
#include "Ui.h"

// 0 refused, 1 already a MIDI track, 2 an empty audio track was replaced.
// A route that still holds audio is left alone.
static int
prepare_midi_track(Track& track)
{
	int made = engine_ensure_midi_track(track.name.String());
	if (made == 0)
		return 0;
	track.midi = true;
	if (made == 2) {
		track.send[0] = "";
		track.send[1] = "";
		track.channels = 0;
	}
	return made;
}

class MainWindow::MixerWindow : public BWindow {
public:
	// Each monitor is a workspace with coordinates of its own. Without the
	// main window's, this one opens where the pointer is by then.
	MixerWindow(BRect frame, MixerView* mixer, BWindow* main)
		:
		BWindow(frame, "Console", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS,
			main->Workspaces()),
		fMixer(mixer),
		fMain(main),
		fAllowQuit(false)
	{
		SetSizeLimits(320, 4096, 180, 4096);
		AddChild(mixer);
		mixer->MoveTo(0, 0);
		mixer->ResizeTo(Bounds().Width(), Bounds().Height());
	}

	void AllowQuit()
	{
		fAllowQuit = true;
	}

	void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgInvalidate) {
			if (HasMixer())
				fMixer->Invalidate();
			return;
		}
		if (message->what == kMsgMeters) {
			if (HasMixer())
				fMixer->PumpMeters();
			return;
		}
		if (message->what == kMsgAttachMixer) {
			if (fMain != NULL)
				fMain->PostMessage(kMsgAttachMixer);
			return;
		}
		// The menu of an effect is aimed at the window the mixer is in.
		if (message->what == kMsgRemoveInsert
			|| message->what == kMsgSetSideInput) {
			if (fMain != NULL)
				fMain->PostMessage(message);
			return;
		}
		BWindow::MessageReceived(message);
	}

	bool QuitRequested()
	{
		if (fAllowQuit)
			return true;
		if (fMain != NULL)
			fMain->PostMessage(kMsgAttachMixer);
		return false;
	}

	void FrameResized(float newWidth, float newHeight)
	{
		if (HasMixer())
			fMixer->ResizeTo(newWidth, newHeight);
		BWindow::FrameResized(newWidth, newHeight);
	}

private:
	// Messages can still wait here after the mixer went back to the main
	// window. It belongs to that window's thread then.
	bool HasMixer() const
	{
		return fMixer != NULL && fMixer->Window() == this;
	}

	MixerView*	fMixer;
	BWindow*	fMain;
	bool		fAllowQuit;
};

static BString
leaf_name(const BString& path)
{
	BString leaf(path);
	int32 slash = leaf.FindLast('/');
	if (slash >= 0)
		leaf.Remove(0, slash + 1);
	return leaf;
}

class SplitterView : public BView {
public:
	SplitterView(Studio* studio)
		:
		BView(BRect(0, 0, 10, 6), "split", B_FOLLOW_NONE, B_WILL_DRAW),
		fStudio(studio),
		fStart(0),
		fOrigin(0)
	{
		SetViewColor(ui_rgb(46, 46, 54));
	}

	void MouseDown(BPoint where)
	{
		SetMouseEventMask(B_POINTER_EVENTS);
		fStart = fStudio->MixerHeight();
		fOrigin = ConvertToScreen(where).y;
		fStudio->GetDrag().kind = kDragSplit;
		fStudio->GetDrag().moved = true;
	}

	void MouseMoved(BPoint where, uint32 transit, const BMessage* message)
	{
		(void)transit;
		(void)message;
		if (fStudio->GetDrag().kind != kDragSplit)
			return;
		float y = ConvertToScreen(where).y;
		fStudio->SetMixerHeight(fStart + (fOrigin - y));
	}

	void MouseUp(BPoint where)
	{
		fStudio->EndDrag(ConvertToScreen(where));
	}

	void Draw(BRect updateRect)
	{
		(void)updateRect;
		SetHighColor(ui_rgb(90, 90, 100));
		float y = Bounds().Height() / 2.f;
		StrokeLine(BPoint(12, y), BPoint(Bounds().Width() - 12, y));
	}

private:
	Studio*	fStudio;
	float	fStart;
	float	fOrigin;
};

// command is the prototype behavior. action is Ardour's action name.
// Every action needs a handler: check-menus.sh stops the build without one.
static BMenuItem*
add_action(BMenu* menu, const char* label, const char* action, uint32 command,
	char shortcut = 0, uint32 modifiers = B_COMMAND_KEY)
{
	BMessage* message = new BMessage(command);
	message->AddString("action", action);
	BMenuItem* item = new BMenuItem(label, message, shortcut, modifiers);
	menu->AddItem(item);
	return item;
}

static void
set_menu_targets(BMenu* menu, BHandler* target)
{
	menu->SetTargetForItems(target);
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenu* sub = menu->SubmenuAt(i);
		if (sub != NULL)
			set_menu_targets(sub, target);
	}
}

static BString
parent_folder(const BString& folder)
{
	BPath path(folder.String());
	BPath parent;
	if (path.InitCheck() == B_OK && path.GetParent(&parent) == B_OK
		&& parent.Path() != NULL)
		return parent.Path();
	return folder;
}

class SessionRefFilter : public BRefFilter {
public:
	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos* stat,
		const char* mimeType)
	{
		(void)stat;
		(void)mimeType;
		if (node != NULL && node->IsDirectory())
			return true;
		if (ref == NULL || ref->name == NULL)
			return false;
		size_t n = strlen(ref->name);
		return n > 7 && strcmp(ref->name + n - 7, ".ardour") == 0;
	}
};

MainWindow::MainWindow()
	:
	BWindow(BRect(40, 24, 1320, 704), "test - MediaWerks",
		B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS),
	fScrollX(0),
	fLastZoom(0),
	fLastScroll(0),
	fRollStart(0),
	fAutoReturn(false),
	fReturnOnce(false),
	fMixerHeight(230),
	fMixerOpen(true),
	fMixerDetached(false),
	fImporting(false),
	fImportNewTrack(false),
	fImportWindow(NULL),
	fPlaying(false),
	fShowTips(true),
	fRunner(NULL),
	fPluginRunner(NULL),
	fBackupRunner(NULL),
	fMenu(NULL),
	fMixerItem(NULL),
	fTipsItem(NULL),
	fTransport(NULL),
	fTracks(NULL),
	fArrange(NULL),
	fInspector(NULL),
	fMixer(NULL),
	fMixerWindow(NULL),
	fSplit(NULL),
	fSessionName("Untitled"),
	fSessionFolder((paths().projects + "/Untitled").c_str()),
	fDirty(false),
	fSuspendUndo(false),
	fCleanUndo(0),
	fCleanLost(false),
	fOpenPanel(NULL),
	fImportPanel(NULL),
	fExportPanel(NULL),
	fNewDialog(NULL),
	fRecentDialog(NULL),
	fSaveAsDialog(NULL),
	fPromptDialog(NULL),
	fAddDialog(NULL),
	fSongDialog(NULL),
	fOptionsDialog(NULL),
	fMidiDialog(NULL),
	fMidiTrack(-1),
	fMidiKey(0),
	fConnectionDialog(NULL),
	fClipboardTrack(0),
	fPlaylistMenu(NULL),
	fPunchOn(false),
	fPunchStart(0),
	fPunchEnd(0)
{
	// BLooperList::AddLooper() already holds the lock for this thread.
	// A second Lock() is nested, and BWindow::Run() only unlocks once, so
	// the window thread blocks forever and never draws.
	if (!IsLocked())
		fprintf(stderr, "ardour-ui: window was not locked\n");

	BScreen screen;
	if (screen.IsValid()) {
		BRect desk = screen.Frame();
		float width = desk.Width() - 70;
		float height = desk.Height() - 96;
		if (width > 1320)
			width = 1320;
		if (height > 740)
			height = 740;
		if (width < 900)
			width = desk.Width() > 30 ? desk.Width() - 16 : 900;
		if (height < 520)
			height = desk.Height() > 40 ? desk.Height() - 36 : 520;
		ResizeTo(width, height);
		MoveTo(24, 28);
	}

	fMenu = new BMenuBar(BRect(0, 0, 100, 20), "menu");
	BuildMenus();
	AddChild(fMenu);

	fTransport = new TransportView(this);
	fTracks = new TrackListView(this);
	fArrange = new ArrangeView(this);
	fInspector = new InspectorView(this);
	fSplit = new SplitterView(this);
	fMixer = new MixerView(this);
	AddChild(fTransport);
	AddChild(fTracks);
	AddChild(fArrange);
	AddChild(fInspector);
	AddChild(fSplit);
	AddChild(fMixer);

	BMessage plug(kMsgPluginPump);
	fPluginRunner = new BMessageRunner(BMessenger(this), &plug, 40000);
	if (fPluginRunner->InitCheck() != B_OK) {
		delete fPluginRunner;
		fPluginRunner = NULL;
	}
	BMessage backup(kMsgBackup);
	fBackupRunner = new BMessageRunner(BMessenger(this), &backup, 120000000);
}

MainWindow::~MainWindow()
{
	plugin_editors_shutdown();
	delete fPluginRunner;
	fPluginRunner = NULL;
	delete fBackupRunner;
	fBackupRunner = NULL;
	delete fRunner;
	fRunner = NULL;
	delete fOpenPanel;
	delete fImportPanel;
	delete fExportPanel;
	be_app->PostMessage(kMsgWindowGone);
}

static bool
snap_action(const char* action, const Song& song, float* out)
{
	if (action == NULL || out == NULL)
		return false;
	float bar = song.beatsPerBar > 0 ? (float)song.beatsPerBar : 4.f;
	if (strcmp(action, "grid-type-none") == 0)
		*out = 0;
	else if (strcmp(action, "grid-type-bar") == 0)
		*out = bar;
	else if (strcmp(action, "grid-type-beat") == 0)
		*out = 1.f;
	else if (strcmp(action, "grid-type-halves") == 0)
		*out = 0.5f;
	else if (strcmp(action, "grid-type-quarters") == 0)
		*out = 0.25f;
	else if (strcmp(action, "grid-type-eighths") == 0)
		*out = 0.125f;
	else if (strcmp(action, "grid-type-asixteenthbeat") == 0)
		*out = 0.0625f;
	else if (strcmp(action, "grid-type-thirtyseconds") == 0)
		*out = 0.03125f;
	else if (strcmp(action, "grid-type-thirds") == 0)
		*out = 1.f / 3.f;
	else if (strcmp(action, "grid-type-sixths") == 0)
		*out = 1.f / 6.f;
	else if (strcmp(action, "grid-type-twelfths") == 0)
		*out = 1.f / 12.f;
	else if (strcmp(action, "grid-type-twentyfourths") == 0)
		*out = 1.f / 24.f;
	else if (strcmp(action, "grid-type-fifths") == 0)
		*out = 0.2f;
	else if (strcmp(action, "grid-type-tenths") == 0)
		*out = 0.1f;
	else if (strcmp(action, "grid-type-twentieths") == 0)
		*out = 0.05f;
	else if (strcmp(action, "grid-type-sevenths") == 0)
		*out = 1.f / 7.f;
	else if (strcmp(action, "grid-type-fourteenths") == 0)
		*out = 1.f / 14.f;
	else if (strcmp(action, "grid-type-twentyeighths") == 0)
		*out = 1.f / 28.f;
	else if (strcmp(action, "grid-type-timecode") == 0
		|| strcmp(action, "grid-type-minsec") == 0
		|| strcmp(action, "grid-type-cdframe") == 0) {
		float bpm = song.bpm > 1.f ? song.bpm : 120.f;
		if (strcmp(action, "grid-type-timecode") == 0) {
			*out = bpm / 60.f / 30.f;
			fprintf(stderr, "arrange: clock timecode\n");
		} else if (strcmp(action, "grid-type-minsec") == 0) {
			*out = bpm / 60.f;
			fprintf(stderr, "arrange: clock minsec\n");
		} else {
			*out = bpm / 60.f / 75.f;
			fprintf(stderr, "arrange: clock cdframe\n");
		}
	} else if (strcmp(action, "set-global-quantization-1-bar") == 0)
		*out = bar;
	else if (strcmp(action, "set-global-quantization-quarter-note") == 0)
		*out = 1.f;
	else if (strcmp(action, "set-global-quantization-eighth-note") == 0)
		*out = 0.5f;
	else if (strcmp(action, "set-global-quantization-sixteenth-note") == 0)
		*out = 0.25f;
	else if (strcmp(action, "set-global-quantization-thirtysecond-note") == 0)
		*out = 0.125f;
	else if (strcmp(action, "set-global-quantization-sixtyfourth-note") == 0)
		*out = 0.0625f;
	else if (strcmp(action, "set-global-quantization-onetwentyeighth-note") == 0)
		*out = 0.03125f;
	else
		return false;
	return true;
}

// FindFloat() writes 0 when the field is missing, so a default needs this.
static float
message_beat(const BMessage* message, float missing)
{
	float beat = 0;
	if (message == NULL || message->FindFloat("beat", &beat) != B_OK)
		return missing;
	return beat;
}

// Low enough for an hour of music in one window.
static float
clamp_zoom(float width)
{
	return ui_clampf(width, 0.1f, 64.f);
}

// A command for a clip must not reach one on a track that is no longer
// selected.
static void
drop_other_clip(Song& song)
{
	if (song.selectedClip >= 0 && song.selectedClip < (int)song.clips.size()
		&& song.clips[(size_t)song.selectedClip].track != song.selectedTrack)
		song.selectedClip = -1;
}

static bool
clip_extents(const Song& song, float* start, float* end)
{
	for (size_t i = 0; i < song.clips.size(); i++) {
		const Clip& clip = song.clips[i];
		if (i == 0 || clip.startBeat < *start)
			*start = clip.startBeat;
		if (i == 0 || clip.startBeat + clip.lengthBeats > *end)
			*end = clip.startBeat + clip.lengthBeats;
	}
	return !song.clips.empty();
}

static void
open_page(const char* address)
{
	char* argv[] = { const_cast<char*>(address), NULL };
	status_t status = be_roster->Launch("application/x-vnd.Be.URL.https", 1,
		argv);
	if (status != B_OK && status != B_ALREADY_RUNNING)
		status = be_roster->Launch("text/html", 1, argv);
	if (status == B_OK || status == B_ALREADY_RUNNING)
		return;
	BString text("No web browser could be opened. The page is at\n\n");
	text << address;
	(new BAlert("Help", text.String(), "OK"))->Go(NULL);
}

// Menu items that need a number or a name before they can work.
struct AskFirst {
	const char*	action;
	const char*	title;
	const char*	prompt;
	const char*	initial;
	float		low;
	float		high;
};

static const AskFirst kAskFirst[] = {
	{ "rename-region", "Rename Region", "New name:", NULL, 0, 0 },
	{ "rename-track", "Rename Track", "New name:", NULL, 0, 0 },
	{ "rename-playlist", "Rename Playlist", "New name:", NULL, 0, 0 },
	{ "pitch-shift-region", "Pitch Shift",
		"Semitones, up or down (-24 to 24):", "1", -24, 24 },
	{ "transpose-region", "Transpose",
		"Semitones, up or down (-48 to 48):", "1", -48, 48 },
	{ "insert-patch-change", "Insert Patch Change",
		"Program number (1 to 128):", "1", 1, 128 },
	{ "multi-duplicate-region", "Multi-Duplicate",
		"Number of copies (1 to 32):", "3", 1, 32 },
	{ "set-fade-in-length", "Set Fade Lengths",
		"Length of the fade in and the fade out, in beats:", "0.25", 0.05f, 64 }
};

static void
tell_audio(const char* what)
{
	(new BAlert("Audio", what, "OK", NULL, NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT))->Go(NULL);
	fprintf(stderr, "ui: told: %s\n", what);
}

static void
start_roll_runner(MainWindow* window, BMessageRunner** runner, bool* playing,
	TransportView* transport, Song& song)
{
	*playing = true;
	plugin_sync_transport(true, song);
	if (*runner == NULL) {
		BMessage tick(kMsgTick);
		*runner = new BMessageRunner(BMessenger(window), &tick, 50000);
		if ((*runner)->InitCheck() != B_OK) {
			delete *runner;
			*runner = NULL;
			*playing = false;
		}
	}
	if (transport != NULL)
		transport->InvalidateRoll();
}

static void
reload_marks(Song& song)
{
	song.marks.clear();
	if (!engine_ok())
		return;
	int count = engine_mark_count();
	for (int i = 0; i < count; i++) {
		EngineMark item;
		if (!engine_mark(i, &item))
			continue;
		Mark mark;
		mark.name = item.name;
		mark.beat = item.beat;
		song.marks.push_back(mark);
	}
}

static float
grid_at(const Song& song, int index)
{
	float bar = song.beatsPerBar > 0 ? (float)song.beatsPerBar : 4.f;
	static const float kFine[] = {
		1.f, 0.5f, 0.25f, 0.125f, 0.0625f, 0.03125f,
		1.f / 3.f, 1.f / 6.f, 1.f / 12.f, 1.f / 24.f,
		0.2f, 0.1f, 0.05f,
		1.f / 7.f, 1.f / 14.f, 1.f / 28.f
	};
	const int count = (int)(sizeof(kFine) / sizeof(kFine[0]));
	if (index <= 0)
		return 0;
	if (index == 1)
		return bar;
	int fine = index - 2;
	if (fine < 0 || fine >= count)
		return bar;
	return kFine[fine];
}

static int
grid_index(const Song& song)
{
	float bar = song.beatsPerBar > 0 ? (float)song.beatsPerBar : 4.f;
	if (song.snapBeats <= 0.001f)
		return 0;
	if (fabsf(song.snapBeats - bar) < 0.01f)
		return 1;
	for (int i = 2; i < 18; i++) {
		if (fabsf(song.snapBeats - grid_at(song, i)) < 0.01f)
			return i;
	}
	return 1;
}

static int
neighbor_clip(const Song& song, int index, bool next)
{
	if (index < 0 || index >= (int)song.clips.size())
		return -1;
	const Clip& clip = song.clips[(size_t)index];
	float mine = clip.startBeat + clip.lengthBeats;
	int best = -1;
	float bestAt = 0;
	for (int i = 0; i < (int)song.clips.size(); i++) {
		if (i == index || song.clips[(size_t)i].track != clip.track)
			continue;
		const Clip& other = song.clips[(size_t)i];
		float end = other.startBeat + other.lengthBeats;
		if (next) {
			// It may overlap this clip or start after a gap.
			if (other.startBeat < clip.startBeat + 0.01f)
				continue;
			if (best < 0 || other.startBeat < bestAt) {
				best = i;
				bestAt = other.startBeat;
			}
		} else if (other.startBeat <= clip.startBeat && end < mine - 0.01f
			&& (best < 0 || end > bestAt)) {
			best = i;
			bestAt = end;
		}
	}
	return best;
}

static bool
trim_clip_to(Song& song, int index, float start, float end)
{
	if (index < 0 || index >= (int)song.clips.size())
		return false;
	if (start > end) {
		float swap = start;
		start = end;
		end = swap;
	}
	const Clip& clip = song.clips[(size_t)index];
	float clipEnd = clip.startBeat + clip.lengthBeats;
	if (clipEnd <= start + 0.001f || clip.startBeat >= end - 0.001f)
		return false;
	bool changed = false;
	if (clip.startBeat < start - 0.001f)
		changed = song.TrimStart(index, start) || changed;
	clipEnd = song.clips[(size_t)index].startBeat
		+ song.clips[(size_t)index].lengthBeats;
	if (clipEnd > end + 0.001f)
		changed = song.TrimEnd(index, end) || changed;
	return changed;
}

// Turns the switch of the track clicked last, and sets the other selected
// tracks to the same.
void
MainWindow::ToggleTracks(bool Track::*what,
	bool (*set)(const char* track, int on))
{
	int last = fSong.selectedTrack;
	if (last < 0 || last >= (int)fSong.tracks.size())
		return;
	bool on = !(fSong.tracks[(size_t)last].*what);
	std::vector<int> which = fSong.SelectedTracks();
	for (size_t i = 0; i < which.size(); i++) {
		Track& track = fSong.tracks[(size_t)which[i]];
		if (track.*what != on && set(track.name.String(), on ? 1 : 0))
			track.*what = on;
	}
	InvalidateSong();
}

void
MainWindow::ToggleRecordArm()
{
	ToggleTracks(&Track::rec, engine_set_rec);
}

void
MainWindow::SetEditRange(float start, float end)
{
	if (start > end) {
		float swap = start;
		start = end;
		end = swap;
	}
	if (end - start < 0.01f)
		return;
	fSong.rangeOn = true;
	fSong.rangeStart = start;
	fSong.rangeEnd = end;
	fprintf(stderr, "ui: range %.2f %.2f\n", start, end);
	InvalidateArrange();
}

void
MainWindow::ApplyPunch(double start, double end, int on)
{
	if (end < start) {
		double swap = start;
		start = end;
		end = swap;
	}
	if (on && end - start < 0.05)
		return;
	if (!engine_set_punch(start, end, on))
		return;
	fPunchOn = on != 0;
	if (on) {
		fPunchStart = (float)start;
		fPunchEnd = (float)end;
	}
}

// Selects every clip that touches the span, on all tracks.
void
MainWindow::SelectBetween(float start, float end)
{
	std::vector<int> which;
	for (int i = 0; i < (int)fSong.clips.size(); i++) {
		const Clip& clip = fSong.clips[(size_t)i];
		if (clip.startBeat + clip.lengthBeats > start + 0.001f
			&& clip.startBeat < end - 0.001f)
			which.push_back(i);
	}
	fSong.PickClips(which);
	fprintf(stderr, "ui: select %d clips\n", (int)which.size());
	InvalidateSong();
}

// Does edit to each selected clip and keeps it all as one undo step. edit
// must not add or remove clips.
template<class Edit>
void
MainWindow::EditClips(Edit edit)
{
	Song before = fSong;
	std::vector<int> which = fSong.SelectedClips();
	bool changed = false;
	for (size_t i = 0; i < which.size(); i++)
		changed = edit(which[i]) || changed;
	if (changed)
		ApplyEdit(before);
}

// Does work in the engine to each selected clip, then reads the result.
template<class Work>
void
MainWindow::EngineClips(Work work)
{
	std::vector<int> which = fSong.SelectedClips();
	std::vector<BString> ids;
	for (size_t i = 0; i < which.size(); i++)
		ids.push_back(fSong.clips[(size_t)which[i]].regionId);
	Song before = Before();
	bool changed = false;
	for (size_t i = 0; i < ids.size(); i++)
		changed = work(ids[i].String()) || changed;
	if (changed)
		TakeClips(before);
}

static int track_named(const Song& song, const char* name);

// The song as it is, for an edit the engine makes by itself. End the edit
// with TakeClips().
Song
MainWindow::Before()
{
	fSong.held = engine_hold();
	return fSong;
}

static bool
same_clips(const Song& a, const Song& b)
{
	if (a.clips.size() != b.clips.size())
		return false;
	for (size_t i = 0; i < a.clips.size(); i++) {
		const Clip& one = a.clips[i];
		size_t j = 0;
		while (j < b.clips.size() && b.clips[j].regionId != one.regionId)
			j++;
		if (j == b.clips.size())
			return false;
		const Clip& two = b.clips[j];
		if (one.track != two.track || one.muted != two.muted
			|| fabsf(one.startBeat - two.startBeat) > 0.0005f
			|| fabsf(one.lengthBeats - two.lengthBeats) > 0.0005f
			|| fabsf(one.offsetBeats - two.offsetBeats) > 0.0005f)
			return false;
	}
	return true;
}

static bool
same_autos(const Song& a, const Song& b)
{
	if (a.autos.size() != b.autos.size())
		return false;
	for (size_t i = 0; i < a.autos.size(); i++) {
		const AutoPoint& one = a.autos[i];
		const AutoPoint& two = b.autos[i];
		if (!one.SameLane(two) || fabsf(one.beat - two.beat) > 0.0005f
			|| fabsf(one.value - two.value) > 0.0005f)
			return false;
	}
	return true;
}

static bool
same_tracks(const Song& a, const Song& b)
{
	if (a.tracks.size() != b.tracks.size())
		return false;
	for (size_t i = 0; i < a.tracks.size(); i++) {
		if (a.tracks[i].key != b.tracks[i].key
			|| a.tracks[i].name != b.tracks[i].name
			|| a.tracks[i].midi != b.tracks[i].midi
			|| a.tracks[i].playlistName != b.tracks[i].playlistName)
			return false;
	}
	return true;
}

// After the engine changed something by itself: read it all again, and make
// one undo step if anything is different.
void
MainWindow::TakeClips(const Song& before)
{
	std::shared_ptr<const EngineTimeline> timeline = fSong.timeline;
	ReloadKept();
	fSong.timeline = timeline;
	if (!same_tracks(before, fSong) || before.timeline != fSong.timeline || !same_clips(before, fSong)
		|| !same_autos(before, fSong)
		|| !engine_held_same(before.held, fSong.held))
		ApplyEdit(before);
}

// Undo and redo leave the mixer as it is, so show what the engine has.
void
MainWindow::TakeMixer()
{
	for (int i = 0; i < engine_track_count(); i++) {
		EngineTrack info;
		EngineStrip strip;
		if (!engine_track(i, &info) || !engine_strip(i, &strip))
			continue;
		for (size_t k = 0; k < fSong.tracks.size(); k++) {
			Track& track = fSong.tracks[k];
			if (track.key != info.key)
				continue;
			track.fader = strip.fader;
			track.pan = strip.pan;
			track.mute = strip.mute != 0;
			track.solo = strip.solo != 0;
			track.rec = strip.rec != 0;
			track.input = strip.input != 0;
			for (int slot = 0; slot < 2; slot++)
				track.send[slot] = info.send[slot];
			char wired[96];
			wired[0] = '\0';
			engine_output_label(track.name.String(), wired,
				(int)sizeof(wired));
			track.output = wired[0] != '\0' ? wired : "Master";
		}
	}
	EngineStrip master;
	if (fSong.hasMaster && engine_master(&master)) {
		fSong.master.fader = master.fader;
		fSong.master.pan = master.pan;
		fSong.master.mute = master.mute != 0;
		fSong.master.solo = master.solo != 0;
	}
}

// The timeline of the song now, for the song and every step that shares it.
void
MainWindow::HoldTimeline()
{
	std::shared_ptr<const EngineTimeline> was = fSong.timeline;
	fSong.timeline = engine_hold_timeline();
	for (size_t i = 0; i < fUndo.size(); i++) {
		if (fUndo[i].timeline == was)
			fUndo[i].timeline = fSong.timeline;
	}
	for (size_t i = 0; i < fRedo.size(); i++) {
		if (fRedo[i].timeline == was)
			fRedo[i].timeline = fSong.timeline;
	}
}

void
MainWindow::MoveRangeEdge(bool startEdge, bool forward)
{
	if (!fSong.rangeOn)
		return;
	float edge = startEdge ? fSong.rangeStart : fSong.rangeEnd;
	float next = fSong.RegionBoundary(fSong.selectedTrack, edge, forward);
	if (next < 0)
		return;
	if (startEdge)
		fSong.rangeStart = next;
	else
		fSong.rangeEnd = next;
	fprintf(stderr, "ui: range %.2f %.2f\n", fSong.rangeStart, fSong.rangeEnd);
	InvalidateArrange();
}

static bool
edit_span(const Song& song, float* start, float* end)
{
	if (!song.rangeOn || start == NULL || end == NULL)
		return false;
	float a = song.rangeStart;
	float b = song.rangeEnd;
	if (a > b) {
		float swap = a;
		a = b;
		b = swap;
	}
	if (b - a < 0.05f)
		return false;
	*start = a;
	*end = b;
	return true;
}

static const char*
selected_track_name(const Song& song)
{
	if (song.selectedTrack < 0 || song.selectedTrack >= (int)song.tracks.size())
		return NULL;
	return song.tracks[(size_t)song.selectedTrack].name.String();
}

static void
select_track_index(Song& song, int index)
{
	if (index < 0 || index >= (int)song.tracks.size())
		return;
	song.selectedTrack = index;
	song.selectedClip = -1;
	for (int clip = 0; clip < (int)song.clips.size(); clip++) {
		if (song.clips[(size_t)clip].track != index)
			continue;
		song.selectedClip = clip;
		break;
	}
}

static void
select_message_track(Song& song, BMessage* message)
{
	if (message == NULL)
		return;
	int32 index = -1;
	if (message->FindInt32("track", &index) == B_OK) {
		select_track_index(song, (int)index);
		return;
	}
	const char* name = message->FindString("track");
	if (name == NULL || name[0] == '\0')
		return;
	for (int i = 0; i < (int)song.tracks.size(); i++) {
		if (song.tracks[(size_t)i].name != name)
			continue;
		select_track_index(song, i);
		return;
	}
}

// Says what did not happen, and why.
static void
tell_problem(const char* what)
{
	BString text(what);
	if (engine_session_problem()[0] != '\0')
		text << "\n\n" << engine_session_problem();
	(new BAlert("Session", text.String(), "OK", NULL, NULL,
		B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go(NULL);
	fprintf(stderr, "ui: told: %s %s\n", what, engine_session_problem());
}

static void
set_clock_mode(Song& song, const char* mode)
{
	if (mode == NULL)
		return;
	if (strcmp(mode, "bbt") == 0)
		song.clockMode = 1;
	else if (strcmp(mode, "samples") == 0)
		song.clockMode = 2;
	else if (strcmp(mode, "timecode") == 0)
		song.clockMode = 3;
	else
		song.clockMode = 0;
	fprintf(stderr, "ui: clock %s\n", mode);
}

// The engine ids of the chosen clips on a track.
static std::vector<std::string>
chosen_clips(const Song& song, int track)
{
	std::vector<std::string> ids;
	std::vector<int> clips = song.SelectedClips();
	for (size_t i = 0; i < clips.size(); i++) {
		const Clip& clip = song.clips[(size_t)clips[i]];
		if (clip.track == track)
			ids.push_back(clip.regionId.String());
	}
	return ids;
}

void
MainWindow::HandleMenuAction(const char* action, BMessage* message)
{
	if (action == NULL)
		return;
	if (message == NULL)
		message = CurrentMessage();
	const char* value = message != NULL ? message->FindString("value") : NULL;
	for (size_t i = 0; i < sizeof(kAskFirst) / sizeof(kAskFirst[0]); i++) {
		const AskFirst& ask = kAskFirst[i];
		if (value != NULL || strcmp(action, ask.action) != 0)
			continue;
		const char* initial = ask.initial;
		if (strcmp(action, "rename-track") == 0) {
			initial = selected_track_name(fSong);
			if (initial == NULL)
				return;
		} else if (strcmp(action, "rename-playlist") == 0) {
			if (selected_track_name(fSong) == NULL)
				return;
			initial = fSong.tracks[(size_t)fSong.selectedTrack]
				.playlistName.String();
			if (initial[0] == '\0')
				return;
		} else if (initial == NULL) {
			if (fSong.selectedClip < 0
				|| fSong.selectedClip >= (int)fSong.clips.size())
				return;
			initial = fSong.clips[(size_t)fSong.selectedClip].name.String();
		}
		show_value_prompt(BMessenger(this), Frame(), ask.title, ask.prompt,
			initial, ask.action, ask.low, ask.high);
		return;
	}
	select_message_track(fSong, message);
	if (message != NULL) {
		const char* track = message->FindString("track");
		int32 trackIndex = -1;
		bool haveIndex = message->FindInt32("track", &trackIndex) == B_OK;
		const char* given = message->FindString("name");
		float beat = -1.f;
		bool haveBeat = message->FindFloat("beat", &beat) == B_OK;
		if ((track != NULL && track[0] != '\0') || haveIndex
			|| (given != NULL && given[0] != '\0') || haveBeat) {
			fprintf(stderr,
				"ui: mact %s track [%s] index %d name [%s] beat %.2f\n",
				action, track != NULL ? track : "",
				haveIndex ? (int)trackIndex : -1,
				given != NULL ? given : "", haveBeat ? beat : -1.f);
		}
	}
	if (strcmp(action, "toggle-session-options-editor") == 0) {
		fprintf(stderr, "ui: properties\n");
		PostMessage(kMsgProperties);
		return;
	}
	if (strcmp(action, "toggle-tool-tips") == 0) {
		fShowTips = !fShowTips;
		if (fTipsItem != NULL)
			fTipsItem->SetMarked(fShowTips);
		if (fTransport != NULL)
			fTransport->SetTipsEnabled(fShowTips);
		fprintf(stderr, "ui: tool tips %s\n", fShowTips ? "on" : "off");
		return;
	}
	if (strcmp(action, "OpenVideo") == 0) {
		fprintf(stderr, "engine: video none\n");
		BAlert* alert = new BAlert("Video", "This build has no video monitor.",
			"OK");
		alert->Show();
		return;
	}
	if (strcmp(action, "QuickExport") == 0 || strcmp(action, "ExportAudio") == 0
		|| strcmp(action, "export-mixdown") == 0 || strcmp(action, "StemExport") == 0
		|| strcmp(action, "export-stems") == 0) {
		AskExport(strcmp(action, "StemExport") == 0
			|| strcmp(action, "export-stems") == 0 ? kExportStems : kExportMix);
		return;
	}
	if (strcmp(action, "ToggleClick") == 0) {
		engine_click_toggle();
		return;
	}
	if (strcmp(action, "TogglePunch") == 0 || strcmp(action, "TogglePunchIn") == 0
		|| strcmp(action, "TogglePunchOut") == 0) {
		int on = 1;
		if (strcmp(action, "TogglePunch") == 0)
			on = fPunchOn ? 0 : 1;
		double start = 0;
		double end = 4;
		if (fSong.rangeOn) {
			start = fSong.rangeStart;
			end = fSong.rangeEnd;
		} else if (fPunchEnd > fPunchStart + 0.05f) {
			start = fPunchStart;
			end = fPunchEnd;
		}
		ApplyPunch(start, end, on);
		return;
	}
	if (strcmp(action, "set-punch-from-edit-range") == 0) {
		if (!fSong.rangeOn)
			return;
		ApplyPunch(fSong.rangeStart, fSong.rangeEnd, 1);
		return;
	}
	if (strcmp(action, "set-punch-from-region") == 0) {
		float start = 0;
		float end = 0;
		if (fSong.SelectedExtents(&start, &end))
			ApplyPunch(start, end, 1);
		return;
	}
	if (strcmp(action, "PlaySelection") == 0
		|| strcmp(action, "play-selected-regions") == 0) {
		float start = 0;
		float end = 0;
		bool range = strcmp(action, "PlaySelection") == 0
			&& edit_span(fSong, &start, &end);
		if (!range && !fSong.SelectedExtents(&start, &end))
			return;
		if (engine_play_range(start, end))
			start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
		return;
	}
	if (strcmp(action, "Loop") == 0) {
		if (fSong.loopEnd <= fSong.loopStart + 0.05f)
			return;
		fSong.loop = true;
		ApplyLoop();
		if (engine_play_range(fSong.loopStart, fSong.loopEnd))
			start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
		return;
	}
	if (strcmp(action, "record-roll") == 0
		|| strcmp(action, "RecordCountIn") == 0
		|| strcmp(action, "RecordPreroll") == 0) {
		if (fPlaying)
			return;
		bool armed = false;
		for (size_t i = 0; i < fSong.tracks.size(); i++) {
			if (fSong.tracks[i].rec)
				armed = true;
		}
		if (!armed) {
			int index = fSong.selectedTrack;
			if (index >= 0 && index < (int)fSong.tracks.size()
				&& !fSong.tracks[(size_t)index].midi
				&& !fSong.tracks[(size_t)index].bus) {
				Track& track = fSong.tracks[(size_t)index];
				track.rec = true;
				if (!engine_set_rec(track.name.String(), 1))
					track.rec = false;
				armed = track.rec;
			}
		}
		int lead = 0;
		if (strcmp(action, "RecordCountIn") == 0)
			lead = 1;
		else if (strcmp(action, "RecordPreroll") == 0)
			lead = 2;
		if (!armed || !engine_begin_record(lead, fSong.playhead))
			return;
		fRollStart = fSong.playhead;
		start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "toggle-audio-connection-manager") == 0) {
		if (fConnectionDialog != NULL) {
			fConnectionDialog->PostMessage(B_QUIT_REQUESTED);
			return;
		}
		fConnectionDialog = show_connection_matrix(BMessenger(this), Frame());
		return;
	}
	if (strcmp(action, "show-touched-automation") == 0
		|| strcmp(action, "toggle-all-existing-automation") == 0) {
		fSong.showAuto = !fSong.showAuto;
		fprintf(stderr, "ui: automation %s\n", fSong.showAuto ? "on" : "off");
		InvalidateSong();
		return;
	}
	if (strcmp(action, "new-midi-track") == 0) {
		if (fPlaying)
			Stop();
		Song before = Before();
		if (!engine_add_midi_track("MIDI", 1, 3, NULL))
			return;
		TakeClips(before);
		for (int i = 0; i < (int)fSong.tracks.size(); i++) {
			if (fSong.tracks[(size_t)i].midi)
				fSong.selectedTrack = i;
		}
		fSong.selectedClip = -1;
		InvalidateSong();
		return;
	}
	if (strcmp(action, "paint-clip") == 0) {
		int track = fSong.selectedTrack;
		if (track < 0)
			track = 0;
		PaintClip(track, fSong.Snap(fSong.playhead));
		return;
	}
	if (strcmp(action, "auto-point") == 0
		|| strcmp(action, "auto-point-pan") == 0
		|| strcmp(action, "auto-point-plugin") == 0) {
		int track = fSong.selectedTrack;
		if (track < 0 || track >= (int)fSong.tracks.size())
			return;
		int kind = 0;
		if (strcmp(action, "auto-point-pan") == 0)
			kind = 1;
		else if (strcmp(action, "auto-point-plugin") == 0)
			kind = 2;
		// The point takes what the control is set to now.
		const Track& strip = fSong.tracks[(size_t)track];
		if (kind == 2 && strip.insert[0].Length() == 0)
			return;
		float beat = fSong.playhead;
		float value = strip.fader;
		if (kind == 1)
			value = strip.pan;
		else if (kind == 2)
			value = strip.knob[0][0];
		for (size_t i = 0; i < fSong.autos.size(); i++) {
			const AutoPoint& point = fSong.autos[i];
			if (point.track == track && point.kind == kind
				&& fabsf(point.beat - beat) < 0.01f)
				return;
		}
		fSong.showAuto = true;
		AddAutoPoint(track, beat, value, kind);
		return;
	}
	if (strcmp(action, "reverse-region") == 0 || strcmp(action, "pitch-shift-region") == 0
		|| strcmp(action, "strip-region-silence") == 0
		|| strcmp(action, "loudness-analyze-region") == 0) {
		EngineWork* work = new EngineWork(
			strcmp(action, "reverse-region") == 0 ? kWorkReverse
			: strcmp(action, "pitch-shift-region") == 0 ? kWorkPitch
			: strcmp(action, "strip-region-silence") == 0 ? kWorkStrip
			: kWorkLoudness);
		if (work->kind == kWorkPitch)
			work->semitones = strtof(value, NULL);
		StartWork(work);
		return;
	}
	if (strcmp(action, "transpose-region") == 0 || strcmp(action, "quantize-region") == 0
		|| strcmp(action, "legatize-region") == 0
		|| strcmp(action, "remove-overlap") == 0) {
		int track = fSong.selectedTrack;
		if (fSong.selectedClip >= 0 && fSong.selectedClip < (int)fSong.clips.size()) {
			int clipTrack = fSong.clips[(size_t)fSong.selectedClip].track;
			if (clipTrack >= 0 && clipTrack < (int)fSong.tracks.size()
				&& fSong.tracks[(size_t)clipTrack].midi)
				track = clipTrack;
		}
		if (track < 0 || track >= (int)fSong.tracks.size()
			|| !fSong.tracks[(size_t)track].midi) {
			fprintf(stderr, "engine: midi refused\n");
			return;
		}
		int op = 0;
		float amount = 0.f;
		if (strcmp(action, "transpose-region") == 0)
			amount = (float)atoi(value);
		else if (strcmp(action, "quantize-region") == 0) {
			op = 1;
			amount = fSong.snapBeats > 0.01f ? fSong.snapBeats : 1.f;
		} else if (strcmp(action, "legatize-region") == 0)
			op = 2;
		else if (strcmp(action, "remove-overlap") == 0)
			op = 3;
		Song before = Before();
		if (engine_edit_midi(fSong.tracks[(size_t)track].name.String(),
				chosen_clips(fSong, track), op, amount))
			TakeClips(before);
		return;
	}
	if (strcmp(action, "nudge-playhead-forward") == 0) {
		Nudge(1);
		return;
	}
	if (strcmp(action, "nudge-playhead-backward") == 0) {
		Nudge(-1);
		return;
	}
	if (strcmp(action, "add-location-from-playhead") == 0) {
		if (!engine_add_mark(fSong.playhead))
			return;
		reload_marks(fSong);
		fprintf(stderr, "ui: marks %d\n", (int)fSong.marks.size());
		InvalidateSong();
		return;
	}
	if (strcmp(action, "remove-location-from-playhead") == 0) {
		engine_remove_mark(fSong.playhead);
		reload_marks(fSong);
		fprintf(stderr, "ui: marks %d\n", (int)fSong.marks.size());
		InvalidateSong();
		return;
	}
	if (strcmp(action, "toggle-location-at-playhead") == 0) {
		if (engine_remove_mark(fSong.playhead) == 0)
			engine_add_mark(fSong.playhead);
		reload_marks(fSong);
		fprintf(stderr, "ui: marks %d\n", (int)fSong.marks.size());
		InvalidateSong();
		return;
	}
	if (strncmp(action, "goto-mark-", 10) == 0) {
		float beat = 0;
		if (!engine_goto_mark(atoi(action + 10), &beat))
			return;
		SetPlayhead(beat, false);
		return;
	}
	if (strcmp(action, "jump-forward-to-mark") == 0
		|| strcmp(action, "jump-backward-to-mark") == 0) {
		float beat = 0;
		int direction = strcmp(action, "jump-forward-to-mark") == 0 ? 1 : -1;
		if (!engine_jump_mark(direction, fSong.playhead, &beat))
			return;
		SetPlayhead(beat, false);
		return;
	}
	if (strcmp(action, "playhead-forward-to-grid") == 0
		|| strcmp(action, "playhead-backward-to-grid") == 0) {
		float grid = fSong.snapBeats > 0 ? (float)fSong.snapBeats : 1.f;
		float beat = fSong.playhead;
		bool forward = strcmp(action, "playhead-forward-to-grid") == 0;
		if (forward)
			beat = ceilf((beat + 0.001f) / grid) * grid;
		else {
			beat = floorf((beat - 0.001f) / grid) * grid;
			if (beat < 0)
				beat = 0;
		}
		SetPlayhead(beat);
		return;
	}
	if (strcmp(action, "jump-to-loop-start") == 0) {
		SetPlayhead(fSong.loopStart < 0 ? 0 : fSong.loopStart);
		return;
	}
	if (strcmp(action, "jump-to-loop-end") == 0) {
		SetPlayhead(fSong.loopEnd < 0 ? 0 : fSong.loopEnd);
		return;
	}
	if (strcmp(action, "GotoEnd") == 0) {
		GoToEnd();
		return;
	}
	if (strcmp(action, "Forward") == 0) {
		Seek(1);
		return;
	}
	if (strcmp(action, "select-next-route") == 0) {
		if (fSong.selectedTrack + 1 < (int)fSong.tracks.size())
			fSong.selectedTrack++;
		drop_other_clip(fSong);
		RevealTrack(fSong.selectedTrack);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "select-prev-route") == 0) {
		if (fSong.selectedTrack > 0)
			fSong.selectedTrack--;
		drop_other_clip(fSong);
		RevealTrack(fSong.selectedTrack);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "cycle-snap-mode") == 0) {
		fSong.CycleSnap();
		fprintf(stderr, "arrange: snap %.2f\n", fSong.snapBeats);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "prev-grid-choice") == 0
		|| strcmp(action, "next-grid-choice") == 0) {
		int index = grid_index(fSong);
		if (strcmp(action, "next-grid-choice") == 0) {
			if (index < 17)
				index++;
		} else if (index > 0) {
			index--;
		}
		fSong.snapBeats = grid_at(fSong, index);
		fprintf(stderr, "arrange: snap %.2f\n", fSong.snapBeats);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "Record") == 0) {
		ToggleRecordArm();
		return;
	}
	float grid = 0;
	if (snap_action(action, fSong, &grid)) {
		fSong.snapBeats = grid;
		fprintf(stderr, "arrange: snap %.2f\n", fSong.snapBeats);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "toggle-region-mute") == 0) {
		int last = fSong.selectedClip;
		if (last < 0 || last >= (int)fSong.clips.size())
			return;
		bool mute = !fSong.clips[(size_t)last].muted;
		EditClips([&](int index) {
			Clip& clip = fSong.clips[(size_t)index];
			bool differs = clip.muted != mute;
			clip.muted = mute;
			return differs;
		});
		return;
	}
	if (strcmp(action, "track-record-enable-toggle") == 0
		|| strcmp(action, "track-solo-toggle") == 0
		|| strcmp(action, "track-mute-toggle") == 0) {
		if (strcmp(action, "track-record-enable-toggle") == 0)
			ToggleRecordArm();
		else if (strcmp(action, "track-solo-toggle") == 0)
			ToggleTracks(&Track::solo, engine_set_solo);
		else
			ToggleTracks(&Track::mute, engine_set_mute);
		return;
	}
	if (strcmp(action, "move-selected-tracks-up") == 0
		|| strcmp(action, "move-selected-tracks-down") == 0) {
		int step = strcmp(action, "move-selected-tracks-down") == 0 ? 1 : -1;
		std::vector<int> which = fSong.SelectedTracks();
		int edge = step < 0 ? 0 : (int)fSong.tracks.size() - 1;
		// They move together, and stop together at the end of the list.
		if (which.empty() || (step < 0 ? which.front() : which.back()) == edge)
			return;
		if (step > 0)
			std::reverse(which.begin(), which.end());
		Song before = fSong;
		for (size_t n = 0; n < which.size(); n++) {
			int from = which[n];
			int to = from + step;
			auto follow = [from, to](int& track) {
				if (track == from)
					track = to;
				else if (track == to)
					track = from;
			};
			std::swap(fSong.tracks[(size_t)from], fSong.tracks[(size_t)to]);
			for (size_t i = 0; i < fSong.clips.size(); i++)
				follow(fSong.clips[i].track);
			for (size_t i = 0; i < fSong.notes.size(); i++)
				follow(fSong.notes[i].track);
			for (size_t i = 0; i < fSong.autos.size(); i++)
				follow(fSong.autos[i].track);
		}
		fSong.selectedTrack += step;
		ApplyEdit(before);
		RevealTrack(fSong.selectedTrack);
		return;
	}
	if (strcmp(action, "remove-track") == 0) {
		std::vector<int> which = fSong.SelectedTracks();
		if (which.empty())
			return;
		if (fPlaying)
			Stop();
		std::vector<BString> names;
		for (size_t i = 0; i < which.size(); i++)
			names.push_back(fSong.tracks[(size_t)which[i]].name);
		Song before = Before();
		bool removed = false;
		for (size_t i = 0; i < names.size(); i++)
			removed = engine_remove_route(names[i].String()) || removed;
		if (removed)
			TakeClips(before);
		InvalidateSong();
		return;
	}
	float height = 0;
	if (strcmp(action, "track-height-small") == 0)
		height = 36;
	else if (strcmp(action, "track-height-normal") == 0)
		height = 50;
	else if (strcmp(action, "track-height-large") == 0)
		height = 72;
	else if (strcmp(action, "track-height-larger") == 0)
		height = 96;
	else if (strcmp(action, "track-height-largest") == 0)
		height = 128;
	if (height > 0) {
		fSong.trackHeight = height;
		InvalidateSong();
		return;
	}
	if (strcmp(action, "temporal-zoom-in") == 0
		|| strcmp(action, "temporal-zoom-out") == 0) {
		if (fArrange == NULL)
			return;
		float width = clamp_zoom(strcmp(action, "temporal-zoom-in") == 0
			? fSong.beatWidth * 1.25f : fSong.beatWidth / 1.25f);
		// The beat in the middle of the view stays in the middle.
		float half = fArrange->Bounds().Width() * 0.5f;
		float middle = (fScrollX + half) / fSong.beatWidth;
		ZoomTo(width, middle * width - half);
		return;
	}
	if (strcmp(action, "zoom-to-session") == 0) {
		ZoomToSpan(0, fSong.SongBeats());
		return;
	}
	if (strcmp(action, "zoom-to-extents") == 0) {
		float start = 0;
		float end = 0;
		if (clip_extents(fSong, &start, &end))
			ZoomToSpan(start, end);
		return;
	}
	if (strcmp(action, "zoom-to-selection") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end)
			&& !fSong.SelectedExtents(&start, &end))
			return;
		ZoomToSpan(start, end);
		return;
	}
	if (strcmp(action, "toggle-zoom") == 0) {
		if (fLastZoom > 0.f)
			ZoomTo(fLastZoom, fLastScroll);
		return;
	}
	if (strcmp(action, "scroll-tracks-down") == 0) {
		SetScrollY(fSong.scrollY + fSong.trackHeight);
		return;
	}
	if (strcmp(action, "scroll-tracks-up") == 0) {
		SetScrollY(fSong.scrollY - fSong.trackHeight);
		return;
	}
	if (strcmp(action, "GotoStart") == 0) {
		float start = 0;
		float end = 0;
		if (clip_extents(fSong, &start, &end))
			SetPlayhead(start);
		else
			Rewind();
		return;
	}
	if (strcmp(action, "ToggleAutoReturn") == 0) {
		fAutoReturn = !fAutoReturn;
		return;
	}
	if (strcmp(action, "ToggleRollForgetCapture") == 0) {
		engine_forget_capture();
		if (fPlaying)
			Stop();
		return;
	}
	if (strcmp(action, "set-session-from-edit-range") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end))
			return;
		// Either end alone may cross the other one, so the end goes twice.
		engine_session_mark(1, end);
		engine_session_mark(0, start);
		engine_session_mark(1, end);
		return;
	}
	if (strcmp(action, "duplicate-routes") == 0) {
		std::vector<int> which = fSong.SelectedTracks();
		if (which.empty())
			return;
		if (fPlaying)
			Stop();
		std::vector<BString> names;
		for (size_t i = 0; i < which.size(); i++)
			names.push_back(fSong.tracks[(size_t)which[i]].name);
		Song before = Before();
		bool made = false;
		for (size_t i = 0; i < names.size(); i++)
			made = engine_duplicate_route(names[i].String()) || made;
		if (made) {
			TakeClips(before);
			RevealTrack(fSong.selectedTrack);
		}
		return;
	}
	if (strcmp(action, "new-playlist") == 0
		|| strcmp(action, "copy-playlist") == 0) {
		int copy = strcmp(action, "copy-playlist") == 0 ? 1 : 0;
		std::vector<int> which = fSong.SelectedTracks();
		Song before = fSong;
		bool made = false;
		for (size_t i = 0; i < which.size(); i++) {
			made = engine_new_playlist(
				before.tracks[(size_t)which[i]].name.String(), copy) || made;
		}
		if (made)
			TakePlaylists(before);
		return;
	}
	if (strcmp(action, "use-playlist") == 0) {
		const char* id = message != NULL
			? message->FindString("playlist") : NULL;
		const char* name = selected_track_name(fSong);
		Song before = fSong;
		if (id != NULL && name != NULL
			&& before.tracks[(size_t)before.selectedTrack].playlist != id
			&& engine_use_playlist(name, id))
			TakePlaylists(before);
		return;
	}
	if (strcmp(action, "rename-track") == 0) {
		const char* name = selected_track_name(fSong);
		if (name == NULL || value == NULL || strcmp(name, value) == 0)
			return;
		Song before = Before();
		if (engine_rename_route(name, value)) {
			// The reload finds the selected track by name.
			fSong.tracks[(size_t)fSong.selectedTrack].name = value;
			TakeClips(before);
		} else {
			(new BAlert("Rename Track", "That name is taken, or has a letter "
				"a track name cannot have, such as : or /.", "OK"))->Go(NULL);
		}
		return;
	}
	if (strcmp(action, "rename-playlist") == 0) {
		Song before = Before();
		if (engine_rename_playlist(selected_track_name(fSong), value))
			TakeClips(before);
		else {
			(new BAlert("Rename Playlist",
				"Another playlist already has that name.", "OK"))->Go(NULL);
		}
		return;
	}
	if (strcmp(action, "website") == 0) {
		open_page("https://kansoos.com");
		return;
	}
	if (strcmp(action, "forums") == 0) {
		open_page("https://kansoos.com/forum");
		return;
	}
	if (strcmp(action, "reference") == 0) {
		open_page("https://github.com/AiLang-Author/Kanso-App-Store/blob/master/"
			"Multimedia-Audio/mediawerks/README.md");
		return;
	}
	if (strcmp(action, "tracker") == 0) {
		open_page("https://github.com/AiLang-Author/Kanso-App-Store/issues");
		return;
	}
	if (strcmp(action, "scroll-forward") == 0) {
		SetScrollX(fScrollX + 80.f);
		return;
	}
	if (strcmp(action, "scroll-backward") == 0) {
		SetScrollX(fScrollX - 80.f);
		return;
	}
	if (strcmp(action, "show-editor") == 0) {
		Activate(true);
		return;
	}
	if (strcmp(action, "show-mixer") == 0) {
		SetMixerOpen(true);
		return;
	}
	if (strcmp(action, "hide-mixer") == 0) {
		SetMixerOpen(false);
		return;
	}
	if (strcmp(action, "attach-mixer") == 0) {
		AttachMixer();
		return;
	}
	if (strcmp(action, "detach-mixer") == 0) {
		DetachMixer(BPoint(Frame().left + 48, Frame().top + 80));
		return;
	}
	if (strcmp(action, "hide-preferences") == 0) {
		if (fOptionsDialog != NULL)
			fOptionsDialog->PostMessage(B_QUIT_REQUESTED);
		return;
	}
	if (strcmp(action, "toggle-about") == 0) {
		BString about("MediaWerks\n");
		const char* text = engine_ok() ? engine_detail() : engine_status();
		if (text != NULL)
			about << text;
		BAlert* alert = new BAlert("About MediaWerks", about.String(), "OK");
		alert->Go(NULL);
		return;
	}

	if (strcmp(action, "expand-tracks") == 0
		|| strcmp(action, "shrink-tracks") == 0) {
		float next = fSong.trackHeight;
		if (strcmp(action, "expand-tracks") == 0)
			next += 8.f;
		else
			next -= 8.f;
		if (next < 36.f)
			next = 36.f;
		if (next > 128.f)
			next = 128.f;
		fSong.trackHeight = next;
		InvalidateSong();
		return;
	}
	if (strcmp(action, "center-playhead") == 0 && fArrange != NULL) {
		float head = fSong.playhead * fSong.beatWidth;
		SetScrollX(head - fArrange->Bounds().Width() * 0.5f);
		return;
	}
	if (strcmp(action, "playhead-to-edit") == 0) {
		SetPlayhead(fSong.cutBeat);
		return;
	}
	if (strcmp(action, "playhead-to-next-region-boundary") == 0
		|| strcmp(action, "playhead-to-previous-region-boundary") == 0
		|| strcmp(action, "playhead-to-next-region-boundary-noselection") == 0
		|| strcmp(action, "playhead-to-previous-region-boundary-noselection") == 0) {
		bool forward = strstr(action, "next") != NULL;
		bool keepTrack = strstr(action, "noselection") == NULL;
		int track = keepTrack ? fSong.selectedTrack : -1;
		float edge = fSong.RegionBoundary(track, fSong.playhead, forward);
		if (edge >= 0)
			SetPlayhead(edge);
		return;
	}
	if (strcmp(action, "deselect-all") == 0) {
		fSong.PickClip(-1);
		if (fSong.selectedTrack >= 0)
			fSong.PickTrack(fSong.selectedTrack);
		fprintf(stderr, "ui: select 0 clips\n");
		InvalidateSong();
		return;
	}
	if (strcmp(action, "invert-selection") == 0
		|| strcmp(action, "select-all-objects") == 0) {
		bool all = strcmp(action, "select-all-objects") == 0;
		std::vector<int> which;
		for (int i = 0; i < (int)fSong.clips.size(); i++) {
			if (all || !fSong.ClipSelected(i))
				which.push_back(i);
		}
		fSong.PickClips(which);
		fprintf(stderr, "ui: select %d clips\n", (int)which.size());
		InvalidateSong();
		return;
	}
	if (strcmp(action, "select-all-tracks") == 0) {
		std::vector<int> which;
		for (int i = 0; i < (int)fSong.tracks.size(); i++)
			which.push_back(i);
		fSong.PickTracks(which);
		fprintf(stderr, "ui: select %d tracks\n", (int)which.size());
		InvalidateSong();
		return;
	}
	if (strcmp(action, "select-all-after-edit-cursor") == 0) {
		SelectBetween(fSong.playhead, INFINITY);
		return;
	}
	if (strcmp(action, "select-all-before-edit-cursor") == 0) {
		SelectBetween(0, fSong.playhead);
		return;
	}
	if (strcmp(action, "start-range") == 0) {
		fSong.rangeOn = true;
		fSong.rangeStart = fSong.Snap(fSong.playhead);
		fSong.rangeEnd = fSong.rangeStart;
		InvalidateArrange();
		return;
	}
	if (strcmp(action, "finish-range") == 0) {
		if (!fSong.rangeOn)
			fSong.rangeStart = fSong.Snap(fSong.playhead);
		fSong.rangeOn = true;
		fSong.rangeEnd = fSong.Snap(fSong.playhead);
		fprintf(stderr, "ui: range %.2f %.2f\n", fSong.rangeStart,
			fSong.rangeEnd);
		InvalidateArrange();
		return;
	}
	if (strcmp(action, "select-loop-range") == 0) {
		if (!fSong.loop)
			return;
		SetEditRange(fSong.loopStart, fSong.loopEnd);
		return;
	}
	if (strcmp(action, "select-punch-range") == 0) {
		SetEditRange(fPunchStart, fPunchEnd);
		return;
	}
	if (strcmp(action, "select-from-regions") == 0
		|| strcmp(action, "set-selection-from-region") == 0) {
		float start = 0;
		float end = 0;
		if (fSong.SelectedExtents(&start, &end))
			SetEditRange(start, end);
		return;
	}
	if (strcmp(action, "select-all-in-loop-range") == 0) {
		if (fSong.loop)
			SelectBetween(fSong.loopStart, fSong.loopEnd);
		return;
	}
	if (strcmp(action, "select-all-in-punch-range") == 0) {
		if (fPunchEnd > fPunchStart + 0.01f)
			SelectBetween(fPunchStart, fPunchEnd);
		return;
	}
	if (strcmp(action, "move-range-start-to-previous-region-boundary") == 0
		|| strcmp(action, "move-range-start-to-next-region-boundary") == 0
		|| strcmp(action, "move-range-end-to-previous-region-boundary") == 0
		|| strcmp(action, "move-range-end-to-next-region-boundary") == 0) {
		bool startEdge = strstr(action, "range-start") != NULL;
		bool forward = strstr(action, "next") != NULL;
		MoveRangeEdge(startEdge, forward);
		return;
	}
	if (strcmp(action, "set-loop-from-edit-range") == 0 && fSong.rangeOn) {
		float a = fSong.rangeStart;
		float b = fSong.rangeEnd;
		if (a > b) {
			float swap = a;
			a = b;
			b = swap;
		}
		if (b - a < 0.05f)
			return;
		Song before = fSong;
		fSong.loop = true;
		fSong.loopStart = a;
		fSong.loopEnd = b;
		ApplyEdit(before);
		ApplyLoop();
		return;
	}

	if (strcmp(action, "editor-copy") == 0) {
		CopySelection();
		return;
	}
	if (strcmp(action, "editor-cut") == 0) {
		CutSelection();
		return;
	}
	if (strcmp(action, "editor-paste") == 0) {
		float beat = message_beat(message, -1.f);
		PasteClipboard(beat);
		return;
	}
	if (strcmp(action, "boost-region-gain") == 0
		|| strcmp(action, "cut-region-gain") == 0
		|| strcmp(action, "reset-region-gain") == 0
		|| strcmp(action, "toggle-region-polarity") == 0
		|| strcmp(action, "toggle-region-fade-in") == 0
		|| strcmp(action, "toggle-region-fade-out") == 0) {
		AdjustRegionGain(action);
		return;
	}

	if (strcmp(action, "normalize-region") == 0) {
		StartWork(new EngineWork(kWorkNormalize));
		return;
	}

	const char* trackName = selected_track_name(fSong);
	if (strcmp(action, "editor-consolidate") == 0
		|| strcmp(action, "editor-consolidate-with-processing") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end))
			return;
		EngineWork* work = new EngineWork(kWorkConsolidate);
		work->processing
			= strcmp(action, "editor-consolidate-with-processing") == 0;
		work->start = start;
		work->end = end;
		std::vector<int> which = fSong.SelectedTracks();
		for (size_t i = 0; i < which.size(); i++) {
			const Track& track = fSong.tracks[(size_t)which[i]];
			if (!track.midi && !track.bus)
				work->items.push_back(EngineWorkItem(track.name.String()));
		}
		StartWork(work);
		return;
	}
	if (strcmp(action, "insert-time") == 0 || strcmp(action, "remove-time") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end)) {
			fprintf(stderr, "engine: %s refused\n",
				strcmp(action, "remove-time") == 0 ? "remove time" : "insert time");
			return;
		}
		Song before = Before();
		bool ok = strcmp(action, "remove-time") == 0
			? engine_remove_time(trackName, start, end - start)
			: engine_insert_time(trackName, start, end - start);
		if (ok)
			TakeClips(before);
		return;
	}

	if (strcmp(action, "copy-paste-section") == 0
		|| strcmp(action, "cut-paste-section") == 0
		|| strcmp(action, "delete-section") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end)) {
			fprintf(stderr, "engine: section refused\n");
			return;
		}
		int op = 0;
		if (strcmp(action, "cut-paste-section") == 0)
			op = 1;
		else if (strcmp(action, "delete-section") == 0)
			op = 2;
		HoldTimeline();
		Song before = Before();
		if (engine_section(start, end, fSong.playhead, op)) {
			fSong.timeline = engine_hold_timeline();
			TakeClips(before);
		}
		return;
	}
	if (strcmp(action, "PlayPreroll") == 0) {
		if (engine_play_preroll(fSong.playhead)) {
			fRollStart = fSong.playhead;
			start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
			fReturnOnce = true;
		}
		return;
	}
	if (strcmp(action, "play-from-edit-point-and-return") == 0) {
		if (engine_roll_return(fSong.playhead, fSong.playhead)) {
			fRollStart = fSong.playhead;
			start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
			fReturnOnce = true;
		}
		return;
	}
	if (strcmp(action, "solo-selection") == 0) {
		float start = 0;
		float end = 0;
		edit_span(fSong, &start, &end);
		if (engine_solo_selection(trackName, 1, start, end)) {
			start_roll_runner(this, &fRunner, &fPlaying, fTransport, fSong);
			ReloadKept();
		}
		return;
	}
	if (strcmp(action, "panic") == 0) {
		engine_midi_panic();
		return;
	}
	if (strcmp(action, "auto-shape-line") == 0
		|| strcmp(action, "auto-shape-parabola") == 0
		|| strcmp(action, "auto-shape-sine") == 0
		|| strcmp(action, "auto-shape-bend") == 0) {
		int shape = 1;
		if (strcmp(action, "auto-shape-parabola") == 0)
			shape = 2;
		else if (strcmp(action, "auto-shape-sine") == 0)
			shape = 3;
		else if (strcmp(action, "auto-shape-bend") == 0)
			shape = 4;
		float beat = message_beat(message, fSong.playhead);
		BakeAutoShape(shape, beat);
		return;
	}
	if (strcmp(action, "insert-patch-change") == 0
		|| strcmp(action, "transform-region") == 0
		|| strcmp(action, "fork-region") == 0
		|| strcmp(action, "deinterlace-midi") == 0) {
		const char* name = selected_track_name(fSong);
		if (name == NULL)
			return;
		Song before = Before();
		bool ok = false;
		if (strcmp(action, "insert-patch-change") == 0) {
			int program = atoi(value) - 1;
			float beat = fSong.playhead;
			ok = engine_midi_patch(name, beat, program);
		} else if (strcmp(action, "transform-region") == 0)
			ok = engine_midi_transform(name,
				chosen_clips(fSong, fSong.selectedTrack));
		else if (strcmp(action, "deinterlace-midi") == 0)
			ok = engine_midi_deinterlace(name,
				chosen_clips(fSong, fSong.selectedTrack));
		else
			ok = engine_midi_unlink(name,
				chosen_clips(fSong, fSong.selectedTrack));
		if (ok)
			TakeClips(before);
		if (ok && strcmp(action, "fork-region") == 0) {
			// The engine puts new clips in their place. They stay chosen.
			std::vector<int> was = before.SelectedClips();
			std::vector<int> now;
			for (int i = 0; i < (int)fSong.clips.size(); i++) {
				const Clip& clip = fSong.clips[(size_t)i];
				bool chosen = fSong.ClipSelected(i);
				for (size_t k = 0; !chosen && k < was.size(); k++) {
					const Clip& old = before.clips[(size_t)was[k]];
					chosen = old.track == clip.track
						&& fabsf(old.startBeat - clip.startBeat) < 0.001f
						&& fabsf(old.lengthBeats - clip.lengthBeats) < 0.001f;
				}
				if (chosen)
					now.push_back(i);
			}
			if (!was.empty()) {
				fSong.PickClips(now);
				InvalidateSong();
			}
		}
		return;
	}
	if (strncmp(action, "primary-clock-", 14) == 0
		|| strncmp(action, "secondary-clock-", 16) == 0) {
		const char* mode = action + (strncmp(action, "primary-clock-", 14) == 0
			? 14 : 16);
		set_clock_mode(fSong, mode);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "toggle-marker-ruler") == 0) {
		fSong.showMarkers = !fSong.showMarkers;
		fprintf(stderr, "ui: markers %s\n", fSong.showMarkers ? "on" : "off");
		InvalidateSong();
		return;
	}
	if (strcmp(action, "toggle-follow-playhead") == 0) {
		fSong.followPlayhead = !fSong.followPlayhead;
		fprintf(stderr, "ui: follow %s\n", fSong.followPlayhead ? "on" : "off");
		return;
	}
	if (strncmp(action, "save-visual-state-", 18) == 0
		|| strncmp(action, "goto-visual-state-", 18) == 0) {
		int slot = atoi(action + 18);
		if (slot < 1 || slot > 12)
			return;
		Song::EditorView& view = fSong.views[slot - 1];
		if (strncmp(action, "save-", 5) == 0) {
			view.used = true;
			view.beatWidth = fSong.beatWidth;
			view.scroll = fScrollX;
			view.trackHeight = fSong.trackHeight;
			view.clockMode = fSong.clockMode;
			fprintf(stderr, "ui: view %d saved\n", slot);
			return;
		}
		if (!view.used) {
			fprintf(stderr, "ui: view %d empty\n", slot);
			return;
		}
		fSong.beatWidth = clamp_zoom(view.beatWidth);
		fSong.trackHeight = view.trackHeight;
		fSong.clockMode = view.clockMode;
		SetScrollX(view.scroll);
		fprintf(stderr, "ui: view %d\n", slot);
		InvalidateSong();
		return;
	}
	if (strcmp(action, "set-playhead") == 0) {
		float beat = message_beat(message, fSong.pointerBeat);
		if (beat < 0.f)
			beat = fSong.cutBeat;
		SetPlayhead(beat);
		fprintf(stderr, "ui: playhead %.2f\n", fSong.playhead);
		return;
	}
	if (strcmp(action, "set-session-start-from-playhead") == 0) {
		engine_session_mark(0, fSong.playhead);
		return;
	}
	if (strcmp(action, "set-session-end-from-playhead") == 0) {
		engine_session_mark(1, fSong.playhead);
		return;
	}




	if (strcmp(action, "CleanupPeakFiles") == 0) {
		const char* id = NULL;
		if (fSong.selectedClip >= 0
			&& fSong.selectedClip < (int)fSong.clips.size())
			id = fSong.clips[(size_t)fSong.selectedClip].regionId.String();
		if (id == NULL || id[0] == '\0') {
			for (size_t i = 0; i < fSong.clips.size(); i++) {
				if (!fSong.clips[i].audio)
					continue;
				id = fSong.clips[i].regionId.String();
				break;
			}
		}
		engine_rebuild_peaks(id);
		return;
	}

	int index = fSong.selectedClip;
	bool haveClip = index >= 0 && index < (int)fSong.clips.size();
	if (!haveClip)
		return;

	if (strcmp(action, "trim-front") == 0) {
		EditClips([&](int i) { return fSong.TrimStart(i, fSong.playhead); });
		return;
	}
	if (strcmp(action, "trim-back") == 0) {
		EditClips([&](int i) { return fSong.TrimEnd(i, fSong.playhead); });
		return;
	}
	if (strcmp(action, "trim-region-to-loop") == 0) {
		if (!fSong.loop)
			return;
		EditClips([&](int i) {
			return trim_clip_to(fSong, i, fSong.loopStart, fSong.loopEnd);
		});
		return;
	}
	if (strcmp(action, "trim-region-to-punch") == 0) {
		EditClips([&](int i) {
			return trim_clip_to(fSong, i, fPunchStart, fPunchEnd);
		});
		return;
	}
	if (strcmp(action, "trim-to-previous-region") == 0) {
		EditClips([&](int i) {
			int previous = neighbor_clip(fSong, i, false);
			if (previous < 0)
				return false;
			const Clip& other = fSong.clips[(size_t)previous];
			return fSong.TrimStart(i, other.startBeat + other.lengthBeats);
		});
		return;
	}
	if (strcmp(action, "trim-to-next-region") == 0) {
		EditClips([&](int i) {
			int next = neighbor_clip(fSong, i, true);
			return next >= 0
				&& fSong.TrimEnd(i, fSong.clips[(size_t)next].startBeat);
		});
		return;
	}
	if (strcmp(action, "snap-regions-to-grid") == 0) {
		EditClips([&](int i) {
			return fSong.MoveClip(i,
				fSong.Snap(fSong.clips[(size_t)i].startBeat));
		});
		return;
	}
	if (strcmp(action, "editor-crop") == 0) {
		float start = 0;
		float end = 0;
		if (!edit_span(fSong, &start, &end))
			return;
		EditClips([&](int i) { return trim_clip_to(fSong, i, start, end); });
		return;
	}
	if (strcmp(action, "nudge-forward") == 0
		|| strcmp(action, "nudge-backward") == 0) {
		float step = fSong.snapBeats > 0 ? (float)fSong.snapBeats : 1.f;
		if (strcmp(action, "nudge-backward") == 0)
			step = -step;
		Song before = fSong;
		if (fSong.MoveSelected(step))
			ApplyEdit(before);
		return;
	}
	if (strcmp(action, "align-regions-start") == 0) {
		EditClips([&](int i) {
			return fSong.MoveClip(i, fSong.Snap(fSong.playhead));
		});
		return;
	}
	if (strcmp(action, "align-regions-end") == 0) {
		EditClips([&](int i) {
			return fSong.MoveClip(i, fSong.Snap(fSong.playhead)
				- fSong.clips[(size_t)i].lengthBeats);
		});
		return;
	}
	if (strcmp(action, "align-regions-sync") == 0
		|| strcmp(action, "align-regions-sync-relative") == 0) {
		float at = fSong.playhead;
		if (strcmp(action, "align-regions-sync-relative") == 0)
			at = fSong.cutBeat;
		EngineClips([at](const char* id) { return engine_align_sync(id, at); });
		return;
	}
	if (strcmp(action, "rename-region") == 0) {
		Song before = Before();
		if (engine_rename_region(fSong.clips[(size_t)index].regionId.String(),
			value))
			TakeClips(before);
		return;
	}
	if (strcmp(action, "group-selected-regions") == 0
		|| strcmp(action, "ungroup-selected-regions") == 0) {
		int on = strcmp(action, "group-selected-regions") == 0 ? 1 : 0;
		Song before = Before();
		if (engine_group_regions(trackName, on))
			TakeClips(before);
		return;
	}
	if (strcmp(action, "set-fade-in-length") == 0) {
		float length = strtof(value, NULL);
		EngineClips([length](const char* id) {
			return engine_set_fades(id, length);
		});
		return;
	}
	if (strcmp(action, "split-region-at-transients") == 0) {
		EngineClips(engine_split_transients);
		return;
	}
	if (strcmp(action, "split-multichannel-region") == 0) {
		EngineClips(engine_make_mono);
		return;
	}
	if (strcmp(action, "place-transient") == 0) {
		if (engine_place_transient(fSong.clips[(size_t)index].regionId.String(),
			fSong.playhead))
			ReloadKept();
		return;
	}
	if (strcmp(action, "tab-to-transient-forwards") == 0
		|| strcmp(action, "tab-to-transient-backwards") == 0) {
		int direction = strcmp(action, "tab-to-transient-forwards") == 0 ? 1 : -1;
		double beat = 0;
		if (!engine_tab_transient(fSong.clips[(size_t)index].regionId.String(),
			fSong.playhead, direction, &beat))
			return;
		SetPlayhead((float)beat);
		return;
	}
	if (strcmp(action, "combine-regions") == 0) {
		CombineClip(index);
		return;
	}
	if (strcmp(action, "close-region-gaps") == 0
		|| strcmp(action, "remove-gaps") == 0) {
		std::set<int> rows;
		std::vector<int> which = fSong.SelectedClips();
		for (size_t i = 0; i < which.size(); i++)
			rows.insert(fSong.clips[(size_t)which[i]].track);
		Song before = fSong;
		int closed = 0;
		for (std::set<int>::iterator row = rows.begin(); row != rows.end();
			++row)
			closed += fSong.CloseGaps(*row);
		if (closed > 0)
			ApplyEdit(before);
		return;
	}
	if (strcmp(action, "duplicate-region") == 0) {
		Song before = fSong;
		std::vector<int> which = fSong.SelectedClips();
		if (which.size() == 1)
			fSong.DuplicateClip(index);
		else {
			// Several go as one block, right behind the last of them.
			float start = 0;
			float end = 0;
			fSong.SelectedExtents(&start, &end);
			std::vector<int> made;
			for (size_t i = 0; i < which.size(); i++) {
				Clip copy = fSong.clips[(size_t)which[i]];
				copy.startBeat += end - start;
				made.push_back((int)fSong.clips.size());
				fSong.clips.push_back(copy);
			}
			fSong.PickClips(made);
		}
		ApplyEdit(before);
		return;
	}
	if (strcmp(action, "bounce-regions-unprocessed") == 0
		|| strcmp(action, "bounce-regions-processed") == 0) {
		EngineWork* work = new EngineWork(kWorkBounce);
		work->processing = strcmp(action, "bounce-regions-processed") == 0;
		StartWork(work);
		return;
	}
	if (strcmp(action, "export-region") == 0) {
		AskExport(kExportClip, fSong.clips[(size_t)index].regionId,
			fSong.clips[(size_t)index].name);
		return;
	}
	if (strcmp(action, "uncombine-regions") == 0) {
		EngineClips(engine_uncombine_region);
		return;
	}
	if (strcmp(action, "toggle-region-lock") == 0
		|| strcmp(action, "toggle-opaque-region") == 0
		|| strcmp(action, "set-region-sync-position") == 0
		|| strcmp(action, "remove-region-sync") == 0
		|| strcmp(action, "raise-region") == 0
		|| strcmp(action, "lower-region") == 0
		|| strcmp(action, "raise-region-to-top") == 0
		|| strcmp(action, "lower-region-to-bottom") == 0
		|| strcmp(action, "naturalize-region") == 0
		|| strcmp(action, "reset-region-gain-envelopes") == 0) {
		int op = 0;
		if (strcmp(action, "toggle-opaque-region") == 0)
			op = 1;
		else if (strcmp(action, "set-region-sync-position") == 0)
			op = 2;
		else if (strcmp(action, "remove-region-sync") == 0)
			op = 3;
		else if (strcmp(action, "raise-region") == 0)
			op = 4;
		else if (strcmp(action, "lower-region") == 0)
			op = 5;
		else if (strcmp(action, "raise-region-to-top") == 0)
			op = 6;
		else if (strcmp(action, "lower-region-to-bottom") == 0)
			op = 7;
		else if (strcmp(action, "naturalize-region") == 0)
			op = 8;
		else if (strcmp(action, "reset-region-gain-envelopes") == 0)
			op = 9;
		// Lock and Opaque set them all to what the last one clicked becomes.
		int was = engine_region_flag(
			fSong.clips[(size_t)index].regionId.String(), op);
		float beat = fSong.playhead;
		EngineClips([op, was, beat](const char* id) {
			return engine_region_flag(id, op) == was
				&& engine_region_op(id, op, beat);
		});
		return;
	}
	if (strcmp(action, "multi-duplicate-region") == 0
		|| strcmp(action, "region-fill-track") == 0) {
		int fill = strcmp(action, "region-fill-track") == 0;
		int times = fill ? 1 : atoi(value);
		EngineClips([times, fill](const char* id) {
			return engine_repeat_region(id, times, fill);
		});
		return;
	}
	if (strcmp(action, "sequence-regions") == 0) {
		Song before = Before();
		if (engine_sequence_track(trackName))
			TakeClips(before);
		return;
	}
	if (strcmp(action, "separate-from-loop") == 0
		|| strcmp(action, "separate-from-punch") == 0
		|| strcmp(action, "separate-under-region") == 0) {
		Song before = Before();
		float start = 0;
		float end = 0;
		if (strcmp(action, "separate-from-loop") == 0) {
			if (!fSong.loop) {
				fprintf(stderr, "engine: separate refused\n");
				return;
			}
			start = fSong.loopStart;
			end = fSong.loopEnd;
			if (engine_separate_range(trackName, start, end))
				TakeClips(before);
			return;
		}
		if (strcmp(action, "separate-from-punch") == 0) {
			if (!fPunchOn) {
				fprintf(stderr, "engine: separate refused\n");
				return;
			}
			start = fPunchStart;
			end = fPunchEnd;
			if (engine_separate_range(trackName, start, end))
				TakeClips(before);
			return;
		}
		const Clip& clip = fSong.clips[(size_t)index];
		start = clip.startBeat;
		end = clip.startBeat + clip.lengthBeats;
		bool changed = false;
		for (int i = 0; i < (int)fSong.tracks.size(); i++) {
			if (i == clip.track || fSong.tracks[(size_t)i].midi
				|| fSong.tracks[(size_t)i].bus)
				continue;
			if (engine_separate_range(fSong.tracks[(size_t)i].name.String(),
				start, end))
				changed = true;
		}
		if (changed)
			TakeClips(before);
		return;
	}
	if (strcmp(action, "set-tempo-from-region") == 0) {
		const Clip& clip = fSong.clips[(size_t)index];
		if (engine_tempo_from_bar(clip.startBeat, clip.startBeat + clip.lengthBeats)) {
			fSong.bpm = (float)engine_bpm();
			ReloadRegionBeats();
			InvalidateSong();
		}
		return;
	}
	if (strcmp(action, "set-tempo-from-edit-range") == 0) {
		float start = 0;
		float end = 0;
		if (edit_span(fSong, &start, &end)
			&& engine_tempo_from_bar(start, end)) {
			fSong.bpm = (float)engine_bpm();
			ReloadRegionBeats();
			InvalidateSong();
		}
		return;
	}
	if (strcmp(action, "loop-region") == 0
		|| strcmp(action, "set-loop-from-region") == 0) {
		float start = 0;
		float end = 0;
		fSong.SelectedExtents(&start, &end);
		Song before = fSong;
		fSong.loop = true;
		fSong.loopStart = start;
		fSong.loopEnd = end;
		ApplyEdit(before);
		ApplyLoop();
	}
}

void
MainWindow::BuildMenus()
{
	// Lane 1: Ardour's Session menu. Labels and action names match
	// ardour.menus.in. Mixbus, Vapor, and macOS-only items are omitted.
	BMenu* session = new BMenu("Session");
	add_action(session, "New...", "New", kMsgNewSession, 'N');
	add_action(session, "Open...", "Open", kMsgOpenSession, 'O');
	add_action(session, "Recent...", "Recent", kMsgRecentSession);
	session->AddSeparatorItem();
	add_action(session, "Save", "Save", kMsgSaveSession, 'S');
	add_action(session, "Rename...", "Rename", kMsgRenameSession);
	add_action(session, "Snapshot (keep working on current version) ...",
		"SnapshotStay", kMsgSnapshotStay);
	add_action(session, "Snapshot (switch to new version) ...",
		"SnapshotSwitch", kMsgSnapshotSwitch);
	add_action(session, "Save Session Copy As...", "SaveAs", kMsgSaveAs, 'S',
		B_COMMAND_KEY | B_SHIFT_KEY);
	session->AddSeparatorItem();
	add_action(session, "Add Track or Bus...",
		"AddTrackBus", kMsgAddTrackBus);
	add_action(session, "Import Audio/MIDI files...", "addExistingAudioFiles",
		kMsgImportAudio);
	session->AddSeparatorItem();
	BMenu* exportMenu = new BMenu("Export");
	add_action(exportMenu, "Mixdown to Audio File...", "QuickExport",
		kMsgMenuAction);
	add_action(exportMenu, "Raw Stems (no faders or effects)...", "StemExport", kMsgMenuAction);
	session->AddItem(exportMenu);
	session->AddSeparatorItem();
	add_action(session, "Properties...", "toggle-session-options-editor",
		kMsgMenuAction);
	BMenu* cleanup = new BMenu("Clean-up");
	add_action(cleanup, "Rebuild Peak Files", "CleanupPeakFiles",
		kMsgMenuAction);
	session->AddItem(cleanup);
	session->AddSeparatorItem();
	add_action(session, "Quit", "Quit", B_QUIT_REQUESTED, 'Q');
	fMenu->AddItem(session);

	// Lane 3: Ardour's Edit menu. Cut, Copy, and Paste use the clip clipboard.
	// Split/Separate uses the cut line. Preferences opens the options window.
	BMenu* edit = new BMenu("Edit");
	add_action(edit, "Undo", "undo", kMsgUndo, 'Z');
	add_action(edit, "Redo", "redo", kMsgRedo, 'Z', B_COMMAND_KEY | B_SHIFT_KEY);
	edit->AddSeparatorItem();
	add_action(edit, "Cut", "editor-cut", kMsgMenuAction, 'X');
	add_action(edit, "Copy", "editor-copy", kMsgMenuAction, 'C');
	add_action(edit, "Paste", "editor-paste", kMsgMenuAction, 'V');
	edit->AddSeparatorItem();
	add_action(edit, "Cut/Paste Range Section to Playhead", "cut-paste-section",
		kMsgMenuAction);
	add_action(edit, "Copy/Paste Range Section to Playhead",
		"copy-paste-section", kMsgMenuAction);
	add_action(edit, "Delete Range Section", "delete-section", kMsgMenuAction);
	edit->AddSeparatorItem();
	BMenu* select = new BMenu("Select");
	add_action(select, "Select All Clips", "select-all-objects", kMsgMenuAction,
		'A');
	add_action(select, "Select All Tracks", "select-all-tracks", kMsgMenuAction,
		'A', B_COMMAND_KEY | B_SHIFT_KEY);
	add_action(select, "Deselect All", "deselect-all", kMsgMenuAction);
	add_action(select, "Invert Selection", "invert-selection", kMsgMenuAction);
	select->AddSeparatorItem();
	add_action(select, "Select All Before Playhead",
		"select-all-before-edit-cursor", kMsgMenuAction);
	add_action(select, "Select All After Playhead",
		"select-all-after-edit-cursor", kMsgMenuAction);
	add_action(select, "Select All in Loop Range", "select-all-in-loop-range",
		kMsgMenuAction);
	add_action(select, "Select All in Punch Range", "select-all-in-punch-range",
		kMsgMenuAction);
	select->AddSeparatorItem();
	add_action(select, "Set Range to Loop Range", "select-loop-range",
		kMsgMenuAction);
	add_action(select, "Set Range to Punch Range", "select-punch-range",
		kMsgMenuAction);
	add_action(select, "Set Range to Selected Regions", "select-from-regions",
		kMsgMenuAction);
	select->AddSeparatorItem();
	add_action(select, "Move Range Start to Previous Region Boundary",
		"move-range-start-to-previous-region-boundary", kMsgMenuAction);
	add_action(select, "Move Range Start to Next Region Boundary",
		"move-range-start-to-next-region-boundary", kMsgMenuAction);
	add_action(select, "Move Range End to Previous Region Boundary",
		"move-range-end-to-previous-region-boundary", kMsgMenuAction);
	add_action(select, "Move Range End to Next Region Boundary",
		"move-range-end-to-next-region-boundary", kMsgMenuAction);
	select->AddSeparatorItem();
	add_action(select, "Start Range", "start-range", kMsgMenuAction);
	add_action(select, "Finish Range", "finish-range", kMsgMenuAction);
	select->AddSeparatorItem();
	add_action(select, "Select Next Track or Bus", "select-next-route",
		kMsgMenuAction);
	add_action(select, "Select Previous Track or Bus", "select-prev-route",
		kMsgMenuAction);
	edit->AddItem(select);
	edit->AddSeparatorItem();
	add_action(edit, "Delete", "editor-delete", kMsgDeleteClip);
	add_action(edit, "Crop", "editor-crop", kMsgMenuAction);
	add_action(edit, "Split/Separate", "split-region", kMsgCut);
	BMenu* separate = new BMenu("Separate");
	add_action(separate, "Separate Under", "separate-under-region",
		kMsgMenuAction);
	add_action(separate, "Separate Using Loop Range", "separate-from-loop",
		kMsgMenuAction);
	add_action(separate, "Separate Using Punch Range", "separate-from-punch",
		kMsgMenuAction);
	edit->AddItem(separate);
	BMenu* consolidate = new BMenu("Consolidate");
	add_action(consolidate, "Consolidate Range", "editor-consolidate",
		kMsgMenuAction);
	add_action(consolidate, "Consolidate Range (with processing)",
		"editor-consolidate-with-processing", kMsgMenuAction);
	add_action(consolidate, "Combine", "combine-regions", kMsgMenuAction);
	add_action(consolidate, "Uncombine", "uncombine-regions", kMsgMenuAction);
	edit->AddItem(consolidate);
	BMenu* align = new BMenu("Align");
	add_action(align, "Align Start", "align-regions-start", kMsgMenuAction);
	add_action(align, "Align End", "align-regions-end", kMsgMenuAction);
	add_action(align, "Align Sync", "align-regions-sync", kMsgMenuAction);
	add_action(align, "Align Sync to Cut Line", "align-regions-sync-relative",
		kMsgMenuAction);
	edit->AddItem(align);
	BMenu* fade = new BMenu("Fade");
	add_action(fade, "Set Fade Lengths...", "set-fade-in-length", kMsgMenuAction);
	add_action(fade, "Fade In", "toggle-region-fade-in", kMsgMenuAction);
	add_action(fade, "Fade Out", "toggle-region-fade-out", kMsgMenuAction);
	edit->AddItem(fade);
	edit->AddSeparatorItem();
	BMenu* grid = new BMenu("Snap Grid");
	add_action(grid, "Previous Grid", "prev-grid-choice",
		kMsgMenuAction);
	add_action(grid, "Next Grid", "next-grid-choice",
		kMsgMenuAction);
	grid->AddSeparatorItem();
	add_action(grid, "No Grid", "grid-type-none", kMsgMenuAction);
	add_action(grid, "Bar", "grid-type-bar", kMsgMenuAction);
	add_action(grid, "1/4 Note", "grid-type-beat", kMsgMenuAction);
	add_action(grid, "1/8 Note", "grid-type-halves", kMsgMenuAction);
	add_action(grid, "1/16 Note", "grid-type-quarters", kMsgMenuAction);
	add_action(grid, "1/32 Note", "grid-type-eighths", kMsgMenuAction);
	add_action(grid, "1/64 Note", "grid-type-asixteenthbeat", kMsgMenuAction);
	add_action(grid, "1/128 Note", "grid-type-thirtyseconds", kMsgMenuAction);
	BMenu* triplets = new BMenu("Triplets");
	add_action(triplets, "1/3 (8th triplet)", "grid-type-thirds", kMsgMenuAction);
	add_action(triplets, "1/6 (16th triplet)", "grid-type-sixths",
		kMsgMenuAction);
	add_action(triplets, "1/12 (32nd triplet)", "grid-type-twelfths",
		kMsgMenuAction);
	add_action(triplets, "1/24 (64th triplet)", "grid-type-twentyfourths",
		kMsgMenuAction);
	grid->AddItem(triplets);
	BMenu* quintuplets = new BMenu("Quintuplets");
	add_action(quintuplets, "1/5 (8th quintuplet)", "grid-type-fifths",
		kMsgMenuAction);
	add_action(quintuplets, "1/10 (16th quintuplet)", "grid-type-tenths",
		kMsgMenuAction);
	add_action(quintuplets, "1/20 (32nd quintuplet)", "grid-type-twentieths",
		kMsgMenuAction);
	grid->AddItem(quintuplets);
	BMenu* septuplets = new BMenu("Septuplets");
	add_action(septuplets, "1/7 (8th septuplet)", "grid-type-sevenths",
		kMsgMenuAction);
	add_action(septuplets, "1/14 (16th septuplet)", "grid-type-fourteenths",
		kMsgMenuAction);
	add_action(septuplets, "1/28 (32nd septuplet)", "grid-type-twentyeighths",
		kMsgMenuAction);
	grid->AddItem(septuplets);
	add_action(grid, "Timecode", "grid-type-timecode", kMsgMenuAction);
	add_action(grid, "MinSec", "grid-type-minsec", kMsgMenuAction);
	add_action(grid, "CD Frames", "grid-type-cdframe", kMsgMenuAction);
	edit->AddItem(grid);
	edit->AddSeparatorItem();
	BMenu* tempo = new BMenu("Tempo");
	add_action(tempo, "Set Tempo from Region = Bar", "set-tempo-from-region",
		kMsgMenuAction);
	add_action(tempo, "Set Tempo from Edit Range = Bar",
		"set-tempo-from-edit-range", kMsgMenuAction);
	edit->AddItem(tempo);
	add_action(edit, "Show Automation", "show-touched-automation",
		kMsgMenuAction);
	edit->AddSeparatorItem();
	add_action(edit, "Preferences...", "menu-show-preferences", kMsgOptions);
	fMenu->AddItem(edit);

	// Lane 4: Ardour's Region menu. Mute toggles the selected clip.
	// Remove deletes it.
	BMenu* region = new BMenu("Region");
	add_action(region, "Play Selected Regions", "play-selected-regions",
		kMsgMenuAction);
	region->AddSeparatorItem();
	add_action(region, "Group Regions on Track", "group-selected-regions",
		kMsgMenuAction);
	add_action(region, "Ungroup Regions on Track", "ungroup-selected-regions",
		kMsgMenuAction);
	region->AddSeparatorItem();
	add_action(region, "Loop", "loop-region", kMsgMenuAction);
	add_action(region, "Rename...", "rename-region", kMsgMenuAction);
	add_action(region, "Measure Loudness", "loudness-analyze-region",
		kMsgMenuAction);
	BMenu* regionEdit = new BMenu("Edit");
	add_action(regionEdit, "Combine", "combine-regions", kMsgMenuAction);
	add_action(regionEdit, "Uncombine", "uncombine-regions", kMsgMenuAction);
	add_action(regionEdit, "Pitch Shift...", "pitch-shift-region",
		kMsgMenuAction);
	add_action(regionEdit, "Split at Percussion Onsets",
		"split-region-at-transients", kMsgMenuAction);
	add_action(regionEdit, "Make Mono Regions", "split-multichannel-region",
		kMsgMenuAction);
	add_action(regionEdit, "Close Gaps", "close-region-gaps", kMsgMenuAction);
	add_action(regionEdit, "Place Transient", "place-transient", kMsgMenuAction);
	add_action(regionEdit, "Strip Silence", "strip-region-silence",
		kMsgMenuAction);
	add_action(regionEdit, "Reverse", "reverse-region", kMsgMenuAction);
	region->AddItem(regionEdit);
	BMenu* layering = new BMenu("Layering");
	add_action(layering, "Raise to Top", "raise-region-to-top", kMsgMenuAction);
	add_action(layering, "Raise", "raise-region", kMsgMenuAction);
	add_action(layering, "Lower", "lower-region", kMsgMenuAction);
	add_action(layering, "Lower to Bottom", "lower-region-to-bottom",
		kMsgMenuAction);
	region->AddItem(layering);
	BMenu* regionMidi = new BMenu("MIDI");
	add_action(regionMidi, "Transpose...", "transpose-region", kMsgMenuAction);
	add_action(regionMidi, "Insert Patch Change...", "insert-patch-change",
		kMsgMenuAction);
	add_action(regionMidi, "Quantize to Snap Grid", "quantize-region", kMsgMenuAction);
	add_action(regionMidi, "Legatize", "legatize-region", kMsgMenuAction);
	add_action(regionMidi, "Remove Overlap", "remove-overlap", kMsgMenuAction);
	add_action(regionMidi, "Reverse Note Order", "transform-region", kMsgMenuAction);
	add_action(regionMidi, "Unlink Region", "fork-region",
		kMsgMenuAction);
	add_action(regionMidi, "Deinterlace Into Layers", "deinterlace-midi",
		kMsgMenuAction);
	region->AddItem(regionMidi);
	BMenu* gain = new BMenu("Gain");
	add_action(gain, "Opaque", "toggle-opaque-region", kMsgMenuAction);
	add_action(gain, "Mute", "toggle-region-mute", kMsgMenuAction);
	add_action(gain, "Normalize", "normalize-region", kMsgMenuAction);
	add_action(gain, "Boost Gain", "boost-region-gain", kMsgMenuAction);
	add_action(gain, "Cut Gain", "cut-region-gain", kMsgMenuAction);
	add_action(gain, "Reset Gain", "reset-region-gain", kMsgMenuAction);
	add_action(gain, "Reset Envelope", "reset-region-gain-envelopes",
		kMsgMenuAction);
	add_action(gain, "Invert Polarity", "toggle-region-polarity",
		kMsgMenuAction);
	region->AddItem(gain);
	BMenu* position = new BMenu("Position");
	add_action(position, "Move to Original Position", "naturalize-region",
		kMsgMenuAction);
	add_action(position, "Snap Position to Grid", "snap-regions-to-grid",
		kMsgMenuAction);
	position->AddSeparatorItem();
	add_action(position, "Align Start", "align-regions-start", kMsgMenuAction);
	add_action(position, "Align End", "align-regions-end", kMsgMenuAction);
	add_action(position, "Align Sync", "align-regions-sync", kMsgMenuAction);
	position->AddSeparatorItem();
	add_action(position, "Lock (toggle)", "toggle-region-lock", kMsgMenuAction);
	add_action(position, "Set Sync Position", "set-region-sync-position",
		kMsgMenuAction);
	add_action(position, "Remove Sync", "remove-region-sync", kMsgMenuAction);
	position->AddSeparatorItem();
	add_action(position, "Nudge Later", "nudge-forward", kMsgMenuAction);
	add_action(position, "Nudge Earlier", "nudge-backward", kMsgMenuAction);
	position->AddSeparatorItem();
	add_action(position, "Sequence Regions", "sequence-regions", kMsgMenuAction);
	region->AddItem(position);
	BMenu* trim = new BMenu("Trim");
	add_action(trim, "Trim Start to Playhead", "trim-front", kMsgMenuAction);
	add_action(trim, "Trim End to Playhead", "trim-back", kMsgMenuAction);
	add_action(trim, "Trim to Loop", "trim-region-to-loop", kMsgMenuAction);
	add_action(trim, "Trim to Punch", "trim-region-to-punch", kMsgMenuAction);
	add_action(trim, "Trim to Previous", "trim-to-previous-region",
		kMsgMenuAction);
	add_action(trim, "Trim to Next", "trim-to-next-region", kMsgMenuAction);
	region->AddItem(trim);
	BMenu* ranges = new BMenu("Ranges");
	add_action(ranges, "Set Loop Range", "set-loop-from-region", kMsgMenuAction);
	add_action(ranges, "Set Punch", "set-punch-from-region", kMsgMenuAction);
	add_action(ranges, "Set Range Selection", "set-selection-from-region",
		kMsgMenuAction);
	region->AddItem(ranges);
	BMenu* fades = new BMenu("Fades");
	add_action(fades, "Fade In", "toggle-region-fade-in", kMsgMenuAction);
	add_action(fades, "Fade Out", "toggle-region-fade-out", kMsgMenuAction);
	region->AddItem(fades);
	BMenu* duplicate = new BMenu("Duplicate");
	add_action(duplicate, "Duplicate", "duplicate-region", kMsgMenuAction);
	add_action(duplicate, "Multi-Duplicate...", "multi-duplicate-region",
		kMsgMenuAction);
	add_action(duplicate, "Fill Track", "region-fill-track", kMsgMenuAction);
	region->AddItem(duplicate);
	add_action(region, "Export Raw Audio (no faders or effects)...", "export-region", kMsgMenuAction);
	add_action(region, "Bounce (without processing)",
		"bounce-regions-unprocessed", kMsgMenuAction);
	add_action(region, "Bounce (with processing)", "bounce-regions-processed",
		kMsgMenuAction);
	region->AddSeparatorItem();
	add_action(region, "Remove", "remove-region", kMsgDeleteClip);
	fMenu->AddItem(region);

	// Studio One's Song menu. Setup opens the song window.
	BMenu* song = new BMenu("Song");
	add_action(song, "Song Setup...", "song-setup", kMsgSongSetup, '.');
	song->AddSeparatorItem();
	add_action(song, "Export Mixdown...", "export-mixdown", kMsgMenuAction, 'E');
	add_action(song, "Export Raw Stems (no faders or effects)...", "export-stems", kMsgMenuAction, 'E',
		B_COMMAND_KEY | B_SHIFT_KEY);
	fMenu->AddItem(song);

	// Lane 5: Ardour's Track menu. Mixbus-only items are omitted.
	// Import stays on Session, where stock Ardour puts it.
	BMenu* track = new BMenu("Track");
	add_action(track, "Add Track or Bus...", "AddTrackBus",
		kMsgAddTrackBus);
	add_action(track, "Rename Track...", "rename-track", kMsgMenuAction);
	add_action(track, "Duplicate Selected Tracks", "duplicate-routes",
		kMsgMenuAction);
	fPlaylistMenu = new BMenu("Playlist");
	track->AddItem(fPlaylistMenu);
	track->AddSeparatorItem();
	add_action(track, "Toggle Record Enable", "track-record-enable-toggle",
		kMsgMenuAction);
	add_action(track, "Toggle Solo", "track-solo-toggle", kMsgMenuAction);
	add_action(track, "Toggle Mute", "track-mute-toggle", kMsgMenuAction);
	track->AddSeparatorItem();
	add_action(track, "Insert Time", "insert-time", kMsgMenuAction);
	add_action(track, "Remove Time", "remove-time", kMsgMenuAction);
	add_action(track, "Remove Gaps", "remove-gaps", kMsgMenuAction);
	track->AddSeparatorItem();
	add_action(track, "Move Selected Tracks Up", "move-selected-tracks-up",
		kMsgMenuAction);
	add_action(track, "Move Selected Tracks Down", "move-selected-tracks-down",
		kMsgMenuAction);
	BMenu* height = new BMenu("Height");
	add_action(height, "Largest", "track-height-largest", kMsgMenuAction);
	add_action(height, "Larger", "track-height-larger", kMsgMenuAction);
	add_action(height, "Large", "track-height-large", kMsgMenuAction);
	add_action(height, "Normal", "track-height-normal", kMsgMenuAction);
	add_action(height, "Small", "track-height-small", kMsgMenuAction);
	track->AddItem(height);
	track->AddSeparatorItem();
	add_action(track, "Remove Selected Tracks", "remove-track",
		kMsgMenuAction);
	fMenu->AddItem(track);

	// Lane 2: Ardour's Transport menu. The disabled skip-playback item
	// and the second Follow Range entry in ardour.menus.in are omitted.
	BMenu* transport = new BMenu("Transport");
	add_action(transport, "Start/Stop", "ToggleRoll", kMsgPlay);
	BMenu* play = new BMenu("Play");
	add_action(play, "Play Selection", "PlaySelection", kMsgMenuAction);
	add_action(play, "Solo Selection", "solo-selection", kMsgMenuAction);
	add_action(play, "Play w/Preroll", "PlayPreroll", kMsgMenuAction);
	add_action(play, "Play and Return Here",
		"play-from-edit-point-and-return", kMsgMenuAction);
	add_action(play, "Play Loop Range", "Loop", kMsgMenuAction);
	transport->AddItem(play);
	add_action(transport, "Start Recording", "record-roll", kMsgMenuAction);
	add_action(transport, "Stop and Forget Capture", "ToggleRollForgetCapture",
		kMsgMenuAction);
	add_action(transport, "Enable Record", "Record", kMsgMenuAction);
	add_action(transport, "Record w/Preroll", "RecordPreroll", kMsgMenuAction);
	add_action(transport, "Record w/Count-In", "RecordCountIn", kMsgMenuAction);
	transport->AddSeparatorItem();
	add_action(transport, "Forward", "Forward", kMsgMenuAction);
	add_action(transport, "Rewind", "Rewind", kMsgRewind);
	transport->AddSeparatorItem();
	add_action(transport, "Set Loop from Selection", "set-loop-from-edit-range",
		kMsgMenuAction);
	add_action(transport, "Set Punch from Selection",
		"set-punch-from-edit-range", kMsgMenuAction);
	add_action(transport, "Set Session Start/End from Selection",
		"set-session-from-edit-range", kMsgMenuAction);
	BMenu* playhead = new BMenu("Playhead");
	add_action(playhead, "Playhead to Mouse", "set-playhead", kMsgMenuAction);
	add_action(playhead, "Playhead to Cut Line", "playhead-to-edit",
		kMsgMenuAction);
	add_action(playhead, "Center Playhead", "center-playhead", kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Nudge Playhead Forward", "nudge-playhead-forward",
		kMsgMenuAction);
	add_action(playhead, "Nudge Playhead Backward", "nudge-playhead-backward",
		kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Move to Next Transient", "tab-to-transient-forwards",
		kMsgMenuAction);
	add_action(playhead, "Move to Previous Transient",
		"tab-to-transient-backwards", kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Playhead to Next Grid", "playhead-forward-to-grid",
		kMsgMenuAction);
	add_action(playhead, "Playhead to Previous Grid",
		"playhead-backward-to-grid", kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Playhead to Next Region Boundary",
		"playhead-to-next-region-boundary", kMsgMenuAction);
	add_action(playhead, "Playhead to Previous Region Boundary",
		"playhead-to-previous-region-boundary", kMsgMenuAction);
	add_action(playhead, "Playhead to Next Region Boundary (No Track Selection)",
		"playhead-to-next-region-boundary-noselection", kMsgMenuAction);
	add_action(playhead, "Playhead to Previous Region Boundary (No Track Selection)",
		"playhead-to-previous-region-boundary-noselection", kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Jump to Next Mark", "jump-forward-to-mark",
		kMsgMenuAction);
	add_action(playhead, "Jump to Previous Mark", "jump-backward-to-mark",
		kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Jump to Loop Start", "jump-to-loop-start",
		kMsgMenuAction);
	add_action(playhead, "Jump to Loop End", "jump-to-loop-end", kMsgMenuAction);
	playhead->AddSeparatorItem();
	add_action(playhead, "Go to Zero", "GotoZero", kMsgRewind);
	add_action(playhead, "Go to Start of First Clip", "GotoStart", kMsgMenuAction);
	add_action(playhead, "Go to End", "GotoEnd", kMsgMenuAction);
	transport->AddItem(playhead);
	BMenu* markers = new BMenu("Markers");
	add_action(markers, "Add Mark from Playhead", "add-location-from-playhead",
		kMsgMenuAction);
	add_action(markers, "Remove Mark at Playhead",
		"remove-location-from-playhead", kMsgMenuAction);
	add_action(markers, "Toggle Mark at Playhead",
		"toggle-location-at-playhead", kMsgMenuAction);
	markers->AddSeparatorItem();
	for (int mark = 1; mark <= 9; mark++) {
		char label[32];
		char action[32];
		snprintf(label, sizeof(label), "Locate to Mark %d", mark);
		snprintf(action, sizeof(action), "goto-mark-%d", mark);
		add_action(markers, label, action, kMsgMenuAction);
	}
	markers->AddSeparatorItem();
	add_action(markers, "Set Session Start from Playhead",
		"set-session-start-from-playhead", kMsgMenuAction);
	add_action(markers, "Set Session End from Playhead",
		"set-session-end-from-playhead", kMsgMenuAction);
	transport->AddItem(markers);
	transport->AddSeparatorItem();
	add_action(transport, "Punch In/Out", "TogglePunch", kMsgMenuAction);
	add_action(transport, "Auto Return", "ToggleAutoReturn", kMsgMenuAction);
	add_action(transport, "Click", "ToggleClick", kMsgMenuAction);
	add_action(transport, "Follow Playhead", "toggle-follow-playhead",
		kMsgMenuAction);
	add_action(transport, "Panic (Send MIDI all-notes-off)", "panic",
		kMsgMenuAction);
	fMenu->AddItem(transport);

	// Lane 6: Ardour's View menu. Show Editor Mixer toggles the console.
	BMenu* view = new BMenu("View");
	BMenu* automation = new BMenu("Automation");
	add_action(automation, "Show Automation",
		"toggle-all-existing-automation", kMsgMenuAction);
	add_action(automation, "Add Volume Point at Playhead", "auto-point", kMsgMenuAction);
	add_action(automation, "Add Pan Point at Playhead", "auto-point-pan", kMsgMenuAction);
	add_action(automation, "Add Effect Point at Playhead", "auto-point-plugin",
		kMsgMenuAction);
	view->AddItem(automation);
	view->AddSeparatorItem();
	BMenu* primary = new BMenu("Clock");
	add_action(primary, "Timecode", "primary-clock-timecode", kMsgMenuAction);
	add_action(primary, "Bars Beats", "primary-clock-bbt", kMsgMenuAction);
	add_action(primary, "Minutes Seconds", "primary-clock-minsec",
		kMsgMenuAction);
	add_action(primary, "Samples", "primary-clock-samples", kMsgMenuAction);
	view->AddItem(primary);
	add_action(view, "Show Markers", "toggle-marker-ruler", kMsgMenuAction);
	view->AddSeparatorItem();
	BMenu* zoom = new BMenu("Zoom");
	add_action(zoom, "Zoom In", "temporal-zoom-in", kMsgMenuAction);
	add_action(zoom, "Zoom Out", "temporal-zoom-out", kMsgMenuAction);
	add_action(zoom, "Zoom to Session", "zoom-to-session", kMsgMenuAction);
	add_action(zoom, "Zoom to Extents", "zoom-to-extents", kMsgMenuAction);
	add_action(zoom, "Zoom to Selection", "zoom-to-selection", kMsgMenuAction);
	add_action(zoom, "Previous Zoom", "toggle-zoom", kMsgMenuAction);
	add_action(zoom, "Expand Track Height", "expand-tracks", kMsgMenuAction);
	add_action(zoom, "Shrink Track Height", "shrink-tracks", kMsgMenuAction);
	view->AddItem(zoom);
	BMenu* scroll = new BMenu("Scroll");
	add_action(scroll, "Scroll Tracks Down", "scroll-tracks-down",
		kMsgMenuAction);
	add_action(scroll, "Scroll Tracks Up", "scroll-tracks-up", kMsgMenuAction);
	add_action(scroll, "Scroll Forward", "scroll-forward", kMsgMenuAction);
	add_action(scroll, "Scroll Backward", "scroll-backward", kMsgMenuAction);
	view->AddItem(scroll);
	view->AddSeparatorItem();
	BMenu* saved = new BMenu("Editor Views");
	for (int state = 1; state <= 12; state++) {
		char saveLabel[32];
		char gotoLabel[32];
		char saveAction[32];
		char gotoAction[32];
		snprintf(saveLabel, sizeof(saveLabel), "Save View %d", state);
		snprintf(gotoLabel, sizeof(gotoLabel), "Go to View %d", state);
		snprintf(saveAction, sizeof(saveAction), "save-visual-state-%d", state);
		snprintf(gotoAction, sizeof(gotoAction), "goto-visual-state-%d", state);
		add_action(saved, saveLabel, saveAction, kMsgMenuAction);
		add_action(saved, gotoLabel, gotoAction, kMsgMenuAction);
	}
	view->AddItem(saved);
	view->AddSeparatorItem();
	fTipsItem = add_action(view, "Tool Tips", "toggle-tool-tips",
		kMsgMenuAction);
	fTipsItem->SetMarked(true);
	fMixerItem = add_action(view, "Show Editor Mixer", "show-editor-mixer",
		kMsgToggleMixer);
	fMixerItem->SetMarked(true);
	fMenu->AddItem(view);

	// Lane 7: Ardour's Window menu. Audio/MIDI Setup and Preferences > Show open
	// the options window.
	BMenu* window = new BMenu("Window");
	add_action(window, "Audio/MIDI Setup...", "toggle-audio-midi-setup",
		kMsgOptions);
	window->AddSeparatorItem();
	BMenu* mixerMenu = new BMenu("Mixer");
	add_action(mixerMenu, "Show Mixer", "show-mixer", kMsgMenuAction);
	add_action(mixerMenu, "Hide", "hide-mixer", kMsgMenuAction);
	add_action(mixerMenu, "Attach", "attach-mixer", kMsgMenuAction);
	add_action(mixerMenu, "Detach", "detach-mixer", kMsgMenuAction);
	window->AddItem(mixerMenu);
	window->AddSeparatorItem();
	add_action(window, "Audio Connections...", "toggle-audio-connection-manager",
		kMsgMenuAction);
	fMenu->AddItem(window);

	// Lane 8: Ardour's Help menu. The links open in the browser.
	BMenu* help = new BMenu("Help");
	add_action(help, "About", "toggle-about", kMsgMenuAction);
	add_action(help, "MediaWerks Guide", "reference", kMsgMenuAction);
	add_action(help, "Kanso Forum", "forums", kMsgMenuAction);
	add_action(help, "Report a Bug", "tracker", kMsgMenuAction);
	add_action(help, "Kanso Website", "website", kMsgMenuAction);
	fMenu->AddItem(help);

	set_menu_targets(fMenu, this);
}

void
MainWindow::Show()
{
	// Layout while this thread still holds the lock taken in the constructor.
	// BWindow::Show() starts the window thread and drops that lock.
	// Painting happens on that thread. A fill sent outside an update is
	// clipped away while the show's update is still pending.
	Relayout();
	if (fArrange != NULL)
		fArrange->MakeFocus(true);
	BWindow::Show();
	PostMessage(kMsgPaint);
}

void
MainWindow::SyncPaint()
{
	// Finish the show update on the window thread, then ask for a fresh one.
	EnableUpdates();
	Sync();
	if (NeedsUpdate()) {
		BMessage update(_UPDATE_);
		BWindow::DispatchMessage(&update, this);
	}

	Relayout();
	InvalidateSong();
	Sync();
	UpdateIfNeeded();
}

float
MainWindow::MenuHeight() const
{
	float height = fMenu != NULL ? fMenu->Bounds().Height() : 22;
	if (height < 8)
		height = 22;
	return height;
}

void
MainWindow::Relayout()
{
	float width = Bounds().Width();
	float height = Bounds().Height();
	float menuH = MenuHeight();
	const float transportH = 64;
	const float trackW = 196;
	const float inspectorW = 268;
	bool docked = fMixerOpen && !fMixerDetached;
	float splitH = docked ? 6 : 0;

	fMenu->MoveTo(0, 0);
	fMenu->ResizeTo(width, menuH);

	float y = menuH;
	fTransport->MoveTo(0, y);
	fTransport->ResizeTo(width, transportH);
	y += transportH;

	float bodyH = height - y;
	if (bodyH < 80)
		bodyH = 80;

	float mixerH = 0;
	if (docked) {
		mixerH = fMixerHeight;
		if (mixerH < 120)
			mixerH = 120;
		if (bodyH - mixerH - splitH < 160)
			mixerH = bodyH - splitH - 160;
		if (mixerH < 90)
			mixerH = 90;
		fMixerHeight = mixerH;
	}
	float arrangeH = bodyH - mixerH - splitH;
	if (arrangeH < 40)
		arrangeH = 40;

	float arrangeW = width - trackW - inspectorW;
	if (arrangeW < 160)
		arrangeW = 160;

	fTracks->MoveTo(0, y);
	fTracks->ResizeTo(trackW, arrangeH);
	fArrange->MoveTo(trackW, y);
	fArrange->ResizeTo(arrangeW, arrangeH);
	if (fSong.scrollY > fArrange->MaxScrollY())
		fSong.scrollY = fArrange->MaxScrollY();
	fInspector->MoveTo(trackW + arrangeW, y);
	fInspector->ResizeTo(width - trackW - arrangeW, bodyH);

	if (docked) {
		fSplit->MoveTo(0, y + arrangeH);
		fSplit->ResizeTo(trackW + arrangeW, splitH);
		fMixer->MoveTo(0, y + arrangeH + splitH);
		fMixer->ResizeTo(trackW + arrangeW, mixerH);
		if (fSplit->IsHidden())
			fSplit->Show();
		if (fMixer->IsHidden())
			fMixer->Show();
	} else if (!fMixerDetached) {
		if (!fSplit->IsHidden())
			fSplit->Hide();
		if (!fMixer->IsHidden())
			fMixer->Hide();
	} else if (!fSplit->IsHidden()) {
		fSplit->Hide();
	}
}

void
MainWindow::FrameResized(float newWidth, float newHeight)
{
	(void)newWidth;
	(void)newHeight;
	Relayout();
	BWindow::FrameResized(newWidth, newHeight);
}

bool
MainWindow::QuitRequested()
{
	if (!SaveFirst())
		return false;
	// engine_shutdown() stops an import and waits for it.
	fImports.clear();
	engine_import_cancel();
	if (fImportWindow != NULL && fImportWindow->Lock())
		fImportWindow->Quit();
	fImportWindow = NULL;
	plugin_editors_shutdown();
	delete fPluginRunner;
	fPluginRunner = NULL;
	delete fBackupRunner;
	fBackupRunner = NULL;
	delete fRunner;
	fRunner = NULL;
	if (fMixerWindow != NULL) {
		fMixerWindow->AllowQuit();
		fMixer = NULL;
		fMixerWindow->PostMessage(B_QUIT_REQUESTED);
		fMixerWindow = NULL;
		fMixerDetached = false;
	}
	// A file panel only hides when it is asked to quit, and answers no, which
	// would stop the whole application from quitting.
	delete fOpenPanel;
	fOpenPanel = NULL;
	delete fImportPanel;
	fImportPanel = NULL;
	delete fExportPanel;
	fExportPanel = NULL;
	// ~MainWindow() tells the application, which then quits.
	return true;
}

static int
track_named(const Song& song, const char* name)
{
	if (name == NULL || name[0] == '\0')
		return -1;
	for (int i = 0; i < (int)song.tracks.size(); i++) {
		if (song.tracks[(size_t)i].name == name)
			return i;
	}
	return -1;
}

// index is tracks.size() for the master strip. Arrange lanes stay below that.
static Track*
strip_named(Song& song, const char* name, int* index)
{
	int found = track_named(song, name);
	if (found >= 0) {
		if (index != NULL)
			*index = found;
		return &song.tracks[(size_t)found];
	}
	if (name != NULL && song.hasMaster && song.master.name == name) {
		if (index != NULL)
			*index = (int)song.tracks.size();
		return &song.master;
	}
	if (index != NULL)
		*index = -1;
	return NULL;
}

void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPaint:
			SyncPaint();
			break;
		case kMsgInvalidate:
			InvalidateSong();
			break;
		case kMsgAttachMixer:
			AttachMixer();
			break;
		case kMsgConsoleDrop:
		{
			BPoint where;
			if (message->FindPoint("where", &where) == B_OK)
				EndConsoleDrag(where);
			break;
		}
		case kMsgEndDrag:
		{
			BPoint where;
			if (message->FindPoint("where", &where) == B_OK)
				EndDrag(where);
			break;
		}
		case kMsgPluginPump:
			plugin_editors_pump();
			plugin_sync_transport(fPlaying, fSong);
			engine_keep_clean();
			SyncDirty();
			if (engine_audio_lost()) {
				tell_audio("The sound card stopped. It may have been "
					"unplugged.");
				RestartAudio();
			}
			if (fMixer != NULL && !fMixer->IsHidden()) {
				static int knobTick = 0;
				if (++knobTick >= 3) {
					knobTick = 0;
					fMixer->FollowKnobs();
				}
				if (fMixerDetached && fMixerWindow != NULL)
					fMixerWindow->PostMessage(kMsgMeters);
				else
					fMixer->PumpMeters();
			}
			{
				// The pump is 40 ms. The corner only needs a fresh sample
				// a few times a second.
				static int loadTick = 0;
				if (++loadTick >= 10 && fTransport != NULL) {
					loadTick = 0;
					float cpu = 0;
					int latency = 0;
					int xruns = 0;
					if (engine_pipeline(&cpu, &latency, &xruns))
						fTransport->SetPipeline(cpu, latency, xruns);
				}
			}
			break;
		case kMsgTick:
			if (!fPlaying)
				break;
			{
			float previous = fSong.playhead;
			if (engine_ok()) {
				float next = (float)engine_playhead_beats();
				if (fSong.loop && next + 0.5f < previous)
					fprintf(stderr, "engine: loop wrap %.2f\n", next);
				fSong.playhead = next;
			} else {
				fSong.playhead += fSong.bpm / 60.f * 0.05f;
				if (fSong.loop && fSong.playhead >= fSong.loopEnd)
					fSong.playhead = fSong.loopStart;
				else if (fSong.playhead > fSong.SongBeats() + 8)
					fSong.playhead = 0;
			}
			if (fArrange != NULL && fSong.followPlayhead) {
				float head = fSong.playhead * fSong.beatWidth;
				float viewW = fArrange->Bounds().Width();
				float target = fScrollX;
				if (head - fScrollX > viewW - 48)
					target = head - viewW * 0.3f;
				else if (head - fScrollX < 0)
					target = head;
				if (target != fScrollX)
					SetScrollX(target);
			}
			InvalidatePlayhead(previous, fSong.playhead);
			}
			break;
		case kMsgBackup:
			// An import or export has the engine.
			if (fImporting || !options().backup || !engine_ok())
				break;
			SyncDirty();
			if (fDirty)
				engine_backup();
			break;
		case kMsgPlay:
			TogglePlay();
			break;
		case kMsgEngine:
			UpdateTitle();
			LoadArrangement();
			InvalidateSong();
			TellAudioProblem();
			break;
		case kMsgStop:
			Stop();
			break;
		case kMsgRewind:
			Rewind();
			break;
		case kMsgToggleMixer:
			SetMixerOpen(!fMixerOpen);
			break;
		case kMsgAddTrack:
			AddTrack();
			break;
		case kMsgNewSession:
			if (!ActivateDialog(fNewDialog)) {
				fNewDialog = show_new_session(BMessenger(this), Frame(),
					options().projects.c_str());
			}
			break;
		case kMsgOpenSession:
			ShowOpenPanel();
			break;
		case kMsgRecentSession:
			if (!ActivateDialog(fRecentDialog))
				fRecentDialog = show_recent_sessions(BMessenger(this), Frame());
			break;
		case B_SAVE_REQUESTED:
		case kMsgSaveSession:
			if (engine_ok() && !engine_save()) {
				tell_problem("The session was not saved.");
				break;
			}
			MarkClean();
			break;
		case kMsgSaveAs:
			if (!ActivateDialog(fSaveAsDialog)) {
				BString parent = parent_folder(fSessionFolder);
				fSaveAsDialog = show_save_as(BMessenger(this), Frame(),
					fSessionName.String(), parent.String());
			}
			break;
		case kMsgRenameSession:
			if (!ActivateDialog(fPromptDialog)) {
				fPromptDialog = show_prompt(BMessenger(this), Frame(),
					"Rename Session", "New session name",
					fSessionName.String(), 0);
			}
			break;
		case kMsgSnapshotStay:
		case kMsgSnapshotSwitch:
			if (!ActivateDialog(fPromptDialog)) {
				bool switchTo = message->what == kMsgSnapshotSwitch;
				char stamp[32];
				time_t now = time(NULL);
				struct tm local;
				localtime_r(&now, &local);
				strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H.%M.%S", &local);
				fPromptDialog = show_prompt(BMessenger(this), Frame(),
					switchTo ? "Snapshot and switch" : "Take Snapshot",
					switchTo ? "New session name" : "Name of new snapshot",
					switchTo ? fSessionName.String() : stamp,
					switchTo ? 2 : 1);
			}
			break;
		case kMsgAddTrackBus:
			if (!ActivateDialog(fAddDialog))
				fAddDialog = show_add_route(BMessenger(this), Frame(), fSong);
			break;
		case kMsgImportAudio:
			ShowImportPanel();
			break;
		case kMsgProperties:
		case kMsgSongSetup:
			if (!ActivateDialog(fSongDialog))
				fSongDialog = show_song_setup(BMessenger(this), Frame(), fSong);
			break;
		case kMsgOptions:
			if (!ActivateDialog(fOptionsDialog))
				fOptionsDialog = show_options(BMessenger(this), Frame());
			break;
		case kMsgRemoveInsert:
		{
			int32 index = -1;
			int32 slot = -1;
			message->FindInt32("track", &index);
			message->FindInt32("slot", &slot);
			RemoveInsert(index, slot);
			break;
		}
		case kMsgOpenInstrument:
		{
			int32 track = -1;
			message->FindInt32("track", &track);
			if (track < 0 || track >= (int)fSong.tracks.size())
				break;
			const Track& item = fSong.tracks[track];
			fSong.selectedTrack = track;
			const Effect* effect = fSong.FindEffect(item.insert[0].String());
			if (effect != NULL)
				show_instrument_window(effect, item.name.String());
			InvalidateSong();
			break;
		}
		case kMsgOpenMidi:
		{
			int32 track = -1;
			message->FindInt32("track", &track);
			if (track < 0 || track >= (int)fSong.tracks.size())
				break;
			fSong.selectedTrack = track;
			// Rebuilding the window quits it. A second click, or pressing
			// play, has to leave the same editor up.
			if (fMidiDialog != NULL && fMidiTrack == (int)track) {
				fMidiDialog->PostMessage(kMsgMidiFront);
				NotifyMidiHead(fPlaying);
				break;
			}
			if (fMidiDialog != NULL)
				fMidiDialog->PostMessage(B_QUIT_REQUESTED);
			float width = fSong.beatWidth;
			float view = width > 0.f ? fScrollX / width : 0.f;
			if (width < 4.f)
				width = 16.f;
			fMidiDialog = show_midi_editor(BMessenger(this), Frame(), fSong,
				(int)track, width, view, fSong.playhead);
			fMidiTrack = fMidiDialog != NULL ? (int)track : -1;
			fMidiKey = fSong.tracks[(size_t)track].key;
			fMidiShown.clear();
			InvalidateSong();
			break;
		}
		case kMsgOpenChosen:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) != B_OK)
				break;
			BString name(ref.name);
			if (name.Length() > 7
				&& strcmp(name.String() + name.Length() - 7, ".ardour") == 0)
				name.Truncate(name.Length() - 7);
			BEntry entry(&ref, true);
			BPath path;
			BString folder;
			if (entry.GetPath(&path) == B_OK) {
				BPath parent;
				if (path.GetParent(&parent) == B_OK)
					folder = parent.Path();
			}
			OpenSession(name.String(), folder.String());
			break;
		}
		case B_SIMPLE_DATA:
		{
			// From Tracker.
			std::vector<BString> files;
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
				BEntry entry(&ref, true);
				BPath path;
				if (entry.IsFile() && entry.GetPath(&path) == B_OK)
					files.push_back(path.Path());
			}
			if (files.empty() || !message->WasDropped())
				BWindow::MessageReceived(message);
			else
				DropFiles(files, HitTest(message->DropPoint()));
			break;
		}
		case kMsgImportChosen:
		{
			std::vector<BString> paths;
			const char* one = message->FindString("path");
			if (one != NULL && one[0] != '\0')
				paths.push_back(one);
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
				BEntry entry(&ref, true);
				BPath path;
				if (entry.GetPath(&path) != B_OK || path.Path()[0] == '\0')
					continue;
				paths.push_back(path.Path());
			}
			if (paths.empty())
				break;
			if (fPlaying)
				Stop();
			int track = SelectedAudioTrack();
			StartImport(paths, track >= 0
				? fSong.tracks[(size_t)track].name : BString(),
				fSong.Snap(fSong.playhead));
			break;
		}
		case kMsgImportFile:
		{
			const char* path = message->FindString("path");
			const char* name = message->FindString("track");
			void* data = NULL;
			float beat = 0;
			int32 peaks = -1;
			message->FindPointer("read", &data);
			message->FindFloat("beat", &beat);
			message->FindInt32("peaks", &peaks);
			fImporting = false;
			EnginePlacement placed;
			if (path != NULL && name != NULL && data != NULL
				&& engine_import_is_midi(path)) {
				if (!PlaceMidi((EngineImport*)data, path, name, beat))
					fImportFailed << leaf_name(path) << "\n";
			} else if (path != NULL && name != NULL && data != NULL) {
				// A new track is the undo step, and its clip is part of it.
				BString on(name);
				if (fImportNewTrack)
					on = AddTrackForFile(path);
				if (engine_import_place((EngineImport*)data, on.String(), beat,
						&placed)) {
					if (!fImportNewTrack)
						PushUndo();
					AddMedia(path);
					AddPlacedClip(track_named(fSong, on.String()), beat, placed,
						peaks);
					NoteDirty();
					InvalidateSong();
				} else
					fImportFailed << leaf_name(path) << "\n";
			} else if (path != NULL && !message->HasBool("cancelled"))
				fImportFailed << leaf_name(path) << "\n";
			NextImport();
			break;
		}
		case kMsgExportChosen:
			ExportChosen(message);
			break;
		case kMsgExportDone:
		{
			fImporting = false;
			bool ok = false;
			bool cancelled = false;
			BString path;
			int32 mode = kExportMix;
			message->FindInt32("mode", &mode);
			message->FindBool("ok", &ok);
			message->FindBool("cancelled", &cancelled);
			message->FindString("path", &path);
			if (fInspector != NULL)
				fInspector->RescanFolders();
			NextImport();
			if (cancelled)
				break;
			BString text;
			if (ok) {
				text << "Exported to:\n" << path;
				if (mode == kExportStems) {
					text << "\n\nStems are the clips of each audio track as they "
						"are, without faders or effects.";
				}
			} else {
				text = "The export failed.";
				const char* why = message->FindString("why");
				if (why != NULL && why[0] != '\0')
					text << "\n\n" << why;
			}
			BAlert* alert = new BAlert("Export", text.String(), "OK");
			alert->Go(NULL);
			break;
		}
		case kMsgWorkDone:
			FinishWork(message);
			break;
		case kMsgImportCancel:
			fImports.clear();
			engine_import_cancel();
			break;
		case kMsgSessionResult:
		{
			const char* name = message->FindString("name");
			const char* folder = message->FindString("folder");
			if (name == NULL || name[0] == '\0' || folder == NULL
				|| folder[0] == '\0')
				break;
			if (fPlaying)
				Stop();
			if (ImportBusy() || !SaveFirst())
				break;
			if (!engine_new_session(folder, name)) {
				tell_problem("The new session was not made.");
				if (engine_session_reopened())
					LoadArrangement();
				break;
			}
			plugin_editors_shutdown();
			LoadArrangement();
			InvalidateSong();
			break;
		}
		case kMsgOpenResult:
		{
			const char* name = message->FindString("name");
			const char* folder = message->FindString("folder");
			OpenSession(name, folder);
			break;
		}
		case kMsgSaveAsResult:
		{
			const char* name = message->FindString("name");
			const char* folder = message->FindString("folder");
			bool switchTo = true;
			bool empty = false;
			bool copyMedia = true;
			bool copyExternal = false;
			message->FindBool("switch", &switchTo);
			message->FindBool("empty", &empty);
			message->FindBool("copyMedia", &copyMedia);
			message->FindBool("copyExternal", &copyExternal);
			if (name == NULL || name[0] == '\0' || folder == NULL
				|| folder[0] == '\0')
				break;
			if (ImportBusy())
				break;
			if (fPlaying)
				Stop();
			bool ok = false;
			if (empty && switchTo) {
				// Nothing of this session goes along.
				if (!SaveFirst())
					break;
				ok = engine_new_session(folder, name);
				if (ok)
					plugin_editors_shutdown();
			} else {
				ok = engine_save_copy(folder, name, switchTo ? 1 : 0,
					empty ? 0 : (copyMedia ? 1 : 0),
					empty ? 0 : (copyExternal ? 1 : 0),
					empty ? 0 : 1);
			}
			if (!ok) {
				tell_problem("The copy was not made.");
				if (engine_session_reopened())
					LoadArrangement();
				break;
			}
			if (switchTo)
				LoadArrangement();
			else
				SyncDirty();
			InvalidateSong();
			break;
		}
		case kMsgPromptResult:
		{
			const char* name = message->FindString("name");
			int32 kind = 0;
			message->FindInt32("kind", &kind);
			if (name == NULL || name[0] == '\0' || ImportBusy())
				break;
			if ((kind == 1 || kind == 2) && fSessionName != name
				&& engine_has_snapshot(name)) {
				BString text("There is already a snapshot named \"");
				text << name << "\". Replace it?";
				BAlert* alert = new BAlert("Snapshot", text.String(), "Cancel",
					"Replace", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
				alert->SetShortcut(0, B_ESCAPE);
				if (alert->Go() != 1)
					break;
			}
			if (fPlaying)
				Stop();
			if (kind == 1) {
				// Stay writes the snapshot and keeps this name.
				if (!engine_save_snapshot(name, 0)) {
					tell_problem("The snapshot was not saved.");
					break;
				}
				if (engine_dirty())
					SyncDirty();
				else
					MarkClean();
			} else if (kind == 2) {
				if (!engine_save_snapshot(name, 1)) {
					tell_problem("The snapshot was not saved.");
					break;
				}
				LoadArrangement();
				if (engine_dirty())
					SyncDirty();
			} else {
				if (fSessionName == name)
					break;
				if (!engine_rename_session(name)) {
					tell_problem("The session was not renamed.");
					break;
				}
				LoadArrangement();
				if (engine_dirty())
					SyncDirty();
			}
			InvalidateSong();
			break;
		}
		case kMsgSetFader:
		{
			const char* name = message->FindString("name");
			if (name == NULL || name[0] == '\0') {
				int index = fSong.selectedTrack;
				if (index < 0 || index >= (int)fSong.tracks.size())
					break;
				name = fSong.tracks[(size_t)index].name.String();
			}
			float pos = 0.5f;
			if (message->FindFloat("pos", &pos) != B_OK) {
				const char* text = message->FindString("pos");
				if (text != NULL && text[0] != '\0')
					pos = strtof(text, NULL);
			}
			float kept = engine_set_gain(name, pos);
			for (size_t i = 0; i < fSong.tracks.size(); i++) {
				if (fSong.tracks[i].name == name) {
					fSong.tracks[i].fader = kept;
					break;
				}
			}
			if (fSong.master.name == name)
				fSong.master.fader = kept;
			NoteDirty();
			InvalidateSong();
			break;
		}
		case kMsgSetInsert:
		{
			const char* name = message->FindString("name");
			const char* effect = message->FindString("effect");
			int32 slot = 0;
			message->FindInt32("slot", &slot);
			int index = -1;
			Track* held = strip_named(fSong, name, &index);
			if (held == NULL || slot < 0 || slot > 3)
				break;
			Track& track = *held;
			if (effect == NULL)
				effect = "";
			const Effect* chosen = fSong.FindEffect(effect);
			if (chosen != NULL && chosen->instrument) {
				if (index < 0 || index >= (int)fSong.tracks.size())
					break;
				if (prepare_midi_track(track) == 0)
					break;
			}
			// A step of its own: undoing the edit before it would otherwise
			// take the plug-in away as well.
			if (track.insert[slot] == effect)
				break;
			PushUndo();
			track.insert[slot] = effect;
			track.insertOn[slot] = true;
			for (int knob = 0; knob < 3; knob++)
				track.knob[slot][knob] = 0.5f;
			if (index >= 0 && index < (int)fSong.tracks.size())
				fSong.selectedTrack = index;
			plugin_apply_chain(index, fSong);
			NoteDirty();
			InvalidateSong();
			break;
		}
		case kMsgSetInsertParam:
		{
			const char* name = message->FindString("name");
			int32 slot = 0;
			int32 knob = 0;
			message->FindInt32("slot", &slot);
			message->FindInt32("index", &knob);
			float pos = 0.5f;
			if (message->FindFloat("pos", &pos) != B_OK) {
				const char* text = message->FindString("pos");
				if (text != NULL && text[0] != '\0')
					pos = strtof(text, NULL);
			}
			int index = -1;
			Track* held = strip_named(fSong, name, &index);
			if (held == NULL || slot < 0 || slot > 3 || knob < 0 || knob > 2)
				break;
			Track& track = *held;
			if (track.insert[slot].Length() == 0)
				break;
			if (pos < 0.f)
				pos = 0.f;
			if (pos > 1.f)
				pos = 1.f;
			track.knob[slot][knob] = pos;
			const Effect* found = fSong.FindEffect(track.insert[slot].String());
			const char* label = "param";
			if (found != NULL && knob < found->paramCount
				&& found->paramName[knob].Length() > 0)
				label = found->paramName[knob].String();
			bool heard = plugin_set_insert_param(track.name.String(),
				track.insert[slot].String(), (int)knob, pos);
			if (heard) {
				fprintf(stderr, "plugin: param %s on %s %s %.2f\n",
					label, track.name.String(),
					track.insert[slot].String(), pos);
			}
			NoteDirty();
			InvalidateSong();
			break;
		}
		case kMsgSetRec:
		{
			const char* name = message->FindString("name");
			int32 on = 1;
			message->FindInt32("on", &on);
			if (name == NULL || name[0] == '\0')
				break;
			int index = track_named(fSong, name);
			if (index >= 0) {
				Track& track = fSong.tracks[(size_t)index];
				bool was = track.rec;
				track.rec = on != 0;
				if (!engine_set_rec(track.name.String(), track.rec ? 1 : 0))
					track.rec = was;
				fSong.selectedTrack = index;
			} else
				engine_set_rec(name, on != 0 ? 1 : 0);
			InvalidateSong();
			break;
		}
		case kMsgSetSend:
		{
			const char* name = message->FindString("name");
			const char* dest = message->FindString("dest");
			int32 slot = 0;
			message->FindInt32("slot", &slot);
			if (name == NULL || name[0] == '\0')
				break;
			if (dest == NULL)
				dest = "Off";
			int index = track_named(fSong, name);
			if (index >= 0 && slot >= 0 && slot < 2) {
				Track& track = fSong.tracks[(size_t)index];
				BString was = track.send[slot];
				track.send[slot] = (dest[0] == '\0' || strcmp(dest, "Off") == 0)
					? "" : dest;
				if (!engine_set_send(track.name.String(), (int)slot,
					track.send[slot].String()))
					track.send[slot] = was;
				fSong.selectedTrack = index;
			} else
				engine_set_send(name, (int)slot, dest);
			InvalidateSong();
			break;
		}
		case kMsgSetSideInput:
		{
			const char* name = message->FindString("name");
			const char* insert = message->FindString("insert");
			const char* source = message->FindString("source");
			if (!engine_set_side_input(name, insert, source)) {
				BString text;
				text << "The side input cannot hear \"" << source << "\". "
					<< (engine_recording() ? "It cannot be changed while recording."
						: "That track already hears this one, or has no sound.");
				(new BAlert("Side input", text.String(), "OK"))->Go(NULL);
				break;
			}
			NoteDirty();
			break;
		}
		case kMsgSetInsertPower:
		{
			const char* name = message->FindString("name");
			int32 slot = 0;
			int32 on = 1;
			message->FindInt32("slot", &slot);
			message->FindInt32("on", &on);
			int index = -1;
			Track* held = strip_named(fSong, name, &index);
			if (held == NULL || slot < 0 || slot > 3)
				break;
			Track& track = *held;
			if (track.insert[slot].Length() == 0
				|| track.insertOn[slot] == (on != 0))
				break;
			PushUndo();
			track.insertOn[slot] = on != 0;
			plugin_apply_bypass(index, fSong);
			NoteDirty();
			InvalidateSong();
			break;
		}
		case kMsgAddRouteResult:
		{
			int32 type = 0;
			int32 count = 1;
			int32 position = 3;
			message->FindInt32("type", &type);
			message->FindInt32("count", &count);
			message->FindInt32("position", &position);
			const char* name = message->FindString("name");
			const char* instrument = message->FindString("instrument");
			int32 channels = 2;
			message->FindInt32("channels", &channels);
			InsertTracks((int)position, (int)count,
				name != NULL ? name : "Audio", (int)type, instrument,
				(int)channels);
			break;
		}
		case kMsgSongSetupResult:
		{
			PushUndo();
			float bpm = fSong.bpm;
			int32 beats = fSong.beatsPerBar;
			int32 unit = fSong.beatUnit;
			int32 bars = fSong.lengthBars;
			message->FindFloat("bpm", &bpm);
			message->FindInt32("beats", &beats);
			message->FindInt32("unit", &unit);
			message->FindInt32("bars", &bars);
			const char* key = message->FindString("key");
			if (bpm < 20.f)
				bpm = 20.f;
			if (bpm > 320.f)
				bpm = 320.f;
			if (beats < 1)
				beats = 1;
			if (beats > 12)
				beats = 12;
			if (unit != 2 && unit != 4 && unit != 8 && unit != 16)
				unit = 4;
			if (bars < 1)
				bars = 1;
			if (bars > 1024)
				bars = 1024;
			fSong.bpm = bpm;
			fSong.beatsPerBar = (int)beats;
			fSong.beatUnit = (int)unit;
			fSong.lengthBars = (int)bars;
			ApplyTimeline();
			if (key != NULL && key[0] != '\0')
				fSong.keySignature = key;
			const char* text = NULL;
			if (message->FindString("title", &text) == B_OK)
				fSong.title = text;
			if (message->FindString("artist", &text) == B_OK)
				fSong.artist = text;
			if (message->FindString("album", &text) == B_OK)
				fSong.album = text;
			if (message->FindString("genre", &text) == B_OK)
				fSong.genre = text;
			if (message->FindString("year", &text) == B_OK)
				fSong.year = text;
			if (message->FindString("copy", &text) == B_OK)
				fSong.copyright = text;
			engine_set_song_info(fSong, (int)bars);
			NoteDirty();
			InvalidateSong();
			break;
		}
		case kMsgOptionsResult:
			engine_apply_options();
			if (message->FindBool("audio"))
				RestartAudio();
			fSong.ScanPlugins();
			if (fInspector != NULL)
				fInspector->RescanFolders();
			InvalidateSong();
			break;
		case kMsgEditNotes:
		{
			int32 track = -1;
			message->FindInt32("track", &track);
			std::vector<NoteEdit> edits;
			int32 op = 0;
			for (int32 i = 0; message->FindInt32("op", i, &op) == B_OK; i++) {
				NoteEdit edit;
				edit.op = op;
				if (message->FindInt32("pitch", i, &edit.pitch) != B_OK)
					edit.pitch = 60;
				if (message->FindFloat("start", i, &edit.start) != B_OK)
					edit.start = 0;
				if (message->FindInt32("channel", i, &edit.channel) != B_OK)
					edit.channel = -1;
				if (message->FindInt32("newPitch", i, &edit.newPitch) != B_OK)
					edit.newPitch = edit.pitch;
				if (message->FindFloat("newStart", i, &edit.newStart) != B_OK)
					edit.newStart = edit.start;
				if (message->FindFloat("newLength", i, &edit.newLength) != B_OK)
					edit.newLength = 1;
				if (message->FindInt32("velocity", i, &edit.velocity) != B_OK)
					edit.velocity = op == kNoteAdd ? 96 : -1;
				edits.push_back(edit);
			}
			bool ok = false;
			if (track >= 0 && track < (int)fSong.tracks.size()) {
				Song before = Before();
				ok = engine_edit_notes(
					fSong.tracks[(size_t)track].name.String(), edits);
				if (ok) {
					float scroll = fScrollX;
					TakeClips(before);
					SetScrollX(scroll);
				}
			}
			if (message->IsSourceWaiting()) {
				BMessage reply(B_REPLY);
				reply.AddBool("ok", ok);
				message->SendReply(&reply);
			}
			break;
		}
		case kMsgDialogClosed:
		{
			void* ptr = NULL;
			if (message->FindPointer("window", &ptr) != B_OK)
				break;
			if (ptr == fNewDialog)
				fNewDialog = NULL;
			else if (ptr == fRecentDialog)
				fRecentDialog = NULL;
			else if (ptr == fSaveAsDialog)
				fSaveAsDialog = NULL;
			else if (ptr == fPromptDialog)
				fPromptDialog = NULL;
			else if (ptr == fAddDialog)
				fAddDialog = NULL;
			else if (ptr == fSongDialog)
				fSongDialog = NULL;
			else if (ptr == fOptionsDialog)
				fOptionsDialog = NULL;
			else if (ptr == fMidiDialog) {
				fMidiDialog = NULL;
				fMidiTrack = -1;
			}
			else if (ptr == fConnectionDialog)
				fConnectionDialog = NULL;
			break;
		}
		case kMsgUndo:
			Undo();
			break;
		case kMsgRedo:
			Redo();
			break;
		case kMsgCut:
			Cut();
			break;
		case kMsgMenuAction:
			HandleMenuAction(message->FindString("action"), message);
			break;
		case kMsgDeleteClip:
			DeleteSelectedClip();
			break;
		case kMsgToggleInput:
			ToggleInput();
			break;
		case kMsgToggleLoop:
			fSong.loop = !fSong.loop;
			ApplyLoop();
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}

void
MainWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	if (message->what == B_KEY_DOWN) {
		int32 modifiers = message->FindInt32("modifiers");
		const char* bytes = message->FindString("bytes");
		if (bytes != NULL && (modifiers & B_COMMAND_KEY) != 0) {
			char key = bytes[0];
			if (key == 'x' || key == 'X') {
				CutSelection();
				return;
			}
			if (key == 'c' || key == 'C') {
				CopySelection();
				return;
			}
			if (key == 'v' || key == 'V') {
				PasteClipboard();
				return;
			}
		}
		if (bytes != NULL && (modifiers & B_COMMAND_KEY) == 0) {
			unsigned char key = (unsigned char)bytes[0];
			if (key == B_SPACE) {
				TogglePlay();
				return;
			}
			if (key == B_HOME) {
				Rewind();
				return;
			}
			if (key == B_LEFT_ARROW) {
				Nudge(-1);
				return;
			}
			if (key == B_RIGHT_ARROW) {
				Nudge(1);
				return;
			}
			if (key == B_UP_ARROW) {
				if (fSong.selectedTrack > 0)
					fSong.selectedTrack--;
				drop_other_clip(fSong);
				RevealTrack(fSong.selectedTrack);
				InvalidateSong();
				return;
			}
			if (key == B_DOWN_ARROW) {
				if (fSong.selectedTrack + 1 < (int)fSong.tracks.size())
					fSong.selectedTrack++;
				drop_other_clip(fSong);
				RevealTrack(fSong.selectedTrack);
				InvalidateSong();
				return;
			}
			if (key == B_DELETE || key == B_BACKSPACE) {
				if (fArrange == NULL || !fArrange->DeleteChosenPoint())
					DeleteSelectedClip();
				return;
			}
		}
	}
	BWindow::DispatchMessage(message, handler);
}

Song&
MainWindow::GetSong()
{
	return fSong;
}

float
MainWindow::ScrollX() const
{
	return fScrollX;
}

void
MainWindow::SetScrollX(float x)
{
	if (x < 0)
		x = 0;
	if (fArrange != NULL) {
		float maxScroll = fArrange->MaxScroll();
		if (x > maxScroll)
			x = maxScroll;
	}
	fScrollX = x;
	if (!IsHidden() && fArrange != NULL)
		fArrange->Invalidate();
}

void
MainWindow::ZoomTo(float width, float scroll)
{
	fLastZoom = fSong.beatWidth;
	fLastScroll = fScrollX;
	fSong.beatWidth = clamp_zoom(width);
	SetScrollX(scroll);
	InvalidateSong();
}

void
MainWindow::ZoomToSpan(float start, float end)
{
	if (fArrange == NULL)
		return;
	float beats = end - start > 0.05f ? end - start : 0.05f;
	float width = clamp_zoom((fArrange->Bounds().Width() - 24.f) / beats);
	ZoomTo(width, start * width - 12.f);
}

void
MainWindow::MarkMenu(BMenu* menu, bool haveClip)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (item->Submenu() != NULL) {
			MarkMenu(item->Submenu(), haveClip);
			continue;
		}
		const char* action = item->Message() != NULL
			? item->Message()->FindString("action") : NULL;
		if (action == NULL)
			continue;
		if (strcmp(action, "ToggleAutoReturn") == 0)
			item->SetMarked(fAutoReturn);
		else if (strcmp(action, "ToggleClick") == 0)
			item->SetMarked(engine_click_on());
		else if (strcmp(action, "TogglePunch") == 0)
			item->SetMarked(fPunchOn);
		else if (strcmp(action, "toggle-follow-playhead") == 0)
			item->SetMarked(fSong.followPlayhead);
		else if (strcmp(action, "toggle-marker-ruler") == 0)
			item->SetMarked(fSong.showMarkers);
		else if (strcmp(action, "toggle-all-existing-automation") == 0)
			item->SetMarked(fSong.showAuto);
		else if (strcmp(action, "toggle-zoom") == 0)
			item->SetEnabled(fLastZoom > 0.f);
		else if (strcmp(action, "rename-region") == 0
			|| strcmp(action, "loudness-analyze-region") == 0
			|| strcmp(action, "pitch-shift-region") == 0
			|| strcmp(action, "multi-duplicate-region") == 0
			|| strcmp(action, "set-fade-in-length") == 0
			|| strcmp(action, "export-region") == 0
			|| strcmp(action, "remove-region") == 0)
			item->SetEnabled(haveClip);
	}
}

void
MainWindow::MenusBeginning()
{
	if (fPlaylistMenu != NULL)
		FillPlaylistMenu(fPlaylistMenu);
	MarkMenu(fMenu, fSong.selectedClip >= 0
		&& fSong.selectedClip < (int)fSong.clips.size());
	BWindow::MenusBeginning();
}

void
MainWindow::SetScrollY(float y)
{
	float most = fArrange != NULL ? fArrange->MaxScrollY() : 0;
	if (y > most)
		y = most;
	if (y < 0)
		y = 0;
	fSong.scrollY = y;
	if (IsHidden())
		return;
	if (fArrange != NULL)
		fArrange->Invalidate();
	if (fTracks != NULL)
		fTracks->Invalidate();
}

// Scrolls just far enough to bring the whole row into view.
void
MainWindow::RevealTrack(int track)
{
	if (fArrange == NULL || track < 0 || track >= (int)fSong.tracks.size())
		return;
	float top = fSong.TrackTop(track);
	float bottom = top + fSong.TrackExtent(track);
	float viewBottom = fArrange->Bounds().Height() - 12;
	if (top < fSong.rulerHeight)
		SetScrollY(fSong.scrollY - (fSong.rulerHeight - top));
	else if (bottom > viewBottom)
		SetScrollY(fSong.scrollY + (bottom - viewBottom));
}

void
MainWindow::InvalidateSong()
{
	if (find_thread(NULL) != Thread()) {
		if (fMixerDetached && fMixer != NULL && fMixer->Window() != NULL
			&& fMixer->Window()->Thread() == find_thread(NULL))
			fMixer->Invalidate();
		PostMessage(kMsgInvalidate);
		return;
	}

	// The piano roll knows its track by place. Close it when another track
	// is there now, or notes would go to that one.
	if (fMidiDialog != NULL && fMidiTrack >= 0
		&& (fMidiTrack >= (int)fSong.tracks.size()
			|| fSong.tracks[(size_t)fMidiTrack].key != fMidiKey)) {
		fMidiTrack = -1;
		fMidiDialog->PostMessage(B_QUIT_REQUESTED);
	}
	NotifyMidiNotes();

	fSong.TidySelection();
	if (IsHidden())
		return;

	Relayout();

	BView* views[] = {
		fMenu, fTransport, fTracks, fArrange, fInspector, fSplit, NULL
	};
	for (int i = 0; views[i] != NULL; i++) {
		if (!views[i]->IsHidden())
			views[i]->Invalidate();
	}
	if (!fMixerDetached && fMixer != NULL && !fMixer->IsHidden())
		fMixer->Invalidate();
	else if (fMixerDetached && fMixerWindow != NULL)
		fMixerWindow->PostMessage(kMsgInvalidate);
}

void
MainWindow::InvalidateArrange()
{
	if (find_thread(NULL) != Thread()) {
		PostMessage(kMsgInvalidate);
		return;
	}
	if (IsHidden())
		return;
	if (fArrange != NULL && !fArrange->IsHidden())
		fArrange->Invalidate();
	if (fTracks != NULL && !fTracks->IsHidden())
		fTracks->Invalidate();
	if (fTransport != NULL && !fTransport->IsHidden())
		fTransport->Invalidate();
	NotifyMidiHead(false);
}

void
MainWindow::InvalidatePlayhead(float fromBeat, float toBeat)
{
	if (find_thread(NULL) != Thread())
		return;
	NotifyMidiHead(fPlaying);
	if (IsHidden())
		return;
	if (fArrange != NULL && !fArrange->IsHidden()) {
		float height = fArrange->Bounds().Height();
		float fromX = fromBeat * fSong.beatWidth - fScrollX;
		float toX = toBeat * fSong.beatWidth - fScrollX;
		fArrange->Invalidate(BRect(fromX - 8, 0, fromX + 8, height));
		if (fabsf(toX - fromX) > 0.5f)
			fArrange->Invalidate(BRect(toX - 8, 0, toX + 8, height));
	}
	if (fTransport != NULL && !fTransport->IsHidden())
		fTransport->InvalidateClock();
}

// The piano roll shows the notes the track has now, whoever changed them.
void
MainWindow::NotifyMidiNotes()
{
	if (fMidiDialog == NULL || fMidiTrack < 0
		|| fMidiTrack >= (int)fSong.tracks.size())
		return;
	BMessage message(kMsgMidiNotes);
	BString title(fSong.tracks[(size_t)fMidiTrack].name);
	title << " - MIDI";
	message.AddString("title", title);
	message.AddInt32("per", fSong.beatsPerBar);
	message.AddFloat("bpm", fSong.bpm);
	message.AddFloat("beats", fSong.SongBeats());
	for (size_t i = 0; i < fSong.notes.size(); i++) {
		const MidiNote& note = fSong.notes[i];
		if (note.track != fMidiTrack)
			continue;
		message.AddInt32("pitch", note.pitch);
		message.AddFloat("start", note.startBeat);
		message.AddFloat("length", note.lengthBeats);
		message.AddInt32("velocity", note.velocity);
		message.AddInt32("channel", note.channel);
	}
	// Most redraws change nothing here.
	ssize_t size = message.FlattenedSize();
	std::vector<char> flat((size_t)(size > 0 ? size : 0));
	if (flat.empty() || message.Flatten(&flat[0], size) != B_OK
		|| flat == fMidiShown)
		return;
	fMidiShown.swap(flat);
	fMidiDialog->PostMessage(&message);
}

void
MainWindow::NotifyMidiHead(bool follow)
{
	if (fMidiDialog == NULL)
		return;
	BMessage head(kMsgMidiHead);
	head.AddFloat("beat", fSong.playhead);
	head.AddBool("follow", follow && fPlaying);
	fMidiDialog->PostMessage(&head);
}

void
MainWindow::InvalidateMixer()
{
	if (fMixerDetached) {
		if (fMixerWindow != NULL)
			fMixerWindow->PostMessage(kMsgInvalidate);
		return;
	}
	if (find_thread(NULL) != Thread()) {
		PostMessage(kMsgInvalidate);
		return;
	}
	if (fMixer != NULL && !fMixer->IsHidden())
		fMixer->Invalidate();
}

bool
MainWindow::IsPlaying() const
{
	return fPlaying;
}

void
MainWindow::Play()
{
	if (fPlaying)
		return;
	TogglePlay();
	fprintf(stderr, "transport: play\n");
}

void
MainWindow::Pause()
{
	if (!fPlaying)
		return;
	Stop();
	fprintf(stderr, "transport: pause %.2f\n", fSong.playhead);
}

void
MainWindow::TogglePlay()
{
	if (fPlaying) {
		Stop();
		return;
	}
	fRollStart = fSong.playhead;
	if (engine_ok())
		engine_roll();
	fPlaying = true;
	plugin_sync_transport(true, fSong);
	if (fRunner == NULL) {
		BMessage tick(kMsgTick);
		fRunner = new BMessageRunner(BMessenger(this), &tick, 50000);
		if (fRunner->InitCheck() != B_OK) {
			delete fRunner;
			fRunner = NULL;
			fPlaying = false;
		}
	}
	if (fTransport != NULL)
		fTransport->InvalidateRoll();
}

void
MainWindow::Stop()
{
	bool back = fPlaying && (fAutoReturn || fReturnOnce);
	fReturnOnce = false;
	// The song without the take, for one undo step.
	bool take = engine_ok() && engine_recording();
	Song before = take ? Before() : Song();
	if (engine_ok())
		engine_stop(back ? fRollStart : -1);
	fPlaying = false;
	plugin_sync_transport(false, fSong);
	delete fRunner;
	fRunner = NULL;
	if (fTransport != NULL)
		fTransport->InvalidateRoll();
	InvalidatePlayhead(fSong.playhead, fSong.playhead);
	if (engine_record_finished()) {
		if (take)
			TakeClips(before);
		else
			LoadArrangement(true);
		SyncDirty();
		InvalidateSong();
	}
	if (back)
		SetPlayhead(fRollStart, false);
}

void
MainWindow::Rewind()
{
	float previous = fSong.playhead;
	if (engine_ok())
		engine_goto_zero();
	fSong.playhead = 0;
	SetScrollX(0);
	InvalidatePlayhead(previous, 0);
	fprintf(stderr, "transport: start\n");
}

void
MainWindow::Seek(int direction)
{
	Nudge(direction < 0 ? -1.f : 1.f);
	fprintf(stderr, "transport: seek %d %.2f\n",
		direction < 0 ? -1 : 1, fSong.playhead);
}

void
MainWindow::GoToEnd()
{
	float end = 0;
	if (fSong.lengthBars > 0 && fSong.beatsPerBar > 0)
		end = (float)fSong.lengthBars * (float)fSong.beatsPerBar;
	if (engine_ok())
		engine_goto_end();
	float previous = fSong.playhead;
	fSong.playhead = end;
	if (fArrange != NULL) {
		float head = end * fSong.beatWidth;
		float viewW = fArrange->Bounds().Width();
		SetScrollX(head - viewW + 64.f);
	}
	InvalidatePlayhead(previous, fSong.playhead);
	fprintf(stderr, "transport: end %.2f\n", end);
}

Drag&
MainWindow::GetDrag()
{
	return fDrag;
}

void
MainWindow::EndDrag(BPoint screen)
{
	// The detached mixer calls this on its own window's thread. HitTest() reads
	// this window's views, which only this window's thread may touch. A fader or
	// pan drag has no drop target, so it ends here. Anything else is handed over.
	if (find_thread(NULL) != Thread()) {
		if (fDrag.kind == kDragFader || fDrag.kind == kDragPan) {
			fDrag = Drag();
			InvalidateSong();
			return;
		}
		BMessage message(kMsgEndDrag);
		message.AddPoint("where", screen);
		PostMessage(&message);
		return;
	}

	Drag drag = fDrag;
	fDrag = Drag();
	if (!drag.moved && ui_past_threshold(screen, drag.origin))
		drag.moved = true;
	Hit hit = HitTest(screen);

	if (drag.kind == kDragInstrument && drag.moved && hit.track >= 0
		&& hit.track < (int)fSong.tracks.size()
		&& (hit.area == kHitTrack || hit.area == kHitArrange)) {
		Track& track = fSong.tracks[hit.track];
		const Effect* chosen = fSong.FindEffect(drag.name.String());
		if (chosen == NULL || !chosen->instrument
			|| prepare_midi_track(track) == 0) {
			fprintf(stderr, "engine: insert %s on %s refused, instrument\n",
				drag.name.String(), track.name.String());
		} else {
		PushUndo();
		bool present = false;
		for (int slot = 0; slot < 4; slot++) {
			if (track.insert[slot] == drag.name)
				present = true;
		}
		if (!present) {
			for (int slot = 3; slot > 0; slot--) {
				track.insert[slot] = track.insert[slot - 1];
				track.insertOn[slot] = track.insertOn[slot - 1];
				for (int knob = 0; knob < 3; knob++)
					track.knob[slot][knob] = track.knob[slot - 1][knob];
			}
			track.insert[0] = drag.name;
			track.insertOn[0] = true;
			for (int knob = 0; knob < 3; knob++)
				track.knob[0][knob] = 0.5f;
		}
		fSong.selectedTrack = hit.track;
		NoteDirty();
		plugin_apply_chain(hit.track, fSong);
		}
	} else if (drag.kind == kDragFile && drag.moved
		&& drag.path.Length() > 0) {
		DropFiles(std::vector<BString>(1, drag.path), hit);
	} else if (drag.kind == kDragEffect && drag.moved && hit.slot >= 0
		&& hit.track >= 0) {
		bool lane = hit.track < (int)fSong.tracks.size();
		bool master = fSong.hasMaster
			&& hit.track == (int)fSong.tracks.size()
			&& hit.area == kHitMixerInsert;
		if (lane || master) {
			PushUndo();
			Track& track = lane ? fSong.tracks[(size_t)hit.track] : fSong.master;
			if (lane && (hit.area == kHitInspectorSend || hit.area == kHitMixerSend)
				&& hit.slot < 2)
				track.send[hit.slot] = drag.name;
			else if ((hit.area == kHitInspectorInsert || hit.area == kHitMixerInsert)
				&& hit.slot < 4) {
				track.insert[hit.slot] = drag.name;
				track.insertOn[hit.slot] = true;
				for (int knob = 0; knob < 3; knob++)
					track.knob[hit.slot][knob] = 0.5f;
			}
			NoteDirty();
			plugin_apply_chain(hit.track, fSong);
		}
	} else if ((drag.kind == kDragClip || drag.kind == kDragTrimStart
			|| drag.kind == kDragTrimEnd || drag.kind == kDragAuto
			|| drag.kind == kDragAutoDraw) && drag.moved) {
		NoteDirty();
		SyncEngine();
	}

	if (drag.kind == kDragClip || drag.kind == kDragTrimStart
		|| drag.kind == kDragTrimEnd || drag.kind == kDragCutLine
		|| drag.kind == kDragRange || drag.kind == kDragArrangeScroll
		|| drag.kind == kDragBand
		|| drag.kind == kDragArrangeScrollY
		|| drag.kind == kDragAuto || drag.kind == kDragAutoDraw)
		InvalidateArrange();
	else
		InvalidateSong();
}

Hit
MainWindow::HitTest(BPoint screen) const
{
	if (fTracks != NULL && !fTracks->IsHidden()) {
		BPoint local = fTracks->ConvertFromScreen(screen);
		if (fTracks->Bounds().Contains(local)) {
			int track = fTracks->IndexAt(local);
			if (track >= 0) {
				Hit hit;
				hit.area = kHitTrack;
				hit.track = track;
				return hit;
			}
		}
	}
	if (fArrange != NULL && !fArrange->IsHidden()) {
		BPoint local = fArrange->ConvertFromScreen(screen);
		if (fArrange->Bounds().Contains(local))
			return fArrange->HitAt(local);
	}
	if (fInspector != NULL && !fInspector->IsHidden()) {
		BPoint local = fInspector->ConvertFromScreen(screen);
		Hit hit = fInspector->HitAt(local);
		if (hit.area != kHitNone)
			return hit;
	}
	if (fMixer != NULL && !fMixer->IsHidden()) {
		if (fMixerDetached && fMixerWindow != NULL) {
			if (fMixerWindow->Lock()) {
				BPoint local = fMixer->ConvertFromScreen(screen);
				Hit hit = fMixer->HitAt(local);
				fMixerWindow->Unlock();
				if (hit.area != kHitNone)
					return hit;
			}
		} else {
			BPoint local = fMixer->ConvertFromScreen(screen);
			Hit hit = fMixer->HitAt(local);
			if (hit.area != kHitNone)
				return hit;
		}
	}
	return Hit();
}

void
MainWindow::SetMixerHeight(float h)
{
	fMixerOpen = true;
	fMixerHeight = h;
	if (fMixerItem != NULL)
		fMixerItem->SetMarked(true);
	Relayout();
}

float
MainWindow::MixerHeight() const
{
	return fMixerHeight;
}

bool
MainWindow::MixerOpen() const
{
	return fMixerOpen;
}

void
MainWindow::SetMixerOpen(bool open)
{
	fMixerOpen = open;
	if (fMixerItem != NULL)
		fMixerItem->SetMarked(open);
	if (fMixerDetached && fMixerWindow != NULL) {
		if (fMixerWindow->Lock()) {
			if (open && fMixerWindow->IsHidden())
				fMixerWindow->Show();
			else if (!open && !fMixerWindow->IsHidden())
				fMixerWindow->Hide();
			fMixerWindow->Unlock();
		}
		if (open)
			KeepMixerInReach();
		return;
	}
	Relayout();
}

bool
MainWindow::MixerDetached() const
{
	return fMixerDetached;
}

void
MainWindow::DetachMixer(BPoint origin)
{
	if (fMixerDetached || fMixer == NULL || fMixerWindow != NULL)
		return;

	float width = fMixer->Bounds().Width();
	float height = fMixer->Bounds().Height();
	if (width < 360)
		width = 360;
	if (height < 220)
		height = 220;

	fMixer->RemoveSelf();
	fMixerDetached = true;
	fMixerOpen = true;
	if (fMixerItem != NULL)
		fMixerItem->SetMarked(true);

	BRect frame(origin.x, origin.y, origin.x + width, origin.y + height);
	BScreen screen(this);
	if (screen.IsValid()) {
		BRect desk = screen.Frame();
		if (frame.Width() > desk.Width() - 8)
			frame.right = frame.left + desk.Width() - 8;
		if (frame.Height() > desk.Height() - 48)
			frame.bottom = frame.top + desk.Height() - 48;
		if (frame.right > desk.right - 4)
			frame.OffsetBy(desk.right - 4 - frame.right, 0);
		if (frame.bottom > desk.bottom - 32)
			frame.OffsetBy(0, desk.bottom - 32 - frame.bottom);
		if (frame.left < desk.left + 4)
			frame.OffsetBy(desk.left + 4 - frame.left, 0);
		if (frame.top < desk.top + 8)
			frame.OffsetBy(0, desk.top + 8 - frame.top);
	}

	fMixerWindow = new MixerWindow(frame, fMixer, this);
	// Pulled out with the button held: the hold on the mouse stayed behind in
	// this window, and letting go over it would never reach the mixer.
	// MouseUp gives the mouse back.
	if (fDrag.kind == kDragConsole)
		fMixer->SetEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	fMixerWindow->Show();
	Relayout();
	InvalidateSong();
}

void
MainWindow::MoveDetachedMixer(BPoint origin)
{
	if (fMixerWindow == NULL || !fMixerWindow->Lock())
		return;
	// The mouse can go to another monitor with the bar held, and its place
	// counts from that monitor's corner then. The mixer has to go along.
	uint32 workspace = 1UL << current_workspace();
	if ((fMixerWindow->Workspaces() & workspace) == 0) {
		fMixerWindow->SetWorkspaces(workspace);
		fMixerWindow->MoveTo(origin);
		fMixerWindow->Activate();
	} else
		fMixerWindow->MoveTo(origin);
	fMixerWindow->Unlock();
}

// Some of the bar at the top of the mixer stays where the mouse can get it.
void
MainWindow::KeepMixerInReach()
{
	if (fMixerWindow == NULL || !fMixerWindow->Lock())
		return;
	BScreen screen(fMixerWindow);
	if (screen.IsValid()) {
		const float reach = 60;
		BRect desk = screen.Frame();
		BRect frame = fMixerWindow->Frame();
		BPoint corner(frame.LeftTop());
		corner.x = std::min(corner.x, desk.right - reach);
		corner.x = std::max(corner.x, desk.left + reach - frame.Width());
		corner.y = std::min(corner.y, desk.bottom - reach);
		corner.y = std::max(corner.y, desk.top);
		if (corner != frame.LeftTop())
			fMixerWindow->MoveTo(corner);
	}
	fMixerWindow->Unlock();
}

bool
MainWindow::DockContains(BPoint screen) const
{
	BRect frame = Frame();
	if (!frame.Contains(screen))
		return false;
	// The same place on another monitor is not over this window.
	if (fMixerWindow == NULL || !fMixerWindow->Lock())
		return false;
	BRect mixer = fMixerWindow->Frame();
	uint32 workspaces = fMixerWindow->Workspaces();
	fMixerWindow->Unlock();
	if ((workspaces & Workspaces()) == 0)
		return false;
	if (screen.y >= frame.bottom - 120)
		return true;
	// The mixer is held by the bar at its top. A tall one lies on the bottom
	// of this window long before the pointer gets there.
	return mixer.bottom >= frame.bottom - 40;
}

void
MainWindow::EndConsoleDrag(BPoint screen)
{
	if (find_thread(NULL) != Thread()) {
		BMessage message(kMsgConsoleDrop);
		message.AddPoint("where", screen);
		PostMessage(&message);
		return;
	}

	fDrag = Drag();
	if (fMixerDetached && DockContains(screen))
		AttachMixer();
	else
		KeepMixerInReach();
}

void
MainWindow::AttachMixer()
{
	if (!fMixerDetached)
		return;

	MixerWindow* window = fMixerWindow;
	fMixerWindow = NULL;
	fMixerDetached = false;
	if (window != NULL && window->Lock()) {
		if (fMixer != NULL && fMixer->Window() == window)
			fMixer->RemoveSelf();
		window->Unlock();
	}
	if (fMixer != NULL && fMixer->Window() == NULL)
		AddChild(fMixer);
	fMixerOpen = true;
	if (fMixerItem != NULL)
		fMixerItem->SetMarked(true);
	Relayout();
	InvalidateSong();
	if (window != NULL) {
		window->AllowQuit();
		window->PostMessage(B_QUIT_REQUESTED);
	}
}

void
MainWindow::AddTrack()
{
	char name[32];
	snprintf(name, sizeof(name), "Audio %d", (int)fSong.tracks.size() + 1);
	InsertTracks(3, 1, name, 0, NULL, 2);
}

void
MainWindow::TellAudioProblem()
{
	std::string problem = engine_audio_problem();
	if (!problem.empty())
		tell_audio(problem.c_str());
}

// The devices in the options are opened. Everything stops for a moment.
void
MainWindow::RestartAudio()
{
	if (ImportBusy())
		return;
	if (fPlaying)
		Stop();
	if (!engine_audio_restart())
		tell_audio("The sound card could not be started.");
	TellAudioProblem();
	LoadArrangement(true);
	InvalidateSong();
}

void
MainWindow::UpdateTitle()
{
	fSong.sessionName = fSessionName;
	BString title(fSessionName);
	if (fDirty)
		title << "*";
	if (engine_ok()) {
		const char* backend = engine_backend();
		title << " - MediaWerks";
		if (backend == NULL || strcmp(backend, "PipeWire") != 0)
			title << " [no sound card]";
	}
	else
		title << " - MediaWerks";
	SetTitle(title.String());
}

void
MainWindow::NoteDirty()
{
	if (fDirty)
		return;
	fDirty = true;
	UpdateTitle();
}

void
MainWindow::RemoveInsert(int index, int slot)
{
	Track* track = NULL;
	if (index >= 0 && index < (int)fSong.tracks.size())
		track = &fSong.tracks[index];
	else if (fSong.hasMaster && index == (int)fSong.tracks.size())
		track = &fSong.master;
	if (track == NULL || slot < 0 || slot >= 4)
		return;
	if (track->insert[slot].Length() == 0)
		return;
	PushUndo();
	BString name = track->insert[slot];
	const Effect* removed = fSong.FindEffect(name.String());
	bool removedInstrument = removed != NULL && removed->instrument;
	bool sessionTrack = index >= 0 && index < (int)fSong.tracks.size();
	if (!sessionTrack)
		plugin_dismiss(track->name.String(), name.String());
	for (int i = slot; i < 3; i++) {
		track->insert[i] = track->insert[i + 1];
		track->insertOn[i] = track->insertOn[i + 1];
		for (int knob = 0; knob < 3; knob++)
			track->knob[i][knob] = track->knob[i + 1][knob];
	}
	track->insert[3].SetTo("");
	track->insertOn[3] = true;
	for (int knob = 0; knob < 3; knob++)
		track->knob[3][knob] = 0.5f;
	if (removedInstrument) {
		const Effect* head = fSong.FindEffect(track->insert[0].String());
		if (head == NULL || !head->instrument)
			track->midi = false;
	}
	if (fMixer != NULL)
		fMixer->NoteInsertRemoved(index, slot);
	if (index >= 0 && index < (int)fSong.tracks.size())
		fSong.selectedTrack = index;
	plugin_apply_chain(index, fSong);
	NoteDirty();
	InvalidateSong();
}

void
MainWindow::PushUndo()
{
	if (fSuspendUndo)
		return;
	fRedo.clear();
	fUndo.push_back(fSong);
	int limit = options().undoSteps;
	while ((int)fUndo.size() > limit) {
		fUndo.erase(fUndo.begin());
		if (fCleanUndo > 0)
			fCleanUndo--;
		else
			fCleanLost = true;
	}
}

void
MainWindow::ReloadRegionBeats()
{
	for (size_t i = 0; i < fSong.clips.size(); i++) {
		Clip& clip = fSong.clips[i];
		if (clip.regionId.Length() == 0)
			continue;
		double start = clip.startBeat;
		double length = clip.lengthBeats;
		double offset = clip.offsetBeats;
		double source = clip.sourceBeats;
		if (!engine_region_beats(clip.regionId.String(), &start, &length,
			&offset, &source))
			continue;
		clip.startBeat = (float)start;
		clip.lengthBeats = (float)length;
		clip.offsetBeats = (float)offset;
		clip.sourceBeats = (float)source;
	}
}

void
MainWindow::ApplyTimeline()
{
	int wrote = engine_set_timeline(fSong.bpm, fSong.beatsPerBar, fSong.beatUnit);
	if (wrote == 2)
		ReloadRegionBeats();
	fSong.bpm = (float)engine_bpm();
}

void
MainWindow::ApplyLoop()
{
	if (fSong.loopEnd <= fSong.loopStart + 0.01f)
		fSong.loop = false;
	if (!engine_set_loop(fSong.loop ? 1 : 0, fSong.loopStart, fSong.loopEnd))
		fSong.loop = false;
	InvalidateSong();
}

void
MainWindow::ApplyHistory(const Song& state)
{
	fSuspendUndo = true;
	std::shared_ptr<const EngineHeld> held = state.held;
	bool timeline = state.timeline && state.timeline != fSong.timeline;
	fSong = state;
	if (fArrange != NULL)
		fArrange->ForgetPoint();
	if (timeline)
		engine_put_back_timeline(fSong.timeline);
	engine_put_back_tracks(fSong);
	engine_put_back(held, false);
	if (fSong.sessionName.Length() > 0)
		fSessionName = fSong.sessionName;
	fSuspendUndo = false;
	for (int i = 0; i < (int)fSong.tracks.size(); i++)
		plugin_apply_chain(i, fSong, true);
	if (fSong.hasMaster)
		plugin_apply_chain((int)fSong.tracks.size(), fSong, true);
	if (engine_set_timeline(fSong.bpm, fSong.beatsPerBar, fSong.beatUnit) == 2)
		ReloadRegionBeats();
	engine_set_song_info(fSong);
	SyncEngine();
	engine_put_back(held, true);
	TakeMixer();
	ApplyLoop();
	reload_marks(fSong);
	SyncDirty();
	InvalidateSong();
}

void
MainWindow::Undo()
{
	// A track that is recording must not change under the engine. The take
	// ends here and is the newest step.
	if (engine_ok() && engine_recording())
		Stop();
	if (fUndo.empty())
		return;
	if (fUndo.back().timeline != fSong.timeline)
		HoldTimeline();
	fRedo.push_back(Before());
	Song state = fUndo.back();
	fUndo.pop_back();
	ApplyHistory(state);
}

void
MainWindow::Redo()
{
	if (engine_ok() && engine_recording())
		Stop();
	if (fRedo.empty())
		return;
	if (fRedo.back().timeline != fSong.timeline)
		HoldTimeline();
	fUndo.push_back(Before());
	Song state = fRedo.back();
	fRedo.pop_back();
	ApplyHistory(state);
}

bool
MainWindow::CanUndo() const
{
	return !fUndo.empty();
}

bool
MainWindow::CanRedo() const
{
	return !fRedo.empty();
}

// Gives the engine what the arrange shows. Moved MIDI clips take their notes
// along in there, so those are read back.
void
MainWindow::SyncEngine()
{
	if (engine_sync_arrangement(fSong))
		LoadArrangement(true);
}

void
MainWindow::CommitEdit()
{
	NoteDirty();
	SyncEngine();
	InvalidateSong();
}

void
MainWindow::Cut()
{
	float beat = fSong.Snap(fSong.cutBeat);
	fSong.cutBeat = beat;
	bool hit = false;
	for (size_t i = 0; i < fSong.clips.size(); i++) {
		const Clip& clip = fSong.clips[i];
		float end = clip.startBeat + clip.lengthBeats;
		if (beat >= clip.startBeat + 0.05f && beat <= end - 0.05f)
			hit = true;
	}
	if (!hit) {
		InvalidateSong();
		return;
	}
	PushUndo();
	fSong.SplitAt(beat);
	CommitEdit();
}

static float
coeff_to_db(float coeff)
{
	if (coeff < 1e-15f)
		return -120.f;
	return 20.f * log10f(coeff);
}

static float
db_to_coeff(float db)
{
	if (db <= -318.8f)
		return 0.f;
	return powf(10.f, db * 0.05f);
}

void
MainWindow::AdjustRegionGain(const char* action)
{
	int last = fSong.selectedClip;
	if (last < 0 || last >= (int)fSong.clips.size() || action == NULL)
		return;
	// The fades are set on every clip to what the last one clicked becomes.
	bool fadeIn = !fSong.clips[(size_t)last].fadeIn;
	bool fadeOut = !fSong.clips[(size_t)last].fadeOut;
	EditClips([&](int index) {
		Clip& clip = fSong.clips[(size_t)index];
		if (clip.regionId.Length() == 0 || !clip.audio)
			return false;
		if (strcmp(action, "boost-region-gain") == 0
			|| strcmp(action, "cut-region-gain") == 0) {
			float sign = clip.scaleAmplitude < 0.f ? -1.f : 1.f;
			float db = coeff_to_db(std::max(fabsf(clip.scaleAmplitude), 1e-8f));
			db += strcmp(action, "boost-region-gain") == 0 ? 1.f : -1.f;
			clip.scaleAmplitude = sign * db_to_coeff(db);
		} else if (strcmp(action, "reset-region-gain") == 0)
			clip.scaleAmplitude = 1.f;
		else if (strcmp(action, "toggle-region-polarity") == 0) {
			clip.scaleAmplitude = clip.scaleAmplitude == 0.f
				? -1.f : -clip.scaleAmplitude;
		} else if (strcmp(action, "toggle-region-fade-in") == 0)
			clip.fadeIn = fadeIn;
		else if (strcmp(action, "toggle-region-fade-out") == 0)
			clip.fadeOut = fadeOut;
		else
			return false;
		return true;
	});
}

void
MainWindow::CopySelection()
{
	std::vector<int> which = fSong.SelectedClips();
	if (which.empty())
		return;
	fClipboard.clear();
	for (size_t i = 0; i < which.size(); i++)
		fClipboard.push_back(fSong.clips[(size_t)which[i]]);
	fClipboardTrack = fSong.clips[(size_t)fSong.selectedClip].track;
	fprintf(stderr, "arrange: copy %d clips\n", (int)which.size());
}

void
MainWindow::CutSelection()
{
	if (fSong.SelectedClips().empty())
		return;
	CopySelection();
	DeleteSelectedClip();
}

void
MainWindow::PasteClipboard(float beat)
{
	if (fClipboard.empty())
		return;
	auto takes = [this](const Clip& clip, int track) {
		return track >= 0 && track < (int)fSong.tracks.size()
			&& !fSong.tracks[(size_t)track].bus
			&& fSong.tracks[(size_t)track].midi != clip.audio;
	};
	float start = beat >= 0.f ? fSong.Snap(beat) : fSong.Snap(fSong.playhead);
	float first = fClipboard[0].startBeat;
	// The clip clicked last goes to the selected track, and the others keep
	// their distance to it. When a track cannot take its clip, they all go
	// back to the tracks they came from.
	int rows = fSong.selectedTrack >= 0
		? fSong.selectedTrack - fClipboardTrack : 0;
	for (size_t i = 0; i < fClipboard.size(); i++) {
		if (fClipboard[i].startBeat < first)
			first = fClipboard[i].startBeat;
		if (!takes(fClipboard[i], fClipboard[i].track + rows))
			rows = 0;
	}
	Song before = fSong;
	std::vector<int> made;
	for (size_t i = 0; i < fClipboard.size(); i++) {
		Clip clip = fClipboard[i];
		clip.track += rows;
		if (!takes(clip, clip.track))
			continue;
		clip.startBeat += start - first;
		made.push_back((int)fSong.clips.size());
		fSong.clips.push_back(clip);
	}
	if (made.empty())
		return;
	fSong.PickClips(made);
	fprintf(stderr, "arrange: paste %d clips at %.2f\n", (int)made.size(),
		start);
	ApplyEdit(before);
}

void
MainWindow::ClearArrangement()
{
	PushUndo();
	fSuspendUndo = true;
	fSong.tracks.clear();
	fSong.clips.clear();
	fSong.sections.clear();
	fSong.pool.clear();
	fSong.playhead = 0;
	fSong.cutBeat = 0;
	fSong.beatsPerBar = 4;
	fSong.beatUnit = 4;
	fSong.lengthBars = 32;
	fSong.keySignature = "C";
	fSong.notes.clear();
	fSong.marks.clear();
	fSong.title = "";
	fSong.artist = "";
	fSong.album = "";
	fSong.genre = "";
	fSong.year = "";
	fSong.copyright = "";
	fSong.selectedTrack = -1;
	fSong.selectedClip = -1;
	fSong.hasMaster = false;
	fScrollX = 0;
	InsertTracks(3, 1, "Audio 1", 0, NULL, 2);
	fSuspendUndo = false;
}

void
MainWindow::LoadArrangement(bool keep)
{
	float heldHead = fSong.playhead;
	bool heldLoop = fSong.loop;
	BString heldTrack;
	// The engine only takes a lane from two points up. A first point lives
	// here until the second one, so a reload must not drop it.
	std::vector<std::pair<BString, AutoPoint> > lonePoints;
	for (size_t i = 0; keep && i < fSong.autos.size(); i++) {
		const AutoPoint& point = fSong.autos[i];
		if (point.track < 0 || point.track >= (int)fSong.tracks.size())
			continue;
		int same = 0;
		for (size_t k = 0; k < fSong.autos.size(); k++) {
			if (fSong.autos[k].SameLane(point))
				same++;
		}
		if (same == 1)
			lonePoints.push_back(std::make_pair(
				fSong.tracks[(size_t)point.track].name, point));
	}
	BString heldClip;
	std::set<std::string> heldClips;
	std::set<std::string> heldTracks;
	if (keep) {
		std::vector<int> which = fSong.SelectedClips();
		for (size_t i = 0; i < which.size(); i++)
			heldClips.insert(
				fSong.clips[(size_t)which[i]].regionId.String());
		which = fSong.SelectedTracks();
		for (size_t i = 0; i < which.size(); i++)
			heldTracks.insert(fSong.tracks[(size_t)which[i]].name.String());
		if (fSong.selectedTrack >= 0
			&& fSong.selectedTrack < (int)fSong.tracks.size())
			heldTrack = fSong.tracks[(size_t)fSong.selectedTrack].name;
		if (fSong.selectedClip >= 0
			&& fSong.selectedClip < (int)fSong.clips.size())
			heldClip = fSong.clips[(size_t)fSong.selectedClip].regionId;
	}
	if (!engine_ok())
		return;
	char snap[128];
	char folder[512];
	snap[0] = '\0';
	folder[0] = '\0';
	if (engine_session_info(folder, (int)sizeof(folder), snap, (int)sizeof(snap))) {
		if (snap[0] != '\0')
			fSessionName = snap;
		if (folder[0] != '\0')
			fSessionFolder = folder;
	}
	engine_refresh();
	if (fArrange != NULL)
		fArrange->ForgetPoint();
	int tracks = engine_track_count();

	if (!keep) {
		fUndo.clear();
		fRedo.clear();
	}
	std::map<int, std::vector<AutoLane> > heldLanes;
	for (size_t i = 0; keep && i < fSong.tracks.size(); i++)
		heldLanes[fSong.tracks[i].key] = fSong.tracks[i].lanes;
	fSong.tracks.clear();
	fSong.clips.clear();
	fSong.sections.clear();
	fSong.notes.clear();
	fSong.autos.clear();
	fSong.marks.clear();
	if (!keep) {
		fSong.playhead = 0;
		fSong.loop = false;
		// The files of the session before this one, or none at all.
		fSong.pool.clear();
		std::vector<std::string> files;
		engine_media_files(&files);
		for (size_t i = 0; i < files.size(); i++) {
			PoolItem item;
			item.path = files[i].c_str();
			item.name = files[i].substr(files[i].rfind('/') + 1).c_str();
			item.name.ReplaceLast("%L.", ".");
			fSong.pool.push_back(item);
		}
		if (fInspector != NULL)
			fInspector->RescanFolders();
	}
	fSong.selectedTrack = tracks > 0 ? 0 : -1;
	fSong.selectedClip = -1;
	fSong.bpm = (float)engine_bpm();
	if (fSong.bpm < 1.f)
		fSong.bpm = 120.f;
	int perBar = 4;
	int unit = 4;
	if (engine_meter(&perBar, &unit)) {
		fSong.beatsPerBar = perBar;
		fSong.beatUnit = unit;
	}
	if (!keep)
		engine_song_info(&fSong);
	int rate = engine_sample_rate();
	if (rate > 0)
		fSong.sampleRate = rate;
	if (!keep)
		fScrollX = 0;

	const rgb_color colors[] = {
		ui_rgb(36, 150, 170),
		ui_rgb(196, 112, 48),
		ui_rgb(46, 140, 86),
		ui_rgb(126, 92, 176),
		ui_rgb(186, 84, 112)
	};
	bool stereo = false;
	for (int i = 0; i < tracks; i++) {
		EngineTrack info;
		if (!engine_track(i, &info))
			continue;
		Track track;
		track.name = info.name[0] != '\0' ? info.name : "Audio";
		track.key = info.key;
		if (heldLanes.count(track.key) > 0)
			track.lanes = heldLanes[track.key];
		track.color = colors[i % 5];
		track.fader = kFaderUnity;
		track.pan = 0;
		track.mute = false;
		track.solo = false;
		track.rec = false;
		track.input = false;
		EngineStrip strip;
		if (engine_strip(i, &strip)) {
			track.fader = strip.fader;
			track.pan = strip.pan;
			track.mute = strip.mute != 0;
			track.solo = strip.solo != 0;
			track.rec = strip.rec != 0;
			track.input = strip.input != 0;
		}
		track.midi = info.midi != 0;
		track.channels = info.channels;
		track.playlist = info.playlist;
		track.playlistName = info.playlist_name;
		track.output = "Master";
		char wired[96];
		engine_output_label(track.name.String(), wired, (int)sizeof(wired));
		if (wired[0] != '\0')
			track.output = wired;
		track.bus = info.bus != 0;
		if (track.channels == 2)
			stereo = true;
		for (int slot = 0; slot < 4; slot++) {
			for (int knob = 0; knob < 3; knob++)
				track.knob[slot][knob] = 0.5f;
			if (info.insert[slot][0] == '\0')
				continue;
			track.insert[slot] = info.insert[slot];
			track.insertOn[slot] = info.insert_on[slot] != 0;
			for (int knob = 0; knob < 3; knob++)
				track.knob[slot][knob] = info.knob[slot][knob];
			fprintf(stderr, "ui: insert %s %d %s %.2f %s\n",
				track.name.String(), slot, track.insert[slot].String(),
				track.knob[slot][0],
				track.insertOn[slot] ? "on" : "bypassed");
		}
		for (int slot = 0; slot < 2; slot++) {
			if (info.send[slot][0] == '\0')
				continue;
			track.send[slot] = info.send[slot];
			fprintf(stderr, "ui: send %s %d %s\n",
				track.name.String(), slot + 1, track.send[slot].String());
		}
		fSong.tracks.push_back(track);
	}

	int regions = engine_region_count();
	for (int i = 0; i < regions; i++) {
		EngineRegion region;
		if (!engine_region(i, &region))
			continue;
		if (region.track < 0 || region.track >= (int)fSong.tracks.size())
			continue;
		Clip clip;
		clip.track = region.track;
		clip.startBeat = (float)region.start_beats;
		clip.lengthBeats = (float)region.length_beats;
		if (clip.lengthBeats < 0.05f)
			clip.lengthBeats = 0.05f;
		clip.name = region.name[0] != '\0' ? region.name : "Audio";
		clip.color = fSong.tracks[region.track].color;
		clip.audio = region.channels > 0;
		clip.muted = region.muted != 0;
		clip.regionId = region.id;
		clip.scaleAmplitude = region.scale == 0.f ? 1.f : region.scale;
		clip.fadeIn = region.fade_in != 0;
		clip.fadeOut = region.fade_out != 0;
		clip.channels = region.channels > 0 ? region.channels : 1;
		clip.offsetBeats = (float)region.offset_beats;
		clip.sourceBeats = (float)region.source_beats;
		clip.waveBeats = 0;
		clip.peakId = peaks_load(region.path[0],
			region.path[1][0] != '\0' ? region.path[1] : NULL);
		if (clip.peakId >= 0) {
			int stored = peaks_channels(clip.peakId);
			if (stored == 1 || stored == 2)
				clip.channels = stored;
		}
		fSong.clips.push_back(clip);
		fSong.selectedTrack = clip.track;
		fSong.selectedClip = (int)fSong.clips.size() - 1;
	}
	if (stereo && !keep)
		fSong.trackHeight = 72.f;
	float beats = fSong.SongBeats();
	int per = fSong.beatsPerBar > 0 ? fSong.beatsPerBar : 4;
	int bars = (int)ceilf(beats / (float)per);
	if (bars < 1)
		bars = 1;
	fSong.lengthBars = bars;
	if (!keep)
		fSong.cutBeat = fSong.Snap(8);
	fSong.master = Track();
	fSong.master.name = "Master";
	fSong.master.bus = true;
	fSong.master.channels = 2;
	fSong.master.fader = kFaderUnity;
	fSong.master.color = ui_rgb(210, 176, 64);
	fSong.master.output = "Main Out";
	EngineStrip master;
	if (engine_master(&master)) {
		if (master.name[0] != '\0')
			fSong.master.name = master.name;
		fSong.master.fader = master.fader;
		fSong.master.pan = master.pan;
		fSong.master.mute = master.mute != 0;
		fSong.master.solo = master.solo != 0;
	}
	EngineTrack masterChain;
	if (engine_master_chain(&masterChain)) {
		for (int slot = 0; slot < 4; slot++) {
			if (masterChain.insert[slot][0] == '\0')
				continue;
			fSong.master.insert[slot] = masterChain.insert[slot];
			fSong.master.insertOn[slot] = masterChain.insert_on[slot] != 0;
			for (int knob = 0; knob < 3; knob++)
				fSong.master.knob[slot][knob] = masterChain.knob[slot][knob];
			fprintf(stderr, "ui: insert %s %d %s %.2f %s\n",
				fSong.master.name.String(), slot,
				fSong.master.insert[slot].String(),
				fSong.master.knob[slot][0],
				fSong.master.insertOn[slot] ? "on" : "bypassed");
		}
	}
	char wired[96];
	engine_output_label(fSong.master.name.String(), wired, (int)sizeof(wired));
	if (wired[0] != '\0')
		fSong.master.output = wired;
	int notes = engine_note_count();
	for (int i = 0; i < notes; i++) {
		EngineNote item;
		if (!engine_note(i, &item))
			continue;
		if (item.track < 0 || item.track >= (int)fSong.tracks.size())
			continue;
		MidiNote note;
		note.track = item.track;
		note.pitch = item.pitch;
		note.startBeat = item.start;
		note.lengthBeats = item.length;
		note.velocity = item.velocity;
		note.channel = item.channel;
		fSong.notes.push_back(note);
	}
	int autos = engine_auto_count();
	for (int i = 0; i < autos; i++) {
		EngineAuto item;
		if (!engine_auto(i, &item))
			continue;
		if (item.track < 0 || item.track >= (int)fSong.tracks.size())
			continue;
		AutoPoint point;
		point.track = item.track;
		point.kind = item.kind;
		point.slot = item.slot;
		point.param = item.param;
		point.beat = item.beat;
		point.value = item.value;
		fSong.autos.push_back(point);
	}
	reload_marks(fSong);
	fSong.hasMaster = true;
	if (keep) {
		fSong.playhead = heldHead;
		fSong.loop = heldLoop;
		if (heldTrack.Length() > 0) {
			for (int i = 0; i < (int)fSong.tracks.size(); i++) {
				if (fSong.tracks[(size_t)i].name == heldTrack) {
					fSong.selectedTrack = i;
					break;
				}
			}
		}
		fSong.selectedClip = -1;
		if (heldClip.Length() > 0) {
			for (int i = 0; i < (int)fSong.clips.size(); i++) {
				if (fSong.clips[(size_t)i].regionId == heldClip) {
					fSong.selectedClip = i;
					fSong.selectedTrack = fSong.clips[(size_t)i].track;
					break;
				}
			}
		}
		for (size_t i = 0; i < fSong.clips.size(); i++) {
			Clip& clip = fSong.clips[i];
			clip.selected = heldClips.count(clip.regionId.String()) != 0;
		}
		for (size_t i = 0; i < fSong.tracks.size(); i++) {
			Track& track = fSong.tracks[i];
			track.selected = heldTracks.count(track.name.String()) != 0;
		}
		SyncDirty();
	} else
		MarkClean();
	for (size_t i = 0; i < lonePoints.size(); i++) {
		AutoPoint point = lonePoints[i].second;
		for (point.track = (int)fSong.tracks.size() - 1; point.track >= 0
			&& fSong.tracks[(size_t)point.track].name != lonePoints[i].first;)
			point.track--;
		bool taken = point.track < 0;
		for (size_t k = 0; !taken && k < fSong.autos.size(); k++)
			taken = fSong.autos[k].SameLane(point);
		if (!taken)
			fSong.autos.push_back(point);
	}
	fSong.held = engine_hold();
	fprintf(stderr, "ui: notes %d autos %d\n",
		(int)fSong.notes.size(), (int)fSong.autos.size());
	fprintf(stderr, "ui: arrangement %d tracks %d clips height %.0f\n",
		(int)fSong.tracks.size(), (int)fSong.clips.size(), fSong.trackHeight);
}

// The tracks have other playlists now. Undo goes back to the ones before.
void
MainWindow::TakePlaylists(const Song& before)
{
	LoadArrangement(true);
	fSong.selectedClip = -1;
	ApplyEdit(before);
}

// The same items for the Track menu and for the menu on a track.
void
MainWindow::FillPlaylistMenu(BMenu* menu)
{
	while (menu->CountItems() > 0)
		delete menu->RemoveItem((int32)0);
	const char* track = selected_track_name(fSong);
	std::vector<EnginePlaylist> lists;
	if (track != NULL)
		lists = engine_playlists(track);
	for (size_t i = 0; i < lists.size(); i++) {
		BMessage* use = new BMessage(kMsgMenuAction);
		use->AddString("action", "use-playlist");
		use->AddString("playlist", lists[i].id.c_str());
		BMenuItem* item = new BMenuItem(lists[i].name.c_str(), use);
		item->SetMarked(lists[i].current);
		item->SetTarget(this);
		menu->AddItem(item);
	}
	if (!lists.empty())
		menu->AddSeparatorItem();
	add_action(menu, "New Playlist", "new-playlist", kMsgMenuAction);
	add_action(menu, "Copy Playlist", "copy-playlist", kMsgMenuAction);
	add_action(menu, "Rename Playlist...", "rename-playlist", kMsgMenuAction);
	for (int32 i = menu->CountItems() - 3; i < menu->CountItems(); i++) {
		menu->ItemAt(i)->SetTarget(this);
		menu->ItemAt(i)->SetEnabled(!lists.empty());
	}
}

void
MainWindow::ShowPlaylistMenu(BPoint screen)
{
	BPopUpMenu* menu = new BPopUpMenu("playlist", false, false);
	FillPlaylistMenu(menu);
	menu->SetAsyncAutoDestruct(true);
	menu->Go(screen, true, true, true);
}

void
MainWindow::ReloadKept()
{
	LoadArrangement(true);
	InvalidateSong();
}

int
MainWindow::SelectedAudioTrack()
{
	int track = fSong.selectedTrack;
	if (track >= 0 && track < (int)fSong.tracks.size()) {
		if (!fSong.tracks[(size_t)track].midi)
			return track;
		fprintf(stderr, "engine: import refused, midi\n");
		return -1;
	}
	for (int i = 0; i < (int)fSong.tracks.size(); i++) {
		if (!fSong.tracks[(size_t)i].midi)
			return i;
	}
	fprintf(stderr, "engine: import refused\n");
	return -1;
}

namespace {

// Says what is being imported and how far it is. It floats in the corner
// and takes no focus, so the session stays usable under it.
class ImportWindow : public BWindow {
public:
	ImportWindow(BRect over, BMessenger target)
		:
		BWindow(BRect(0, 0, 330, 58), "Importing", B_FLOATING_WINDOW_LOOK,
			B_FLOATING_APP_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
				| B_NOT_CLOSABLE | B_AVOID_FOCUS),
		fTarget(target),
		fTicks(0)
	{
		BView* back = new BView(Bounds(), "back", B_FOLLOW_ALL, B_WILL_DRAW);
		back->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		AddChild(back);
		fBar = new BStatusBar(BRect(10, 4, 240, 50), "bar", "Importing");
		fBar->SetMaxValue(1.f);
		back->AddChild(fBar);
		fButton = new BButton(BRect(252, 22, 322, 48), "cancel", "Cancel",
			new BMessage('cncl'));
		back->AddChild(fButton);
		MoveTo(over.right - 330 - 16, over.bottom - 58 - 16);
		fRunner = new BMessageRunner(BMessenger(this), new BMessage('tick'),
			150000);
	}

	~ImportWindow()
	{
		delete fRunner;
	}

	void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case 'file':
			{
				SetTitle(message->FindString("title"));
				BString text(message->FindString("text"));
				// The name shares its line with the dots.
				be_plain_font->TruncateString(&text, B_TRUNCATE_MIDDLE, 200.f);
				fBar->Reset(text.String());
				fBar->SetMaxValue(1.f);
				break;
			}
			case 'tick':
			{
				// The dots move even when the bar has nothing new to show.
				static const char* const dots[] = { ".", "..", "..." };
				fBar->SetTo(engine_import_progress(), NULL,
					dots[(fTicks++ / 3) % 3]);
				break;
			}
			case 'cncl':
				fButton->SetEnabled(false);
				fTarget.SendMessage(kMsgImportCancel);
				break;
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	BMessenger			fTarget;
	BStatusBar*			fBar;
	BButton*			fButton;
	BMessageRunner*		fRunner;
	int					fTicks;
};

struct ImportJob {
	BString			path;
	BString			track;
	float			beat;
	BMessenger		target;
};

// Everything slow happens here: decoding, writing, and the waveform.
int32
import_thread(void* data)
{
	ImportJob* job = (ImportJob*)data;
	BMessage done(kMsgImportFile);
	done.AddString("path", job->path);
	done.AddString("track", job->track);
	done.AddFloat("beat", job->beat);
	EngineImport* read = engine_import_read(job->path.String());
	if (read != NULL) {
		std::string a;
		std::string b;
		if (!engine_import_is_midi(job->path.String())) {
			engine_import_paths(read, &a, &b);
			done.AddInt32("peaks",
				peaks_load(a.c_str(), b.empty() ? NULL : b.c_str()));
		}
		done.AddPointer("read", read);
	} else if (engine_import_cancelled())
		done.AddBool("cancelled", true);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}

struct ExportJob {
	int				mode;
	BString			region;
	BString			path;
	BMessenger		target;
};

int32
export_thread(void* data)
{
	ExportJob* job = (ExportJob*)data;
	bool ok = job->mode == kExportClip
		? engine_export_region(job->region.String(), job->path.String())
		: engine_export(job->mode, job->path.String());
	BMessage done(kMsgExportDone);
	done.AddBool("ok", ok);
	done.AddBool("cancelled", engine_import_cancelled());
	done.AddString("path", job->path);
	done.AddInt32("mode", job->mode);
	done.AddString("why", engine_export_error().c_str());
	job->target.SendMessage(&done);
	delete job;
	return 0;
}

struct WorkJob {
	EngineWork*		work;
	BMessenger		target;
};

// The waveform of a new clip is read here too.
int32
work_thread(void* data)
{
	WorkJob* job = (WorkJob*)data;
	BMessage done(kMsgWorkDone);
	engine_work_run(job->work);
	for (size_t i = 0; i < job->work->items.size()
		&& !engine_import_cancelled(); i++) {
		EngineWorkItem& item = job->work->items[i];
		if (item.ok && !item.path[0].empty())
			item.peaks = peaks_load(item.path[0].c_str(),
				item.path[1].empty() ? NULL : item.path[1].c_str());
	}
	done.AddBool("cancelled", engine_import_cancelled());
	done.AddPointer("work", job->work);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}

} // namespace

// Takes the work. Without items it is for the selected clips.
void
MainWindow::StartWork(EngineWork* work)
{
	static const char* const kDoing[] = { "Reversing", "Shifting the pitch of",
		"Stripping silence from", "Normalizing", "Measuring", "Bouncing",
		"Consolidating" };
	if (work->kind != kWorkConsolidate) {
		std::vector<int> which = fSong.SelectedClips();
		for (size_t i = 0; i < which.size(); i++) {
			const Clip& clip = fSong.clips[(size_t)which[i]];
			if (clip.audio && clip.regionId.Length() > 0) {
				work->items.push_back(
					EngineWorkItem(clip.regionId.String()));
			}
		}
	}
	if (work->items.empty() || ImportBusy()) {
		delete work;
		return;
	}
	if (fPlaying && (work->kind == kWorkBounce
			|| work->kind == kWorkConsolidate))
		Stop();
	WorkJob* job = new WorkJob;
	job->work = work;
	job->target = BMessenger(this);
	engine_import_allow();
	BString text(kDoing[work->kind]);
	bool tracks = work->kind == kWorkConsolidate;
	if (work->items.size() > 1) {
		text << " " << (int32)work->items.size()
			<< (tracks ? " tracks" : " clips");
	} else if (tracks)
		text << " " << work->items[0].id.c_str();
	else {
		int index = FindClip(work->items[0].id.c_str());
		text << " " << fSong.clips[(size_t)index].name;
	}
	thread_id thread = spawn_thread(work_thread, "clip work",
		B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		delete work;
		delete job;
		return;
	}
	fImporting = true;
	ShowProgress("Working", text);
	resume_thread(thread);
}

int
MainWindow::FindClip(const char* regionId) const
{
	for (size_t i = 0; i < fSong.clips.size(); i++) {
		if (fSong.clips[i].regionId == regionId)
			return (int)i;
	}
	return -1;
}

void
MainWindow::FinishWork(BMessage* message)
{
	void* data = NULL;
	message->FindPointer("work", &data);
	std::unique_ptr<EngineWork> work((EngineWork*)data);
	fImporting = false;
	NextImport();
	if (!work || message->FindBool("cancelled"))
		return;
	Song before = fSong;
	int placed = engine_work_place(work.get());
	BString report;
	BString failed;
	for (size_t i = 0; i < work->items.size(); i++) {
		const EngineWorkItem& item = work->items[i];
		int index = FindClip(item.id.c_str());
		BString name(work->kind == kWorkConsolidate ? item.id.c_str()
			: index >= 0 ? fSong.clips[(size_t)index].name.String() : "Clip");
		if (!item.ok) {
			failed << name << ": " << item.why.c_str() << "\n";
			continue;
		}
		if (work->kind == kWorkBounce) {
			BString path(item.placed.path[0]);
			AddMedia(path);
			if (fSong.pool.back().path == path)
				fSong.pool.back().name = item.placed.name;
			continue;
		}
		if (index < 0)
			continue;
		Clip& clip = fSong.clips[(size_t)index];
		if (work->kind == kWorkLoudness) {
			BString line;
			line.SetToFormat("%s: %.1f LUFS\n", name.String(), item.lufs);
			report << line;
		} else if (work->kind == kWorkNormalize)
			clip.scaleAmplitude = item.scale;
		else if (work->kind == kWorkStrip) {
			clip.startBeat = (float)item.start_beats;
			clip.lengthBeats = (float)item.length_beats;
			clip.offsetBeats = (float)item.offset_beats;
		} else {
			// The gain, the fades and mute stay as they were.
			clip.regionId = item.placed.id;
			clip.name = item.placed.name;
			ui_strip_wav(clip.name);
			clip.lengthBeats = (float)item.placed.length_beats;
			clip.offsetBeats = 0;
			clip.sourceBeats = (float)item.placed.source_beats;
			clip.waveBeats = 0;
			clip.channels = item.placed.channels > 1 ? 2 : 1;
			clip.peakId = item.peaks;
		}
	}
	if (placed > 0 && work->kind == kWorkConsolidate)
		LoadArrangement(true);
	if (placed > 0 && work->kind == kWorkBounce) {
		if (fInspector != NULL)
			fInspector->ShowFiles();
		NoteDirty();
		InvalidateSong();
	} else if (placed > 0 && work->kind != kWorkLoudness)
		ApplyEdit(before);
	if (failed.Length() > 0) {
		if (report.Length() > 0)
			report << "\n";
		report << "Not done:\n" << failed;
	}
	if (report.Length() > 0) {
		BAlert* alert = new BAlert(work->kind == kWorkLoudness ? "Loudness"
			: "MediaWerks", report.String(), "OK");
		alert->Go(NULL);
	}
}

// Every export asks for a name and a place first.
void
MainWindow::AskExport(int mode, const BString& region, const BString& clip)
{
	if (ImportBusy())
		return;
	BString folder(mode == kExportStems ? paths().stems.c_str()
		: fExportFolder.Length() > 0 ? fExportFolder.String()
		: engine_mixdown_folder().c_str());
	create_directory(folder.String(), 0755);
	const char* tail = mode == kExportStems ? " raw stems"
		: mode == kExportClip ? " raw" : " mix";
	const char* extension = mode == kExportStems ? "" : ".wav";
	BString base(mode == kExportClip && clip.Length() > 0 ? clip : fSessionName);
	base.ReplaceAll('/', '-');
	base << tail;
	// A name that is free, so nothing is replaced by just pressing Enter.
	BString name(base);
	name << extension;
	for (int n = 2; n < 1000
		&& BEntry((BString(folder) << "/" << name).String()).Exists(); n++) {
		name = base;
		name << " " << n << extension;
	}
	BMessage chosen(kMsgExportChosen);
	chosen.AddInt32("mode", mode);
	chosen.AddString("region", region);
	if (fExportPanel == NULL) {
		BMessenger self(this);
		fExportPanel = new BFilePanel(B_SAVE_PANEL, &self, NULL,
			B_DIRECTORY_NODE, false);
	}
	fExportPanel->SetMessage(&chosen);
	fExportPanel->SetPanelDirectory(folder.String());
	fExportPanel->SetSaveText(name.String());
	fExportPanel->SetButtonLabel(B_DEFAULT_BUTTON, "Export");
	if (fExportPanel->Window()->Lock()) {
		fExportPanel->Window()->SetTitle(mode == kExportStems
			? "Export Raw Stems: name the new folder"
			: mode == kExportClip ? "Export Raw Audio" : "Export Mixdown");
		// The panel only looks at the name again when it is typed.
		BControl* button = dynamic_cast<BControl*>(
			fExportPanel->Window()->FindView("default button"));
		if (button != NULL)
			button->SetEnabled(true);
		fExportPanel->Window()->Unlock();
	}
	fExportPanel->Show();
}

void
MainWindow::ExportChosen(BMessage* message)
{
	int32 mode = kExportMix;
	message->FindInt32("mode", &mode);
	BString path(message->FindString("path"));
	entry_ref folder;
	const char* name = message->FindString("name");
	if (message->FindRef("directory", &folder) == B_OK && name != NULL
		&& name[0] != '\0') {
		BPath place(&folder);
		if (place.InitCheck() != B_OK)
			return;
		path = place.Path();
		if (mode != kExportStems)
			fExportFolder = path;
		path << "/" << name;
	}
	if (path.Length() == 0)
		return;
	if (mode != kExportStems && !path.IEndsWith(".wav")) {
		path << ".wav";
		// The panel only asked about the name without the ending.
		if (BEntry(path.String()).Exists()) {
			BString text("\"");
			text << BPath(path.String()).Leaf()
				<< "\" already exists there. Replace it?";
			BAlert* alert = new BAlert("Export", text.String(), "Cancel",
				"Replace", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() != 1)
				return;
		}
	}
	StartExport(mode, path, message->FindString("region"));
}

void
MainWindow::StartExport(int mode, const BString& path, const char* region)
{
	if (ImportBusy())
		return;
	if (fPlaying)
		Stop();
	ExportJob* job = new ExportJob;
	job->mode = mode;
	job->path = path;
	job->region = region;
	job->target = BMessenger(this);
	engine_import_allow();
	thread_id thread = spawn_thread(export_thread, "export",
		B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		delete job;
		return;
	}
	fImporting = true;
	ShowProgress("Exporting", mode == kExportStems ? "Exporting raw stems"
		: mode == kExportClip ? "Exporting raw audio" : "Exporting mixdown");
	resume_thread(thread);
}

void
MainWindow::ShowProgress(const char* title, const BString& text)
{
	if (fImportWindow == NULL) {
		fImportWindow = new ImportWindow(Frame(), BMessenger(this));
		fImportWindow->Show();
	}
	BMessage now('file');
	now.AddString("title", title);
	now.AddString("text", text);
	fImportWindow->PostMessage(&now);
}

bool
MainWindow::SaveFirst()
{
	SyncDirty();
	if (!fDirty)
		return true;
	BString text("Save the changes to \"");
	text << fSessionName << "\" first?";
	BAlert* alert = new BAlert("Save", text.String(), "Cancel", "Don't save",
		"Save", B_WIDTH_AS_USUAL, B_OFFSET_SPACING, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	int32 choice = alert->Go();
	if (choice == 1)
		return true;
	if (choice != 2)
		return false;
	if (engine_ok() && !engine_save()) {
		tell_problem("The session was not saved.");
		return false;
	}
	MarkClean();
	return true;
}

void
MainWindow::StartImport(const std::vector<BString>& files,
	const BString& track, float beat)
{
	if (files.empty())
		return;
	// No track to put them on: list them under Media, ready to drag. MIDI
	// files bring their own tracks.
	std::vector<BString> placed;
	std::vector<BString> listed;
	for (size_t i = 0; i < files.size(); i++) {
		if (track.Length() > 0 || engine_import_is_midi(files[i].String()))
			placed.push_back(files[i]);
		else
			listed.push_back(files[i]);
	}
	if (!listed.empty()) {
		PushUndo();
		for (size_t i = 0; i < listed.size(); i++)
			AddMedia(listed[i]);
		NoteDirty();
		if (fInspector != NULL)
			fInspector->ShowFiles();
		InvalidateSong();
	}
	if (placed.empty())
		return;
	for (size_t i = 0; i < placed.size(); i++) {
		ImportItem item;
		item.path = placed[i];
		item.track = track;
		item.beat = beat;
		item.newTrack = false;
		fImports.push_back(item);
	}
	if (!fImporting)
		NextImport();
}

// One step to undo, with the tracks it makes. The first thing in a song also
// brings its tempo.
bool
MainWindow::PlaceMidi(EngineImport* read, const char* path, const char* track,
	float beat)
{
	Song before = Before();
	double bpm = 0;
	int beats = 4;
	int unit = 4;
	if (fSong.clips.empty() && engine_import_tempo(read, &bpm, &beats, &unit)) {
		fSong.bpm = (float)bpm;
		fSong.beatsPerBar = beats;
		fSong.beatUnit = unit;
		ApplyTimeline();
	}
	std::string first;
	int placed = engine_import_place_midi(read, track, beat, &first);
	TakeClips(before);
	if (placed < 1)
		return false;
	AddMedia(path);
	int index = track_named(fSong, first.c_str());
	if (index >= 0)
		fSong.selectedTrack = index;
	NoteDirty();
	InvalidateSong();
	return true;
}

// Files let go over the arrangement, from the Files tab or from Tracker.
void
MainWindow::DropFiles(const std::vector<BString>& files, const Hit& hit)
{
	if (files.empty() || hit.area != kHitArrange)
		return;
	if (fPlaying)
		Stop();
	bool lane = hit.track >= 0 && hit.track < (int)fSong.tracks.size();
	BString under(lane ? fSong.tracks[(size_t)hit.track].name : BString());
	bool midi = lane && fSong.tracks[(size_t)hit.track].midi;
	float beat = fSong.Snap(hit.beat);
	for (size_t i = 0; i < files.size(); i++) {
		bool midiFile = engine_import_is_midi(files[i].String());
		ImportItem item;
		item.path = files[i];
		item.beat = beat;
		item.newTrack = false;
		// The first file goes on the track under the mouse if it can. Every
		// other file gets a track of its own, so stems do not pile up.
		if (lane && midi == midiFile) {
			item.track = under;
			lane = false;
		} else
			item.newTrack = !midiFile;
		fImports.push_back(item);
	}
	if (!fImporting)
		NextImport();
}

// An audio track at the end, named after the file. Empty if there is none.
BString
MainWindow::AddTrackForFile(const char* path)
{
	BString name(leaf_name(path));
	int32 dot = name.FindLast('.');
	if (dot > 0)
		name.Truncate(dot);
	name.ReplaceSet("/\\:%", "-");
	name.Trim();
	if (name.Length() == 0)
		name = "Audio";
	BString free(name);
	for (int i = 2; track_named(fSong, free.String()) >= 0; i++) {
		free = name;
		free << " " << i;
	}
	size_t had = fSong.tracks.size();
	InsertTracks(3, 1, free.String(), 0, NULL, 2);
	if (fSong.tracks.size() <= had || fSong.selectedTrack < 0
		|| fSong.selectedTrack >= (int)fSong.tracks.size())
		return BString();
	return fSong.tracks[(size_t)fSong.selectedTrack].name;
}

void
MainWindow::NextImport()
{
	if (fImports.empty()) {
		if (fImportWindow != NULL && fImportWindow->Lock())
			fImportWindow->Quit();
		fImportWindow = NULL;
		if (fImportFailed.Length() > 0) {
			BString text("These files could not be imported:\n\n");
			text << fImportFailed;
			fImportFailed = "";
			BAlert* alert = new BAlert("Import", text.String(), "OK");
			alert->Go(NULL);
		}
		return;
	}
	ImportItem item = fImports.front();
	fImports.pop_front();
	ImportJob* job = new ImportJob;
	job->path = item.path;
	job->track = item.track;
	fImportNewTrack = item.newTrack;
	job->beat = item.beat;
	job->target = BMessenger(this);
	engine_import_allow();
	thread_id thread = spawn_thread(import_thread, "import",
		B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		delete job;
		fImportFailed << leaf_name(item.path) << "\n";
		fImports.clear();
		NextImport();
		return;
	}
	fImporting = true;
	BString text("Importing ");
	text << leaf_name(item.path);
	ShowProgress("Importing", text);
	resume_thread(thread);
}

bool
MainWindow::ImportBusy()
{
	if (!fImporting)
		return false;
	BAlert* alert = new BAlert("Import",
		"An import or export is still running. Wait for it, or cancel it, "
		"and try again.", "OK");
	alert->Go(NULL);
	return true;
}

// Media lists each file once, by its full path.
void
MainWindow::AddMedia(const BString& path)
{
	for (size_t i = 0; i < fSong.pool.size(); i++) {
		if (fSong.pool[i].path == path)
			return;
	}
	PoolItem item;
	item.path = path;
	item.name = leaf_name(path);
	fSong.pool.push_back(item);
}

void
MainWindow::AddPlacedClip(int track, float beat, const EnginePlacement& placed,
	int peakId)
{
	if (track < 0 || track >= (int)fSong.tracks.size())
		return;
	Clip clip;
	clip.track = track;
	clip.startBeat = beat;
	clip.lengthBeats = (float)placed.length_beats;
	if (clip.lengthBeats < 0.05f)
		clip.lengthBeats = 0.05f;
	clip.name = placed.name[0] != '\0' ? placed.name : "Audio";
	ui_strip_wav(clip.name);
	clip.color = fSong.tracks[(size_t)track].color;
	clip.audio = true;
	// A new region starts with both short fades on, so it does not click.
	clip.fadeIn = true;
	clip.fadeOut = true;
	clip.channels = placed.channels > 0 ? placed.channels : 1;
	if (clip.channels > 2)
		clip.channels = 2;
	clip.regionId = placed.id;
	clip.offsetBeats = 0;
	clip.sourceBeats = (float)placed.source_beats;
	if (clip.sourceBeats < clip.lengthBeats)
		clip.sourceBeats = clip.lengthBeats;
	// -2 is a file nobody has read for its waveform yet.
	clip.peakId = peakId != -2 ? peakId : peaks_load(placed.path[0],
		placed.path[1][0] != '\0' ? placed.path[1] : NULL);
	if (clip.peakId >= 0) {
		int stored = peaks_channels(clip.peakId);
		if (stored == 1 || stored == 2)
			clip.channels = stored;
	}
	fSong.clips.push_back(clip);
	fSong.selectedTrack = track;
	fSong.selectedClip = (int)fSong.clips.size() - 1;
}

void
MainWindow::BakeAutoShape(int shape, float start)
{
	int track = fSong.selectedTrack;
	if (track < 0 || track >= (int)fSong.tracks.size())
		return;
	if (shape < 1 || shape > 4)
		shape = 1;
	if (start < 0.f)
		start = fSong.playhead < 0.f ? 0.f : fSong.playhead;
	const float span = 4.f;
	fSong.showAuto = true;
	fSong.autoShape = shape;
	AutoLane lane;
	lane.kind = 0;
	fSong.RevealLane(track, lane);
	PushUndo();
	for (int i = (int)fSong.autos.size() - 1; i >= 0; i--) {
		const AutoPoint& point = fSong.autos[(size_t)i];
		if (point.track != track || point.kind != 0)
			continue;
		if (point.beat + 0.001f < start || point.beat - 0.001f > start + span)
			continue;
		fSong.autos.erase(fSong.autos.begin() + i);
	}
	const char* label = "line";
	int count = 0;
	if (shape == 4) {
		label = "bend";
		float beats[3] = { start, start + span * 0.5f, start + span };
		float values[3] = { 0.40f, 0.88f, 0.40f };
		for (int i = 0; i < 3; i++) {
			AutoPoint point;
			point.track = track;
			point.kind = 0;
			point.beat = beats[i];
			point.value = values[i];
			fSong.autos.push_back(point);
			count++;
		}
	} else {
		const int steps = 9;
		for (int i = 0; i < steps; i++) {
			float t = (float)i / (float)(steps - 1);
			float value = 0.2f + 0.7f * t;
			if (shape == 2) {
				label = "parabola";
				value = 4.f * t * (1.f - t);
			} else if (shape == 3) {
				label = "sine";
				value = 0.5f + 0.35f * sinf(6.2831853f * t);
			}
			if (value < 0.f)
				value = 0.f;
			if (value > 1.f)
				value = 1.f;
			AutoPoint point;
			point.track = track;
			point.kind = 0;
			point.beat = start + span * t;
			point.value = value;
			fSong.autos.push_back(point);
			count++;
		}
	}
	fprintf(stderr, "ui: auto shape %s %d\n", label, count);
	CommitEdit();
}

void
MainWindow::AddAutoPoint(int track, float beat, float value, int kind)
{
	if (track < 0 || track >= (int)fSong.tracks.size())
		return;
	if (kind < 0 || kind > 2)
		kind = 0;
	if (beat < 0.f)
		beat = 0.f;
	AutoLane lane;
	lane.kind = kind;
	fSong.RevealLane(track, lane);
	if (kind == 1) {
		if (value < -1.f)
			value = -1.f;
		if (value > 1.f)
			value = 1.f;
	} else {
		if (value < 0.f)
			value = 0.f;
		if (value > 1.f)
			value = 1.f;
	}
	PushUndo();
	AutoPoint point;
	point.track = track;
	point.kind = kind;
	point.slot = kind == 2 ? lane.slot : 0;
	point.param = kind == 2 ? lane.param : 0;
	point.beat = beat;
	point.value = value;
	fSong.autos.push_back(point);
	fprintf(stderr, "ui: auto %d kind %d %.2f %.2f\n", track, kind, beat, value);
	CommitEdit();
}

void
MainWindow::PaintClip(int track, float beat)
{
	if (track < 0 || track >= (int)fSong.tracks.size())
		return;
	if (fSong.tracks[(size_t)track].midi) {
		fprintf(stderr, "engine: paint refused, midi\n");
		return;
	}
	double beats = fSong.beatsPerBar > 0 ? (double)fSong.beatsPerBar : 1.0;
	Song before = fSong;
	EnginePlacement placed;
	if (!engine_paint(fSong.tracks[(size_t)track].name.String(), beat, beats,
		&placed))
		return;
	AddPlacedClip(track, beat, placed);
	ApplyEdit(before);
}

// The selected clips on the track of this one. A clip alone takes the next
// one with it.
void
MainWindow::CombineClip(int index)
{
	if (index < 0 || index >= (int)fSong.clips.size())
		return;
	int track = fSong.clips[(size_t)index].track;
	std::vector<int> which;
	if (fSong.ClipSelected(index))
		which = fSong.SelectedClips();
	for (size_t i = which.size(); i > 0; i--) {
		if (fSong.clips[(size_t)which[i - 1]].track != track)
			which.erase(which.begin() + (i - 1));
	}
	if (which.size() < 2) {
		which.assign(1, index);
		int next = fSong.NextOnTrack(index);
		if (next < 0)
			return;
		which.push_back(next);
		std::sort(which.begin(), which.end());
	}
	std::vector<std::string> ids;
	float start = fSong.clips[(size_t)index].startBeat;
	for (size_t i = 0; i < which.size(); i++) {
		const Clip& clip = fSong.clips[(size_t)which[i]];
		ids.push_back(clip.regionId.String());
		start = std::min(start, clip.startBeat);
	}
	Song before = fSong;
	EnginePlacement placed;
	if (!engine_combine_regions(ids, &placed))
		return;
	for (size_t i = which.size(); i > 0; i--)
		fSong.clips.erase(fSong.clips.begin() + which[i - 1]);
	AddPlacedClip(track, start, placed);
	ApplyEdit(before);
}

void
MainWindow::InsertTracks(int position, int count, const char* name, int type,
	const char* instrument, int channels)
{
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	if (name == NULL || name[0] == '\0')
		name = "Audio";
	bool wantInstrument = instrument != NULL && instrument[0] != '\0'
		&& strcmp(instrument, "None") != 0;
	if (wantInstrument && type != 1 && type != 3) {
		fprintf(stderr, "engine: route refused, instrument\n");
		return;
	}
	if (type < 0 || type > 5) {
		fprintf(stderr, "engine: route refused\n");
		return;
	}
	if (type == 0 || type == 2 || type == 5) {
		if (channels < 1)
			channels = 2;
		else if (channels > 2)
			channels = 2;
	}
	if (fPlaying)
		Stop();
	const char* relative = NULL;
	if (fSong.selectedTrack >= 0
		&& fSong.selectedTrack < (int)fSong.tracks.size())
		relative = fSong.tracks[(size_t)fSong.selectedTrack].name.String();
	EnginePlug plug;
	memset(&plug, 0, sizeof(plug));
	if (wantInstrument) {
		snprintf(plug.name, sizeof(plug.name), "%s", instrument);
		plug.format = -1;
		const Effect* effect = fSong.FindEffect(instrument);
		if (effect != NULL) {
			snprintf(plug.path, sizeof(plug.path), "%s", effect->path.String());
			snprintf(plug.uid, sizeof(plug.uid), "%s", effect->uid.String());
			plug.format = effect->format;
		}
	}
	const EnginePlug* chosen = wantInstrument ? &plug : NULL;
	Song before = Before();
	bool added = false;
	if (type == 1)
		added = engine_add_midi_track(name, count, position, relative, chosen);
	else if (type == 3)
		added = engine_add_midi_bus(name, count, position, relative, chosen);
	else if (type == 4)
		added = engine_add_vca(name, count, position, relative);
	else if (type == 5)
		added = engine_add_foldback(name, channels, count, position, relative);
	else
		added = engine_add_audio_route(name, channels, count, type == 2 ? 1 : 0,
			position, relative);
	if (!added) {
		BString text("The track could not be added.");
		if (wantInstrument)
			text << " The instrument " << instrument << " may not work here.";
		(new BAlert("Track", text.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT))->Go(NULL);
		return;
	}
	TakeClips(before);
	if (before.tracks.empty() && !fSong.tracks.empty()
		&& fSong.tracks[0].channels == 2)
		fSong.trackHeight = 72.f;
	int picked = track_named(fSong, name);
	const char* stem = name;
	char stemBuf[96];
	if (picked < 0 && name != NULL) {
		const char* pct = strchr(name, '%');
		if (pct != NULL) {
			size_t n = (size_t)(pct - name);
			if (n >= sizeof(stemBuf))
				n = sizeof(stemBuf) - 1;
			memcpy(stemBuf, name, n);
			stemBuf[n] = '\0';
			while (n > 0 && stemBuf[n - 1] == ' ')
				stemBuf[--n] = '\0';
			stem = stemBuf;
		}
	}
	if (picked < 0 && stem != NULL && stem[0] != '\0') {
		size_t length = strlen(stem);
		for (int i = 0; i < (int)fSong.tracks.size(); i++) {
			const char* got = fSong.tracks[(size_t)i].name.String();
			if (strncmp(got, stem, length) == 0)
				picked = i;
		}
	}
	if (picked >= 0)
		fSong.selectedTrack = picked;
	InvalidateSong();
}

void
MainWindow::OpenSession(const char* name, const char* folder)
{
	if (name == NULL || name[0] == '\0' || folder == NULL || folder[0] == '\0')
		return;
	if (ImportBusy() || !SaveFirst())
		return;
	if (fPlaying)
		Stop();
	ask_about_backup(folder, name);
	if (!engine_open_session(folder, name)) {
		tell_problem("The session was not opened.");
		if (engine_session_reopened()) {
			LoadArrangement();
			InvalidateSong();
		}
		return;
	}
	plugin_editors_shutdown();
	LoadArrangement();
	InvalidateSong();
}

void
MainWindow::ShowOpenPanel()
{
	if (fOpenPanel == NULL) {
		static SessionRefFilter filter;
		entry_ref start;
		BEntry entry(paths().projects.c_str());
		BMessenger self(this);
		BMessage* chosen = new BMessage(kMsgOpenChosen);
		if (entry.GetRef(&start) == B_OK) {
			fOpenPanel = new BFilePanel(B_OPEN_PANEL, &self, &start,
				B_FILE_NODE, false, chosen, &filter);
		} else {
			fOpenPanel = new BFilePanel(B_OPEN_PANEL, &self, NULL, B_FILE_NODE,
				false, chosen, &filter);
		}
		fOpenPanel->Window()->SetTitle("Open Session");
	}
	fOpenPanel->Show();
}

void
MainWindow::ShowImportPanel()
{
	if (fImportPanel == NULL) {
		entry_ref start;
		BEntry entry(paths().samples.c_str());
		BMessenger self(this);
		BMessage* chosen = new BMessage(kMsgImportChosen);
		if (entry.GetRef(&start) == B_OK) {
			fImportPanel = new BFilePanel(B_OPEN_PANEL, &self, &start,
				B_FILE_NODE, true, chosen);
		} else {
			fImportPanel = new BFilePanel(B_OPEN_PANEL, &self, NULL,
				B_FILE_NODE, true, chosen);
		}
		fImportPanel->Window()->SetTitle("Import Audio or MIDI");
	}
	fImportPanel->Show();
}

bool
MainWindow::ActivateDialog(BWindow* window)
{
	if (window == NULL)
		return false;
	if (!window->Lock())
		return false;
	window->Activate(true);
	window->Unlock();
	return true;
}

void
MainWindow::Nudge(float direction)
{
	float step = fSong.snapBeats > 0 ? (float)fSong.snapBeats : 1.f;
	SetPlayhead(fSong.playhead + direction * step);
}

void
MainWindow::SetPlayhead(float beat, bool locate)
{
	if (beat < 0)
		beat = 0;
	float previous = fSong.playhead;
	fSong.playhead = beat;
	if (locate && engine_ok())
		engine_locate_beats(beat);
	if (fArrange != NULL) {
		float head = beat * fSong.beatWidth;
		float viewW = fArrange->Bounds().Width();
		float target = fScrollX;
		if (head - fScrollX > viewW - 48.f)
			target = head - viewW * 0.3f;
		else if (head - fScrollX < 48.f)
			target = head - 48.f;
		if (target < 0)
			target = 0;
		if (target != fScrollX)
			SetScrollX(target);
	}
	InvalidatePlayhead(previous, beat);
}

void
MainWindow::ApplyEdit(const Song& before)
{
	Song edited = fSong;
	fSong = before;
	PushUndo();
	fSong = edited;
	CommitEdit();
}

void
MainWindow::MarkClean()
{
	fCleanUndo = fUndo.size();
	fCleanLost = false;
	fDirty = false;
	UpdateTitle();
}

void
MainWindow::SyncDirty()
{
	bool dirty = fCleanLost || fUndo.size() != fCleanUndo;
	if (engine_ok() && engine_dirty())
		dirty = true;
	if (dirty == fDirty)
		return;
	fDirty = dirty;
	UpdateTitle();
}

void
MainWindow::DeleteSelectedClip()
{
	std::vector<int> which = fSong.SelectedClips();
	if (which.empty())
		return;
	PushUndo();
	for (size_t i = which.size(); i > 0; i--)
		fSong.clips.erase(fSong.clips.begin() + which[i - 1]);
	fSong.selectedClip = -1;
	CommitEdit();
}

void
MainWindow::ToggleInput()
{
	if (fSong.selectedTrack < 0
		|| fSong.selectedTrack >= (int)fSong.tracks.size())
		return;
	Track& track = fSong.tracks[fSong.selectedTrack];
	track.input = !track.input;
	if (!engine_set_monitor(track.name.String(), track.input ? 1 : 0))
		track.input = !track.input;
	InvalidateSong();
}
