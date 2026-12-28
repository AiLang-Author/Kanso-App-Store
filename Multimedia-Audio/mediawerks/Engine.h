#ifndef ARDOUR_UI_ENGINE_H
#define ARDOUR_UI_ENGINE_H

#include <memory>
#include <string>
#include <vector>
#include <time.h>

// libardour. Playback uses ALSA pcm "default" (PipeWire). Dummy is the fallback.

namespace ARDOUR { class Plugin; }

void engine_prepare();
bool engine_start(const char* session_dir, const char* snapshot);
void engine_shutdown();

bool engine_ok();
const char* engine_status();
const char* engine_detail();
// "ALSA" when a sound card is running, "Dummy" otherwise.
const char* engine_backend();

void engine_roll();
// return_beat 0 or more puts the playhead back there once stopped.
void engine_stop(double return_beat = -1);
void engine_goto_zero();
void engine_goto_end();
void engine_locate_beats(double beats);
bool engine_rolling();
double engine_playhead_beats();
double engine_bpm();
// The meter at the start of the song.
bool engine_meter(int* beats_per_bar, int* beat_unit);

// One tempo and one meter at the start of the map. Returns 2 when the
// map changed, 1 when it already matched, and 0 when the write failed.
int engine_set_timeline(double bpm, int beats_per_bar, int beat_unit);
// Beat positions of one region after the current map. Source is the
// file length in beats at that same constant tempo.
bool engine_region_beats(const char* id, double* start, double* length,
	double* offset, double* source);
// Writes the auto-loop range and turns engine looping on or off.
// Turning it on starts playback at the brace when transport is stopped.
// False when the range is empty.
bool engine_set_loop(int on, double start_beat, double end_beat);
int engine_sample_rate();
// DSP load is a percent. latency_us is the reported I/O delay when the
// backend publishes one, otherwise the audio callback period. xruns is
// the session count. False when the engine is not up.
bool engine_pipeline(float* cpu, int* latency_us, int* xruns);

// Plain copies of the audio tracks and playlist regions. Filled once
// when the session is ready. Master is not an arrange lane.

struct EngineTrack {
	// Stays the same when undo makes the track anew.
	int		key;
	char	name[256];
	int		channels;
	int		midi;
	// 1 for a strip with no playlist: audio bus, MIDI bus, foldback, or VCA.
	int		bus;
	// The first four plugin inserts already on the route. Empty slots
	// stay empty. knob is normalized 0..1. insert_on is the processor.
	char	insert[4][64];
	float	knob[4][3];
	int		insert_on[4];
	// First two aux sends, by target route name. Empty means Off.
	char	send[2][256];
	// The playlist it uses. Empty for a bus.
	char	playlist[32];
	char	playlist_name[256];
};

struct EngineRegion {
	int		track;
	char	name[256];
	int		channels;
	double	start_beats;
	double	length_beats;
	double	offset_beats;
	double	source_beats;
	char	path[2][512];
	char	id[32];
	int		muted;
	// scale is linear region gain. Negative means inverted polarity.
	float	scale;
	int		fade_in;
	int		fade_out;
};

// Reads the session again, so the counts and items below are current.
void engine_refresh();
int engine_track_count();
bool engine_track(int index, EngineTrack* out);

// Live strip. fader is the Studio One position (0.75 is 0 dB). pan is
// -1..1. mute and solo are the route's own buttons, not solo-mute.
// rec is the record-enable control. input is the monitor button.
struct EngineStrip {
	char	name[256];
	float	fader;
	float	pan;
	int		mute;
	int		solo;
	int		rec;
	int		input;
};

bool engine_strip(int index, EngineStrip* out);
bool engine_master(EngineStrip* out);
// Inserts already on the master bus. False when the session has no master.
bool engine_master_chain(EngineTrack* out);

// Gain and pan return the position the engine kept. Mute and solo return
// false when the route will not take the change, so the button can stay put.
// A change marks the session dirty. Save writes the live copy, not the
// original test session.
float engine_set_gain(const char* name, float position);
float engine_set_pan(const char* name, float pan);
bool engine_set_mute(const char* name, int on);
bool engine_set_solo(const char* name, int on);
// on selects MonitorInput. Off selects MonitorDisk. This does not open
// a capture device and does not change the ALSA input.
bool engine_set_monitor(const char* name, int on);
// Writes rec_enable_control. A bus or the master has none, and the
// call returns false so the button can stay put. Arming a track with
// no input connects system:capture when that port exists, otherwise
// another route's output. The ALSA input device stays closed: the
// default capture device does not finish configuring.
bool engine_set_rec(const char* name, int on);
// Session record plus roll. Stop ends the take and the next
// engine_record_finished() reloads the new region.
// lead 1 clicks one bar first. lead 2 plays the preroll up to beat and
// keeps only what comes after it.
bool engine_begin_record(int lead = 0, double beat = 0);
// Stops and throws the take away.
void engine_forget_capture();
bool engine_recording();
int engine_record_finished();
// Send slot 0 or 1 to another route. An empty dest or "Off" removes
// that slot. This does not create a bus. False when the route refuses.
bool engine_set_send(const char* name, int slot, const char* dest);
// The track whose sound the side input of a plug-in hears, after its fader.
// source is empty when it hears none. False when the plug-in has no such input.
bool engine_side_input(const char* track, const char* insert, char* source,
	int cap);
// An empty source takes the connection away. False when it is refused: while
// recording, or when the sound would go round in a circle.
bool engine_set_side_input(const char* track, const char* insert,
	const char* source);
// For a thread that is not the engine's: call it before anything that may
// change the engine, such as a plug-in's own window.
void	engine_thread_ready();
// A fatal engine error used to park the calling thread. The handler
// runs instead, then the process exits so the window does not stay up.
typedef void (*EngineCrashFn)(const char* text);
void engine_set_crash_handler(EngineCrashFn fn);
bool engine_save();
bool engine_dirty();
// Writes the unsaved session next to the saved one. A save or a normal close
// removes it, so one that is there at the next open is from a crash.
void engine_backup();
// True when there is one. Times are of the backup and of the last save.
bool engine_backup_found(const char* dir, const char* snap, time_t* backup,
	time_t* saved);
// For the next session that is opened. Without this the backup is used.
// Not using it deletes it.
void engine_backup_use(bool use);
// Why the last save, snapshot, copy, rename, open or new session failed,
// in words for the person.
const char* engine_session_problem();
// True once after a failed open or new session closed the one that was
// open and read it from disk again. The window must load it again too.
bool engine_session_reopened();

// Directory and snapshot name of the session that is open.
bool engine_session_info(char* dir, int dirSize, char* snap, int snapSize);
// Folder mixdowns are written to. Empty when no session is open.
std::string engine_mixdown_folder();
// Audio files the session uses, by full path, once each. A stereo sound
// Ardour keeps as name%L and name%R is listed by its left half, and
// engine_import_read() takes that as the whole sound.
void engine_media_files(std::vector<std::string>* out);
// Writes name.ardour next to the current snapshot. switch_to 0 keeps
// the current name. switch_to 1 makes that name the current snapshot.
// False when the name is illegal or the write fails.
bool engine_save_snapshot(const char* name, int switch_to);
bool engine_has_snapshot(const char* name);
// Copies this session into parent/name. switch_to 0 stays here.
// switch_to 1 keeps working in the copy. Refuses the original test
// session and a folder that already exists.
bool engine_save_copy(const char* parent, const char* name, int switch_to,
	int copy_media, int copy_external, int include_media);
// Renames the session directory. Refuses home/live, because the next
// launch opens that folder, and refuses the original test session.
bool engine_rename_session(const char* name);
// Closes the current session and opens dir/snap on the running engine.
// The sound card stays up. Refuses the original test session.
bool engine_open_session(const char* dir, const char* snap);
// Creates parent/name and opens it. Does not clear the original test
// session. Refuses a folder that already exists.
bool engine_new_session(const char* parent, const char* name);

// Audio inputs of one route. other is the live connection, or the
// remembered hardware connection when nothing is patched right now.
struct EngineInput {
	char	port[48];
	char	other[160];
};

int engine_inputs(const char* name, EngineInput* out, int max);

// One end a port can connect to. id is empty for Off, otherwise the
// full port name. current is the live connection, not a saved one.
struct EngineEnd {
	char	id[160];
	char	label[96];
	int		current;
};

// Sources for one input. The first row is Off. For audio the outputs of
// other routes follow, then the microphone or line input. For a MIDI track
// they are the keyboards.
int engine_input_choices(const char* name, int channel, EngineEnd* out, int max);
// other_port empty, or "Off", drops the live connections on that input.
bool engine_set_input(const char* name, int channel, const char* other_port);

// Where a track or bus can go. The first row is Off, with an empty id. Then
// Master, the buses (for tracks) and the outputs of the sound card. A MIDI
// track without an instrument gets the MIDI outputs.
int engine_output_choices(const char* name, EngineEnd* out, int max);
bool engine_set_output(const char* name, const char* id);
// 0 is every channel, else 1 to 16. -1 when it is not a MIDI track. In: only
// this channel is recorded and heard. Out: everything is sent on it.
int engine_midi_channel(const char* name, bool out);
bool engine_set_midi_channel(const char* name, bool out, int channel);

struct EngineDevice {
	std::string	id;
	std::string	name;
	bool		input;
	bool		output;
};

std::vector<EngineDevice> engine_audio_devices();
// Opens the devices that are in the options now. The song stays open.
bool engine_audio_restart();
// True once after the device went away.
bool engine_audio_lost();
// Why a chosen device is not in use, for the person. Says it once.
std::string engine_audio_problem();
void engine_output_label(const char* name, char* dest, int size);

// 0..1 on the same scale as the fader. 0 when the route is silent.
float engine_meter(const char* name);

// Mute and solo land on the process thread, which marks the session
// dirty. A read-only mount cannot be saved, so drop that flag there.
// A writable session keeps it until Save.
void engine_keep_clean();

// One effect the strip wants on a route. uid and path are what the
// scanner stored. An empty uid is normal for LV2: the URI is the path.
struct EnginePlug {
	char	name[64];
	char	path[512];
	char	uid[40];
	int		format;
};

// Put these plugs, in order, on the named route, before the fader.
// An empty list clears them. Each one is an Ardour plugin insert, so
// Save writes it. A plug Ardour cannot instantiate is left off and logged.
// back is for undo and redo: a plug-in that was taken off the track returns
// with the settings it had. Otherwise it starts fresh.
void engine_set_inserts(const char* track, const EnginePlug* plugs, int count,
	bool back = false);
// name is the insert that was actually added. enabled 0 deactivates that
// processor. A name the engine skipped does not move the next insert.
bool engine_set_insert_enabled(const char* track, const char* name, int enabled);
// index is the nth input control, normalized 0..1. False when that
// insert is not on the route.
bool engine_set_insert_param(const char* track, const char* name, int index,
	float norm);
// The processor already on this route. Empty when that insert is not
// loaded. Opening its editor does not remove it from the route.
std::shared_ptr<ARDOUR::Plugin> engine_insert_plugin(const char* track,
	const char* name);
// Writes the first normalized input controls. 0 when the insert is absent.
int engine_insert_params(const char* track, const char* name, float* out, int max);
// Every setting of an insert, for its window. id is the engine's own number.
struct EngineKnob {
	uint32_t	id;
	std::string	label;
	std::string	text;		// the value with its unit
	float		norm;		// 0..1
	float		normal;		// the default, 0..1
	bool		toggle;
};
// False when the insert is not on the route.
bool engine_insert_knobs(const char* track, const char* name,
	std::vector<EngineKnob>& out);
// Brings norm and text of these entries of that list up to date.
bool engine_refresh_knobs(const char* track, const char* name,
	std::vector<EngineKnob>& knobs, const std::vector<int>& which);
bool engine_set_knob(const char* track, const char* name, uint32_t id,
	float norm);
int engine_region_count();
bool engine_region(int index, EngineRegion* out);

// The arrange is the picture. This writes it onto the playlists: move,
// trim, split, mute, delete, region gain, fades, and a drag onto another
// audio track. A clip with an empty region id is left alone. This does not save.
class Song;
// True when MIDI clips changed: their notes moved too, so read it all again.
bool engine_sync_arrangement(Song& song);

// One region just placed on a playlist. path is the copied source.
struct EnginePlacement {
	char	id[32];
	char	name[256];
	double	length_beats;
	double	source_beats;
	char	path[2][512];
	int		channels;
};

// An import takes two steps, so a window need not wait for a long file. Read
// copies the file into the session and may run on any thread. Place puts the
// result as a clip on an audio track, on the window's thread, and frees it. Read returns NULL
// on failure or after a cancel. One read runs at a time.
struct EngineImport;
EngineImport* engine_import_read(const char* path);
void engine_import_paths(const EngineImport* read, std::string* a,
	std::string* b);
bool engine_import_place(EngineImport* read, const char* track, double beat,
	EnginePlacement* out);
// A MIDI file has a clip for each of its tracks. The first goes on track when
// that is a MIDI track, the others on new ones with a synth. Returns how many
// were placed, and the name of the first track. Frees read.
bool engine_import_is_midi(const char* path);
bool engine_import_tempo(const EngineImport* read, double* bpm, int* beats,
	int* unit);
int engine_import_place_midi(EngineImport* read, const char* track, double beat,
	std::string* first);
// Progress of the read, or of engine_export(), 0..1. A cancel stops either
// and holds until the next allow.
float engine_import_progress();
void engine_import_cancel();
void engine_import_allow();
bool engine_import_cancelled();
// Joins regions of one audio track into a compound region. They leave the
// playlist. engine_uncombine_region() brings them back.
bool engine_combine_regions(const std::vector<std::string>& ids,
	EnginePlacement* out);

// Work that reads whole clips. engine_work_run() does the long part on a
// thread of its own and changes nothing anybody sees. engine_work_place() then
// puts the results in the arrangement, on the window's thread. Deleting the
// work instead drops what was made. Progress, cancel and allow are those of
// the import.
enum {
	kWorkReverse = 0,
	kWorkPitch,			// semitones
	kWorkStrip,			// silence off both ends
	kWorkNormalize,
	kWorkLoudness,
	kWorkBounce,		// to a new file; the clip stays. processing
	kWorkConsolidate	// ids are track names. start, end, processing
};
struct EngineWorkHeld;
struct EngineWorkItem {
	std::string		id;
	bool			ok;
	// For the person, when it is not ok.
	std::string		why;
	// The new clip. Strip sets the beats, normalize scale, loudness lufs.
	EnginePlacement	placed;
	double			start_beats;
	double			length_beats;
	double			offset_beats;
	float			scale;
	float			lufs;
	// The files of a new sound, and the waveform the thread read from them.
	std::string		path[2];
	int				peaks;
	std::shared_ptr<EngineWorkHeld>	held;

	EngineWorkItem(const std::string& id)
		: id(id), ok(false), placed(), start_beats(0), length_beats(0),
			offset_beats(0), scale(1.f), lufs(0), peaks(-1) {}
};
struct EngineWork {
	int				kind;
	float			semitones;
	// 1 goes through the effects and the fader of the track.
	int				processing;
	double			start;
	double			end;
	std::vector<EngineWorkItem>	items;

	EngineWork(int kind)
		: kind(kind), semitones(0), processing(0), start(0), end(0) {}
};
// False when nothing came of it, or after a cancel.
bool engine_work_run(EngineWork* work);
// How many of the items are in place. The others say why not.
int engine_work_place(EngineWork* work);
// Write the region's audio into the session export folder. A region that
// already is its whole source is reported and not written again.
bool engine_export_region(const char* id, const char* target);
// Split a compound audio region back into the pieces it was made from.
bool engine_uncombine_region(const char* id);
// Shift later regions on that audio track. Markers and the tempo map stay.
bool engine_insert_time(const char* track, double beat, double length);
// Cut a span and close the gap on that audio track.
bool engine_remove_time(const char* track, double beat, double length);
// The playlists of a track: one arrangement of clips each. New makes an empty
// one, or a copy of the current one, and uses it. All are refused while
// recording. Read the arrangement again after a change.
struct EnginePlaylist {
	std::string	id;
	std::string	name;
	bool		current;
};
std::vector<EnginePlaylist> engine_playlists(const char* track);
bool engine_new_playlist(const char* track, int copy);
bool engine_use_playlist(const char* track, const char* id);
// False when another playlist has that name.
bool engine_rename_playlist(const char* track, const char* name);
// Set the session tempo so this span is one bar. The meter stays.
bool engine_tempo_from_bar(double start_beat, double end_beat);
// op 0 lock, 1 opaque, 2 sync at beat, 3 clear sync, 4 raise, 5 lower,
// 6 top, 7 bottom, 8 move to the original position, 9 reset the envelope.
// 1 or 0 for what engine_region_op() turns on and off, -1 for the rest.
int engine_region_flag(const char* id, int op);

// What the engine knows of the clips on the tracks and a Song does not:
// name, lock, opaque, sync point, layer, group, fade lengths, gain line and
// the notes. A Song carries it, so that undo can put it back. It is shared
// and never changed once made.
struct EngineHeld;
std::shared_ptr<const EngineHeld> engine_hold();
bool engine_held_same(const std::shared_ptr<const EngineHeld>& a,
	const std::shared_ptr<const EngineHeld>& b);
// Call it before the song is synced (after false), and again after.
void engine_put_back(const std::shared_ptr<const EngineHeld>& held,
	bool after);

// Markers, the tempo map, and the playlists that are not in use. Only the
// section edits change these along with the clips.
struct EngineTimeline;
std::shared_ptr<const EngineTimeline> engine_hold_timeline();
void engine_put_back_timeline(
	const std::shared_ptr<const EngineTimeline>& held);
bool engine_region_op(const char* id, int op, double beat);
// times copies follow the region. fill 1 repeats until the session end,
// and stops after 32 copies.
bool engine_repeat_region(const char* id, int times, int fill);
// Pack the track's regions so each one starts where the previous ends.
bool engine_sequence_track(const char* track);
// Split regions on that track where this beat range crosses them.
bool engine_separate_range(const char* track, double start_beat, double end_beat);
// op 0 copies the span to `to`, 1 moves it, 2 deletes it. Every playlist.
bool engine_section(double start_beat, double end_beat, double to_beat, int op);
// Locate back by the preroll and roll. The return sample is `beat`.
bool engine_play_preroll(double beat);
// Roll at start_beat and return to return_beat when that roll stops.
bool engine_roll_return(double start_beat, double return_beat);
// Solo that track and unsolo the others. roll 1 starts playback.
bool engine_solo_selection(const char* track, int roll, double start_beat,
	double end_beat);
bool engine_midi_panic();

// Adds count audio tracks, or buses when bus is set. position is
// 0 first, 1 before relative, 2 after relative, and 3 at the end.
// Inputs are not auto-connected, so a new track does not open capture.
// MIDI and an instrument are not created here.
bool engine_add_audio_route(const char* name, int channels, int count,
	int bus, int position, const char* relative);
// Removes that track, bus, or VCA. Master is refused.
bool engine_remove_route(const char* name);
// Not when the name is taken or the engine cannot use it.
bool engine_rename_route(const char* name, const char* now);
// Removes, brings back and renames tracks and playlists until they are those
// of the song. A removed track comes back with its plug-ins, sends and lines.
void engine_put_back_tracks(const Song& song);
// Puts a copy, with its clips and effects, after that track or bus.
bool engine_duplicate_route(const char* name);

// One MIDI note on a track, in timeline beats.
struct EngineNote {
	int		track;
	int		pitch;
	float	start;
	float	length;
	int		velocity;
	int		channel;
};

enum { kNoteAdd, kNoteDelete, kNoteChange };

// One change of one note. Pitch, start and channel name the note as it is,
// the new values say what it becomes. Velocity -1 keeps it, and so does
// channel -1: any note at that place.
struct NoteEdit {
	int		op;
	int		pitch;
	float	start;
	int		channel;
	int		newPitch;
	float	newStart;
	float	newLength;
	int		velocity;
};

// One automation point. kind 0 is gain as a fader position, kind 1 is
// pan (-1..1), kind 2 is plugin knob slot/param (0..1).
struct EngineAuto {
	int		track;
	int		kind;
	int		slot;
	int		param;
	float	beat;
	float	value;
};

int engine_note_count();
bool engine_note(int index, EngineNote* out);
int engine_auto_count();
bool engine_auto(int index, EngineAuto* out);

// MIDI track. instrument is a scanned plugin name, or NULL / "None".
// An unknown name is refused and the track is not created.
// The input is not auto-connected.
bool engine_add_midi_track(const char* name, int count, int position,
	const char* relative, const EnginePlug* instrument = 0);
// MIDI bus. The instrument rule matches a MIDI track. Input stays disconnected.
bool engine_add_midi_bus(const char* name, int count, int position,
	const char* relative, const EnginePlug* instrument = 0);
// VCA strip. It is not a route. A name containing %n is numbered.
bool engine_add_vca(const char* name, int count, int position,
	const char* relative);
// Foldback bus. Channels are 1 or 2. Neither side is auto-connected.
bool engine_add_foldback(const char* name, int channels, int count,
	int position, const char* relative);
// 1 when the named route is already a MIDI track. 2 when an empty audio
// track was replaced by a MIDI track of the same name and order. 0 when
// the route is missing, is a bus, or still holds audio.
int engine_ensure_midi_track(const char* name);
// All of them or none. A note goes to the clip that covers its place.
bool engine_edit_notes(const char* track, const std::vector<NoteEdit>& edits);
// These work on the clips with these ids, or on the first clip of the track.
// op 0 transpose by amount semitones, 1 quantize to beats, 2 legato,
// 3 remove overlap on the same pitch.
bool engine_edit_midi(const char* track, const std::vector<std::string>& clips,
	int op, float amount);
// A program change on channel 0. bank is 0. The beat is on the timeline.
bool engine_midi_patch(const char* track, float beat, int program);
// Reflect note start times inside the region. One command, so the swap is atomic.
bool engine_midi_transform(const char* track,
	const std::vector<std::string>& clips);
// A new MIDI source for the region, so later edits do not change the original.
bool engine_midi_unlink(const char* track,
	const std::vector<std::string>& clips);
// One channel stays on the region. Each other channel becomes its own region.
// A single channel is a no-op. This does not write the session file.
bool engine_midi_deinterlace(const char* track,
	const std::vector<std::string>& clips);
bool engine_rename_region(const char* id, const char* name);
// on 1 groups every region on the track. on 0 clears that group.
bool engine_group_regions(const char* track, int on);
// Move the region so its sync point meets the beat. No sync point uses the start.
bool engine_align_sync(const char* id, double beat);
// Fade in and out, about a quarter beat, and turn both fades on.
bool engine_set_fades(const char* id, double beats);
// Split at the first interior onsets. The count is capped.
bool engine_split_transients(const char* id);
// Replace one stereo region with a left and a right region at the same time.
bool engine_make_mono(const char* id);
// The next onset on that region's playlist. False when there is none.
bool engine_tab_transient(const char* id, double fromBeat, int direction,
	double* outBeat);
bool engine_place_transient(const char* id, double beat);
// which 0 moves the session start to the beat. which 1 moves the end.
// The session file is not written.
bool engine_session_mark(int which, double beat);
bool engine_rebuild_peaks(const char* id);

bool engine_auto_add(const char* track, int kind, float beat, float value,
	int slot = 0, int param = 0);

// mode 0 writes the mixdown to the file target. mode 2 writes one raw file
// per audio track into the folder target. Runs on a worker thread.
bool engine_export(int mode, const char* target);
// Why the last export failed, for the user. Ask from the same thread.
std::string engine_export_error();


bool engine_click_toggle();
bool engine_click_on();
bool engine_set_punch(double start_beat, double end_beat, int on);

// A location mark, in timeline order. beat is where it sits.
struct EngineMark {
	char	name[64];
	float	beat;
};

int engine_mark_count();
bool engine_mark(int index, EngineMark* out);
// Adds a mark at beat. A mark already there is left in place.
bool engine_add_mark(double beat);
// Removes marks sitting on beat. Returns how many were removed.
int engine_remove_mark(double beat);
// number is 1-based, in timeline order. Locates the transport there.
bool engine_goto_mark(int number, float* beat_out);
// direction > 0 is the next mark after from, < 0 the previous. Locates there.
bool engine_jump_mark(int direction, double from, float* beat_out);
bool engine_play_range(double start_beat, double end_beat);
// Prints the session name and sample rate through the Lua bindings.
bool engine_lua_routes();
// Writes a short tone and places it on the track. A MIDI track is refused.
bool engine_paint(const char* track, double beat, double beats,
	EnginePlacement* out);

// Gives the engine what options() says.
void engine_apply_options();
// Title, artist, album, genre, year, copyright, key and length in bars. They
// are saved with the session. bars is only stored when it is not 0; reading
// gives 0 when the session has none.
void engine_song_info(Song* song);
void engine_set_song_info(const Song& song, int bars = 0);

#endif
