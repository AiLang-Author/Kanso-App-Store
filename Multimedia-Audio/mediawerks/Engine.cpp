#include "Engine.h"
#include "Options.h"
#include "FaderScale.h"
#include "PluginHost.h"
#include "Vst3Bridge.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <list>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include <glib.h>
#include <glibmm.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <dirent.h>

#include "pbd/error.h"
#include "pbd/stateful_diff_command.h"
#include "pbd/event_loop.h"
#include "pbd/failed_constructor.h"
#include "pbd/receiver.h"

#include "ardour/ardour.h"
#include "pbd/natsort.h"
#include "ardour/audio_track.h"
#include "ardour/audio_backend.h"
#include "ardour/session_metadata.h"
#include "ardour/rc_configuration.h"
#include "ardour/audioengine.h"
#include "ardour/audioregion.h"
#include "ardour/audiosource.h"
#include "ardour/audiofilesource.h"
#include "ardour/dB.h"
#include "ardour/file_source.h"
#include "ardour/export_channel.h"
#include "ardour/export_channel_configuration.h"
#include "ardour/export_filename.h"
#include "ardour/export_format_specification.h"
#include "ardour/export_handler.h"
#include "ardour/export_status.h"
#include "ardour/export_timespan.h"
#include "ardour/filename_extensions.h"
#include "ardour/gain_control.h"
#include "ardour/import_status.h"
#include "ardour/interthread_info.h"
#include "ardour/internal_send.h"
#include "ardour/playlist_source.h"
#include "ardour/auditioner.h"
#include "ardour/io.h"
#include "ardour/location.h"
#include "ardour/audio_buffer.h"
#include "ardour/buffer_set.h"
#include "ardour/meter.h"
#include "ardour/monitor_control.h"
#include "ardour/mute_control.h"
#include "ardour/audioplaylist.h"
#include "ardour/playlist.h"
#include "ardour/plugin.h"
#include "ardour/plugin_insert.h"
#include "ardour/plugin_manager.h"
#include "ardour/port.h"
#include "ardour/processor.h"
#include "ardour/unknown_processor.h"
// Its "on" and "off" go through the translation of the engine library.
#define PACKAGE "ardour9"
#include "ardour/value_as_string.h"
#undef PACKAGE
#include "ardour/region.h"
#include "ardour/region_factory.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/session_playlists.h"
#include "ardour/session_event.h"
#include "ardour/solo_control.h"
#include "ardour/automation_control.h"
#include "ardour/automation_list.h"
#include "ardour/lufs_meter.h"
#include "ardour/luabindings.h"
#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_track.h"
#include "ardour/rc_configuration.h"
#include "ardour/session_directory.h"
#include "ardour/session_object.h"
#include "ardour/chan_count.h"
#include "ardour/midi_source.h"
#include "ardour/plugin.h"
#include "ardour/track.h"
#include "ardour/vca.h"
#include "ardour/vca_manager.h"
#include "ardour/vst_types.h"

#include "evoral/Note.h"
#include "evoral/SMF.h"
#include "evoral/PatchChange.h"
#include "lua/luastate.h"

#include <sndfile.h>
#include "rubberband/rubberband-c.h"

#include "pbd/controllable.h"
#include "pbd/id.h"
#include "pbd/xml++.h"

#include "evoral/Parameter.h"

#include "temporal/tempo.h"

#include "Paths.h"
#include "Song.h"

// libardour references these. They stay empty so no plugin editor is opened.
int vstfx_init(void*) { return 0; }
void vstfx_exit() {}
void vstfx_destroy_editor(VSTState*) {}

struct PlugLane {
	std::shared_ptr<ARDOUR::AutomationControl> control;
	ARDOUR::ParameterDescriptor desc;
};

static bool plugin_lane(const std::shared_ptr<ARDOUR::Route>& route,
	int slot, int param, PlugLane* out, bool create);

// The engine declares this and uses the filter, but never defines it.
void
ARDOUR::MidiPort::set_inbound_filter(MidiFilter filter)
{
	_inbound_midi_filter = filter;
}

namespace {

enum {
	kIdle = 0,
	kStarting = 1,
	kReady = 2,
	kDown = 3
};

EngineCrashFn gCrash = NULL;
std::atomic<int> gCrashOnce(0);

class LogReceiver : public Receiver {
protected:
	void receive(Transmitter::Channel channel, const char* text)
	{
		const char* prefix = NULL;
		switch (channel) {
			case Transmitter::Debug:
			case Transmitter::Info:
				return;
			case Transmitter::Warning:
				prefix = "engine warning: ";
				break;
			case Transmitter::Error:
				prefix = "engine error: ";
				break;
			case Transmitter::Fatal:
				prefix = "engine fatal: ";
				break;
			case Transmitter::Throw:
				prefix = "engine throw: ";
				break;
		}
		if (channel == Transmitter::Fatal) {
			// deliver() sigsuspends after this returns, which left the
			// window thread parked and the window on screen.
			fprintf(stderr, "engine fatal: %s\n", text != NULL ? text : "");
			fflush(stderr);
			if (gCrash != NULL && gCrashOnce.fetch_add(1) == 0)
				gCrash(text != NULL ? text : "");
			fflush(stderr);
			_exit(1);
		}
		if (prefix != NULL && text != NULL)
			fprintf(stderr, "%s%s\n", prefix, text);
	}
};

class UiLoop : public sigc::trackable, public PBD::EventLoop {
public:
	UiLoop()
		:
		PBD::EventLoop("ardour-ui")
	{
		fThread = g_thread_self();
	}

	bool call_slot(InvalidationRecord*, const std::function<void()>& slot)
	{
		if (g_thread_self() == fThread && slot)
			slot();
		return true;
	}

	PBD::RWLock& slot_invalidation_rwlock() { return fLock; }

private:
	GThread* fThread;
	PBD::RWLock fLock;
};

LogReceiver gLog;
UiLoop* gLoop = NULL;
ARDOUR::Session* gSession = NULL;
bool gInited = false;
bool gListening = false;
std::mutex gMu;
std::atomic<int> gPhase(kIdle);
std::string gStatus = "Engine is not connected.";
std::string gDetail = "Ardour UI prototype. The engine is not connected.";
std::string gBackend = "Dummy";
// The device went away while it ran, such as a USB card that was unplugged.
std::atomic<bool> gAudioLost(false);
std::atomic<bool> gAudioClosing(false);
std::vector<EngineTrack> gTracks;
EngineTrack gMasterChain;
std::vector<EngineRegion> gRegions;
std::vector<EngineNote> gNotes;

// The clips of MIDI tracks as the window last had them. The piano roll adds
// and lengthens regions behind the window's back, so only what differs from
// this was changed by the person, and only what is in here can be removed.
struct MidiSeen {
	double start;
	double length;
};
std::map<std::string, MidiSeen> gMidiSeen;
std::vector<EngineAuto> gAutos;
std::atomic<int> gRecording(0);
std::atomic<int> gRecorded(0);
// The engine has written the take and put its clips on the tracks.
std::atomic<int> gTakeReady(0);
PBD::ScopedConnection gTakeLink;
double gBpm = 120;
int gRate = 48000;

void reset_bound_inserts();
void revive_vst3(ARDOUR::Session* session);
void take_route_inserts(const std::shared_ptr<ARDOUR::Route>& route,
	EngineTrack* info);
void take_route_sends(const std::shared_ptr<ARDOUR::Route>& route,
	EngineTrack* info);

void
copy_text(char* dest, size_t size, const std::string& text)
{
	if (dest == NULL || size == 0)
		return;
	snprintf(dest, size, "%s", text.c_str());
}

double
beats_at_sample(ARDOUR::samplepos_t sample)
{
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return 0;
	Temporal::Beats beats = map->quarters_at_sample(sample);
	return Temporal::DoubleableBeats(beats).to_double();
}

double
samples_to_beats(double samples)
{
	if (gRate < 1 || gBpm < 1)
		return 0;
	return samples * gBpm / (60.0 * (double)gRate);
}

// A MIDI bus is constructed as DataType::AUDIO and then given MIDI ports,
// so data_type() does not mark it. The presentation flag does.
bool
arrange_route(const std::shared_ptr<ARDOUR::Route>& route, int* midi, int* bus)
{
	if (!route)
		return false;
	std::shared_ptr<ARDOUR::Track> asTrack
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	ARDOUR::PresentationInfo::Flag flags = route->presentation_info().flags();
	bool midiBus = !asTrack
		&& (flags & ARDOUR::PresentationInfo::MidiBus) != 0;
	bool foldback = !asTrack
		&& (flags & ARDOUR::PresentationInfo::FoldbackBus) != 0;
	bool audioBus = !asTrack
		&& (flags & ARDOUR::PresentationInfo::AudioBus) != 0;
	if (!asTrack && !audioBus && !midiBus && !foldback)
		return false;
	if (midi != NULL) {
		bool isMidi = midiBus
			|| (asTrack && route->data_type() != ARDOUR::DataType::AUDIO);
		*midi = isMidi ? 1 : 0;
	}
	if (bus != NULL)
		*bus = asTrack ? 0 : 1;
	return true;
}

// ---- tracks that undo can bring back ----

// A number for each track that stays the same when undo makes it anew.
std::map<std::string, int> gKeys;
int gNextKey = 1;

int
stripable_key(const std::string& id)
{
	int& key = gKeys[id];
	if (key == 0)
		key = gNextKey++;
	return key;
}

// What is needed to make a removed track again.
struct GoneTrack {
	std::unique_ptr<XMLNode>	state;
	std::string					id;
	bool						vca;
	double						gain;
	double						mute;
	bool						armed;
	bool						solo;
};
std::map<int, GoneTrack> gGone;

// A send, or a track in the hands of a VCA, that went with a removed track.
// It is made again as soon as both ends are back.
struct GoneLink {
	int		from;
	int		to;
	bool	vca;
	float	gain;
	// The plug-in of from whose side input hears to. Otherwise empty.
	std::string	side;
};
std::vector<GoneLink> gGoneLinks;

static double
beats_of(const Temporal::Beats& beats)
{
	return Temporal::DoubleableBeats(beats).to_double();
}

// Where a time inside the source of this clip is on the timeline.
static double
note_beat(const std::shared_ptr<ARDOUR::MidiRegion>& region,
	const Temporal::Beats& time)
{
	return beats_of(region->position().beats())
		+ beats_of(time) - beats_of(region->start().beats());
}

static bool
note_shows(const std::shared_ptr<ARDOUR::MidiRegion>& region,
	const Evoral::Sequence<Temporal::Beats>::NotePtr& note)
{
	double into = beats_of(note->time()) - beats_of(region->start().beats());
	return into > -0.001
		&& into < beats_of(region->length().beats()) - 0.001;
}

void
collect_arrangement(ARDOUR::Session* session, int rate)
{
	gTracks.clear();
	gRegions.clear();
	gNotes.clear();
	gAutos.clear();
	memset(&gMasterChain, 0, sizeof(gMasterChain));
	reset_bound_inserts();
	gRate = rate > 0 ? rate : 48000;
	double b0 = beats_at_sample(0);
	double b1 = beats_at_sample((ARDOUR::samplepos_t)gRate);
	gBpm = (b1 - b0) * 60.0;
	if (gBpm < 1.0 || gBpm > 999.0)
		gBpm = 120.0;

	if (session == NULL)
		return;
	paths_remember_session(session->path(), session->snap_name());
	revive_vst3(session);

	struct Ordered {
		int order;
		std::shared_ptr<ARDOUR::Route> route;
		std::shared_ptr<ARDOUR::VCA> vca;
	};
	std::vector<Ordered> ordered;
	std::shared_ptr<ARDOUR::RouteList const> list = session->get_routes();
	if (list) {
		for (auto const& route : *list) {
			if (!route)
				continue;
			if (route->is_master() || route->is_auditioner() || route->is_monitor())
				continue;
			if (!arrange_route(route, NULL, NULL))
				continue;
			Ordered item;
			item.order = (int)route->presentation_info().order();
			item.route = route;
			ordered.push_back(item);
		}
	}
	ARDOUR::VCAList vcas = session->vca_manager().vcas();
	for (auto const& vca : vcas) {
		if (!vca)
			continue;
		Ordered item;
		item.order = (int)vca->presentation_info().order();
		item.vca = vca;
		ordered.push_back(item);
	}
	std::sort(ordered.begin(), ordered.end(),
		[](const Ordered& a, const Ordered& b) { return a.order < b.order; });

	for (size_t t = 0; t < ordered.size(); t++) {
		if (ordered[t].vca && !ordered[t].route) {
			EngineTrack info;
			memset(&info, 0, sizeof(info));
			copy_text(info.name, sizeof(info.name), ordered[t].vca->name());
			info.bus = 1;
			info.channels = 0;
			info.key = stripable_key(ordered[t].vca->id().to_s());
			gTracks.push_back(info);
			continue;
		}
		std::shared_ptr<ARDOUR::Route> route = ordered[t].route;
		int midi = 0;
		int bus = 0;
		if (!arrange_route(route, &midi, &bus))
			continue;
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		EngineTrack info;
		memset(&info, 0, sizeof(info));
		copy_text(info.name, sizeof(info.name), route->name());
		info.midi = midi;
		info.bus = bus;
		info.key = stripable_key(route->id().to_s());
		int channels = (int)route->n_outputs().n_audio();
		if (channels < 1)
			channels = 1;
		if (channels > 2)
			channels = 2;
		if (info.midi)
			channels = 0;
		info.channels = channels;
		take_route_inserts(route, &info);
		take_route_sends(route, &info);
		int trackIndex = (int)gTracks.size();
		gTracks.push_back(info);

		if (!track)
			continue;
		if (track->playlist()) {
			copy_text(gTracks.back().playlist,
				sizeof(gTracks.back().playlist), track->playlist()->id().to_s());
			copy_text(gTracks.back().playlist_name,
				sizeof(gTracks.back().playlist_name),
				track->playlist()->name());
		}
		if (info.midi) {
			std::shared_ptr<ARDOUR::Playlist> playlist = track->playlist();
			std::shared_ptr<ARDOUR::RegionList> regions = playlist
				? playlist->region_list() : std::shared_ptr<ARDOUR::RegionList>();
			if (!regions)
				continue;
			for (auto const& region : *regions) {
				if (!region || region->whole_file()
					|| region->length().samples() <= 0)
					continue;
				EngineRegion out;
				memset(&out, 0, sizeof(out));
				out.track = trackIndex;
				copy_text(out.name, sizeof(out.name), region->name());
				out.start_beats = samples_to_beats(
					(double)region->position().samples());
				out.length_beats = samples_to_beats(
					(double)region->length().samples());
				if (out.length_beats < 0.01)
					out.length_beats = 0.01;
				out.channels = 0;
				out.scale = 1.f;
				out.muted = region->muted() ? 1 : 0;
				copy_text(out.id, sizeof(out.id), region->id().to_s());
				gRegions.push_back(out);
				std::shared_ptr<ARDOUR::MidiRegion> midi
					= std::dynamic_pointer_cast<ARDOUR::MidiRegion>(region);
				std::shared_ptr<ARDOUR::MidiModel> model = midi
					? midi->model() : std::shared_ptr<ARDOUR::MidiModel>();
				if (!model)
					continue;
				for (auto const& note : model->notes()) {
					// A trimmed or split clip keeps the notes it hides.
					if (!note || !note_shows(midi, note))
						continue;
					EngineNote item;
					memset(&item, 0, sizeof(item));
					item.track = trackIndex;
					item.pitch = note->note();
					item.velocity = note->velocity();
					item.channel = note->channel();
					item.start = (float)note_beat(midi, note->time());
					item.length = (float)Temporal::DoubleableBeats(
						note->length()).to_double();
					if (item.length < 0.05f)
						item.length = 0.05f;
					gNotes.push_back(item);
				}
			}
			continue;
		}
		std::shared_ptr<ARDOUR::Playlist> playlist = track->playlist();
		if (!playlist)
			continue;
		std::shared_ptr<ARDOUR::RegionList> regions = playlist->region_list();
		if (!regions)
			continue;
		bool partial = false;
		for (auto const& region : *regions) {
			if (region && !region->whole_file() && region->length().samples() > 0)
				partial = true;
		}
		for (auto const& region : *regions) {
			if (!region || region->length().samples() <= 0)
				continue;
			if (partial && region->whole_file())
				continue;
			EngineRegion out;
			memset(&out, 0, sizeof(out));
			out.track = trackIndex;
			copy_text(out.name, sizeof(out.name), region->name());
			ARDOUR::samplepos_t position = region->position().samples();
			ARDOUR::samplecnt_t length = region->length().samples();
			ARDOUR::samplepos_t offset = region->start().samples();
			out.start_beats = samples_to_beats((double)position);
			out.length_beats = samples_to_beats((double)length);
			out.offset_beats = samples_to_beats((double)offset);
			if (out.length_beats < 0.01)
				out.length_beats = 0.01;

			ARDOUR::samplecnt_t sourceLength = offset + length;
			const ARDOUR::SourceList& sources = region->sources();
			int n = (int)sources.size();
			if (n < 1)
				n = channels;
			if (n > 2)
				n = 2;
			out.channels = n > 0 ? n : 1;
			for (int c = 0; c < out.channels && c < 2; c++) {
				if ((size_t)c >= sources.size() || !sources[(size_t)c])
					continue;
				std::shared_ptr<ARDOUR::AudioSource> audio
					= std::dynamic_pointer_cast<ARDOUR::AudioSource>(sources[(size_t)c]);
				if (audio && audio->readable_length_samples() > sourceLength)
					sourceLength = audio->readable_length_samples();
				std::shared_ptr<ARDOUR::FileSource> file
					= std::dynamic_pointer_cast<ARDOUR::FileSource>(sources[(size_t)c]);
				if (file)
					copy_text(out.path[c], sizeof(out.path[c]), file->path());
			}
			out.source_beats = samples_to_beats((double)sourceLength);
			if (out.source_beats < out.offset_beats + out.length_beats)
				out.source_beats = out.offset_beats + out.length_beats;
			copy_text(out.id, sizeof(out.id), region->id().to_s());
			out.muted = region->muted() ? 1 : 0;
			out.scale = 1.f;
			std::shared_ptr<ARDOUR::AudioRegion> audio
				= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
			if (audio) {
				out.scale = audio->scale_amplitude();
				out.fade_in = audio->fade_in_active() ? 1 : 0;
				out.fade_out = audio->fade_out_active() ? 1 : 0;
			}
			gRegions.push_back(out);
			fprintf(stderr,
				"engine: region %s track %d ch %d start %.2f len %.2f off %.2f src %.2f scale %.3f fade %d/%d\n",
				out.name, out.track, out.channels, out.start_beats,
				out.length_beats, out.offset_beats, out.source_beats,
				out.scale, out.fade_in, out.fade_out);
		}
	}
	for (size_t t = 0; t < ordered.size(); t++) {
		std::shared_ptr<ARDOUR::Route> route = ordered[t].route;
		int trackIndex = -1;
		for (size_t i = 0; i < gTracks.size(); i++) {
			if (route && route->name() == gTracks[i].name)
				trackIndex = (int)i;
		}
		if (trackIndex < 0 || !route)
			continue;
		std::shared_ptr<ARDOUR::AutomationControl> controls[2];
		controls[0] = route->gain_control();
		controls[1] = route->pan_azimuth_control();
		for (int kind = 0; kind < 2; kind++) {
			if (!controls[kind] || !controls[kind]->alist())
				continue;
			std::shared_ptr<ARDOUR::AutomationList> list = controls[kind]->alist();
			for (ARDOUR::AutomationList::const_iterator it = list->begin();
				it != list->end(); ++it) {
				if (*it == NULL)
					continue;
				EngineAuto point;
				memset(&point, 0, sizeof(point));
				point.track = trackIndex;
				point.kind = kind;
				point.beat = (float)samples_to_beats(
					(double)(*it)->when.samples());
				if (kind == 0)
					point.value = fader_pos_from_gain((float)(*it)->value);
				else
					point.value = (float)(((*it)->value * 2.0) - 1.0);
				gAutos.push_back(point);
			}
		}
		for (int slot = 0; slot < 4; slot++) {
			for (int param = 0; param < 3; param++) {
				PlugLane plug;
				if (!plugin_lane(route, slot, param, &plug, false)
					|| !plug.control->alist())
					continue;
				std::shared_ptr<ARDOUR::AutomationList> list
					= plug.control->alist();
				bool play = plug.control->automation_state() == ARDOUR::Play;
				if (!play && (int)list->size() < 2)
					continue;
				for (ARDOUR::AutomationList::const_iterator it = list->begin();
					it != list->end(); ++it) {
					if (*it == NULL)
						continue;
					EngineAuto point;
					memset(&point, 0, sizeof(point));
					point.track = trackIndex;
					point.kind = 2;
					point.slot = slot;
					point.param = param;
					point.beat = (float)samples_to_beats(
						(double)(*it)->when.samples());
					point.value = plug.desc.to_interface((float)(*it)->value);
					if (point.value < 0.f)
						point.value = 0.f;
					if (point.value > 1.f)
						point.value = 1.f;
					gAutos.push_back(point);
				}
			}
		}
	}
	if (session != NULL) {
		std::shared_ptr<ARDOUR::Route> master = session->master_out();
		if (master) {
			copy_text(gMasterChain.name, sizeof(gMasterChain.name),
				master->name());
			gMasterChain.bus = 1;
			int channels = (int)master->n_outputs().n_audio();
			if (channels < 1)
				channels = 1;
			if (channels > 2)
				channels = 2;
			gMasterChain.channels = channels;
			take_route_inserts(master, &gMasterChain);
		}
	}
	fprintf(stderr, "engine: arrangement %d tracks %d regions bpm %.2f\n",
		(int)gTracks.size(), (int)gRegions.size(), gBpm);
}

void
ensure_pool()
{
	if (!ARDOUR::SessionEvent::has_per_thread_pool())
		ARDOUR::SessionEvent::create_per_thread_pool("ardour-ui", 512);
}

bool
directory_is_readonly(const char* path)
{
	struct statvfs st;
	if (statvfs(path, &st) != 0)
		return false;
	return (st.f_flag & ST_RDONLY) != 0;
}

void
publish_failure(const std::string& text)
{
	gStatus = text;
	gDetail = text;
	gPhase.store(kIdle);
	fprintf(stderr, "engine: failed %s\n", text.c_str());
}

void
stop_engine()
{
	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	if (engine != NULL && engine->running())
		engine->stop();
}

void
log_master(ARDOUR::Session* session)
{
	if (session == NULL) {
		fprintf(stderr, "engine: no session\n");
		return;
	}
	std::shared_ptr<ARDOUR::Route> master = session->master_out();
	if (!master) {
		fprintf(stderr, "engine: no master bus\n");
		return;
	}
	const char* sides[2] = { "in", "out" };
	std::shared_ptr<ARDOUR::IO> io[2] = { master->input(), master->output() };
	for (int side = 0; side < 2; side++) {
		if (!io[side])
			continue;
		uint32_t n = io[side]->n_ports().n_audio();
		for (uint32_t i = 0; i < n; i++) {
			std::shared_ptr<ARDOUR::Port> port = io[side]->nth(i);
			if (!port)
				continue;
			std::vector<std::string> connected;
			port->get_connections(connected);
			fprintf(stderr, "engine: master %s %s ->", sides[side],
				port->name().c_str());
			if (connected.empty())
				fprintf(stderr, " (none)");
			for (size_t c = 0; c < connected.size(); c++)
				fprintf(stderr, " %s", connected[c].c_str());
			fprintf(stderr, "\n");
		}
	}
}

// ALSA "default" is the PipeWire plugin. The socket belongs to the
// signed-in user. ARDOUR_ALSA_DEVICE skips the hw card scan. Debug 512
// forces two channels. Never hw:1,11.
// Why the chosen devices are not the ones in use. Empty when they are.
static std::string gAudioProblem;

static std::vector<std::string>
physical_ports(ARDOUR::DataType type, bool capture)
{
	std::vector<std::string> found;
	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	if (engine == NULL)
		return found;
	engine->get_ports("", type, (ARDOUR::PortFlags)(ARDOUR::IsPhysical
		| (capture ? ARDOUR::IsOutput : ARDOUR::IsInput)), found);
	// capture_10 comes after capture_2.
	std::sort(found.begin(), found.end(), [](const std::string& a,
			const std::string& b) {
		bool mainA = a.compare(0, 7, "system:") == 0;
		bool mainB = b.compare(0, 7, "system:") == 0;
		return mainA != mainB ? mainA : PBD::naturally_less(a.c_str(), b.c_str());
	});
	return found;
}

// out is "default" for the output that Kanso plays through, or a card as
// "hw:ID,0". in is empty for no input, or a card. The input is opened on the
// card itself: Kanso links programs that play, not programs that record, and
// a capture stream from "default" would wait for its link forever.
static bool
open_alsa(ARDOUR::AudioEngine* engine, float rate, const std::string& out,
	const std::string& in, float inRate, int buffer)
{
	// The engine takes the device from here, by name.
	setenv("ARDOUR_ALSA_DEVICE", out.c_str(), 1);
	setenv("ARDOUR_ALSA_DEBUG", "512", 1);
	bool one = in == out;
	if (in.empty() || one)
		unsetenv("ARDOUR_ALSA_EXT");
	else {
		// Two cards have two clocks. The engine keeps them together, and
		// with a small buffer a hiccup of either costs a second of sound.
		buffer = std::max(buffer, 1024);
		char second[160];
		snprintf(second, sizeof(second), "%s@%d/%d*3", in.c_str(),
			(int)inRate, buffer);
		setenv("ARDOUR_ALSA_EXT", second, 1);
	}
	// A new backend would pull the ports from under an open session.
	std::shared_ptr<ARDOUR::AudioBackend> backend
		= engine->current_backend_name() == "ALSA" ? engine->current_backend()
			: engine->set_backend("ALSA", "ardour-ui", "");
	if (!backend) {
		fprintf(stderr, "engine: ALSA backend was not created\n");
		return false;
	}
	const std::string none = ARDOUR::AudioBackend::get_standard_device_name(
		ARDOUR::AudioBackend::DeviceNone);
	if (backend->set_input_device_name(one ? out : none) != 0
		|| backend->set_output_device_name(out) != 0) {
		fprintf(stderr, "engine: ALSA device was rejected\n");
		return false;
	}
	// The sequencer lets other programs use the keyboards too, and finds
	// those that are plugged in later.
	std::vector<std::string> options = backend->enumerate_midi_options();
	std::string midi = none;
	for (size_t i = 0; i < options.size(); i++) {
		if (options[i].find("sequencer") != std::string::npos)
			midi = options[i];
	}
	if (access("/dev/snd/seq", R_OK | W_OK) != 0)
		midi = none;
	if (backend->set_midi_option(midi) != 0) {
		fprintf(stderr, "engine: ALSA MIDI option was rejected\n");
		backend->set_midi_option(none);
	}
	if (engine->set_sample_rate(rate) != 0) {
		fprintf(stderr, "engine: ALSA sample rate was rejected\n");
		return false;
	}
	if (engine->set_buffer_size((uint32_t)buffer) != 0)
		fprintf(stderr, "engine: ALSA kept its default buffer size\n");
	if (engine->start() != 0) {
		fprintf(stderr, "engine: ALSA did not start: %s\n",
			engine->get_last_backend_error().c_str());
		return false;
	}
	// The card may have run at another rate than asked. Everything would play
	// at the wrong pitch.
	if (fabs((double)engine->sample_rate() - (double)rate) > 1.0
		|| physical_ports(ARDOUR::DataType::AUDIO, false).empty()) {
		engine->stop();
		fprintf(stderr, "engine: ALSA %s cannot play at %.0f\n", out.c_str(),
			rate);
		return false;
	}
	fprintf(stderr, "engine: ALSA out %s in %s buffer %d, %d inputs, midi %s\n",
		out.c_str(), in.empty() ? "none" : in.c_str(),
		(int)engine->samples_per_cycle(),
		(int)physical_ports(ARDOUR::DataType::AUDIO, true).size(),
		backend->midi_option().c_str());
	return true;
}

// Opens the devices from the options, and says in gAudioProblem what had to
// be left out.
static bool
start_alsa(ARDOUR::AudioEngine* engine, float rate)
{
	char runtime[64];
	const char* env = getenv("XDG_RUNTIME_DIR");
	if (env != NULL && env[0] != '\0')
		snprintf(runtime, sizeof(runtime), "%s", env);
	else
		snprintf(runtime, sizeof(runtime), "/run/user/%u",
			(unsigned)geteuid());
	setenv("XDG_RUNTIME_DIR", runtime, 0);
	setenv("PIPEWIRE_RUNTIME_DIR", runtime, 1);

	Options chosen = options();
	const std::string system = "default";
	std::string out = chosen.audioOutput.empty() ? system : chosen.audioOutput;
	std::string in = chosen.audioInput;
	gAudioProblem.clear();
	// A second card that does not know the song's rate is converted.
	std::vector<float> rates(1, rate);
	if (!in.empty() && in != out) {
		if (rate != 48000)
			rates.push_back(48000);
		if (rate != 44100)
			rates.push_back(44100);
	}
	bool open = false;
	for (size_t i = 0; i < rates.size(); i++) {
		if (open)
			engine->stop();
		open = open_alsa(engine, rate, out, in, rates[i], chosen.bufferSize);
		if (!open || in.empty()
			|| !physical_ports(ARDOUR::DataType::AUDIO, true).empty())
			break;
	}
	if (!open && out != system) {
		gAudioProblem = "The chosen audio output could not be opened. It may "
			"be unplugged, in use by Kanso or another program, or not made "
			"for this song's sample rate. The system output is used.";
		open = open_alsa(engine, rate, system, in, rate,
			chosen.bufferSize);
	}
	if (!open) {
		// As plain as it gets.
		open = open_alsa(engine, rate, system, "", rate, 256);
	}
	if (open && !in.empty()
		&& physical_ports(ARDOUR::DataType::AUDIO, true).empty()) {
		if (!gAudioProblem.empty())
			gAudioProblem += "\n\n";
		gAudioProblem += "The chosen audio input could not be opened. It may "
			"be unplugged or in use by another program. There is no input.";
	}
	if (!gAudioProblem.empty())
		fprintf(stderr, "engine: audio problem: %s\n", gAudioProblem.c_str());
	return open;
}

bool
start_dummy(ARDOUR::AudioEngine* engine, float rate)
{
	unsetenv("ARDOUR_ALSA_DEVICE");
	unsetenv("ARDOUR_ALSA_DEBUG");
	stop_engine();
	if (!engine->set_backend("None (Dummy)", "ardour-ui", "")) {
		publish_failure("Dummy backend was not created.");
		return false;
	}
	if (engine->set_sample_rate(rate) != 0) {
		publish_failure("Cannot set the Dummy sample rate.");
		return false;
	}
	if (engine->set_buffer_size(256) != 0)
		fprintf(stderr, "engine: Dummy kept its default buffer size\n");
	if (engine->current_backend_name() != "Dummy") {
		publish_failure("Refusing backend " + engine->current_backend_name() + ".");
		return false;
	}
	if (engine->start() != 0) {
		publish_failure("Dummy engine did not start.");
		stop_engine();
		return false;
	}
	gBackend = "Dummy";
	fprintf(stderr, "engine: Dummy started\n");
	return true;
}

void
strip_slashes(char* path)
{
	if (path == NULL)
		return;
	size_t n = strlen(path);
	while (n > 1 && path[n - 1] == '/')
		path[--n] = '\0';
}

// realpath so a symlink or ".." cannot sneak into the golden tree.
// A path that does not exist yet is the resolved parent plus the leaf.
bool
resolve_path(const char* in, char* out, size_t outSize)
{
	if (in == NULL || in[0] == '\0' || out == NULL || outSize < 2)
		return false;
	char raw[PATH_MAX];
	snprintf(raw, sizeof(raw), "%s", in);
	strip_slashes(raw);
	char resolved[PATH_MAX];
	if (realpath(raw, resolved) != NULL) {
		snprintf(out, outSize, "%s", resolved);
		return true;
	}
	char parent[PATH_MAX];
	snprintf(parent, sizeof(parent), "%s", raw);
	char* slash = strrchr(parent, '/');
	if (slash == NULL || slash == parent)
		return false;
	*slash = '\0';
	const char* base = slash + 1;
	if (base[0] == '\0' || strcmp(base, ".") == 0 || strcmp(base, "..") == 0)
		return false;
	if (realpath(parent, resolved) == NULL)
		return false;
	int wrote = snprintf(out, outSize, "%s/%s", resolved, base);
	return wrote > 0 && (size_t)wrote < outSize;
}

bool
same_path(const char* a, const char* b)
{
	char left[PATH_MAX];
	char right[PATH_MAX];
	if (resolve_path(a, left, sizeof(left)) && resolve_path(b, right, sizeof(right)))
		return strcmp(left, right) == 0;
	return a != NULL && b != NULL && strcmp(a, b) == 0;
}

bool
session_word(const char* name)
{
	if (name == NULL || name[0] == '\0')
		return false;
	if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
		return false;
	if (strchr(name, '/') != NULL || strchr(name, ':') != NULL)
		return false;
	return ARDOUR::Session::session_name_is_legal(name).empty();
}

bool
child_dir(const char* parent, const char* name, char* out, size_t outSize)
{
	char base[PATH_MAX];
	if (!session_word(name) || !resolve_path(parent, base, sizeof(base)))
		return false;
	int wrote = snprintf(out, outSize, "%s/%s", base, name);
	return wrote > 0 && (size_t)wrote < outSize;
}

// The song details are one object for the whole program, and loading a
// session only sets those it has. Without this a new session would get the
// artist of the last one.
void
ready_for_session()
{
	ARDOUR::SessionMetadata* info = ARDOUR::SessionMetadata::Metadata();
	info->set_title("");
	info->set_artist("");
	info->set_album("");
	info->set_genre("");
	info->set_copyright("");
	info->set_year(0);
	engine_apply_options();
}

// The engine wires new things to the first card by name, and the card of the
// input ("extern") sorts before the chosen output ("system").
void
use_main_output(const std::shared_ptr<ARDOUR::IO>& io)
{
	if (!io)
		return;
	const std::string second = "extern:playback_";
	for (uint32_t i = 0; i < io->n_ports().n_audio(); i++) {
		std::shared_ptr<ARDOUR::Port> port = io->nth(i);
		std::vector<std::string> others;
		if (!port)
			continue;
		port->get_connections(others);
		for (size_t k = 0; k < others.size(); k++) {
			if (others[k].compare(0, second.size(), second) != 0)
				continue;
			io->disconnect(port, others[k]);
			io->connect(port, "system:playback_"
				+ others[k].substr(second.size()));
			fprintf(stderr, "engine: %s moved to the main output\n",
				port->name().c_str());
		}
	}
}

// Nothing in the program sets the output of these two.
void
use_main_output_for_clicks(ARDOUR::Session* session)
{
	if (session == NULL)
		return;
	use_main_output(session->click_io());
	if (session->the_auditioner())
		use_main_output(session->the_auditioner()->output());
}

// A new session with a stereo master, written to disk. NULL when it cannot
// be saved.
ARDOUR::Session*
create_session(ARDOUR::AudioEngine& engine, const std::string& folder,
	const std::string& name)
{
	ready_for_session();
	ARDOUR::BusProfile profile;
	profile.master_out_channels = 2;
	std::unique_ptr<ARDOUR::Session> session(new ARDOUR::Session(engine,
		folder, name, &profile, "", false, 0));
	if (session->master_out())
		use_main_output(session->master_out()->output());
	int rc = session->save_state(name);
	if (rc != 0) {
		fprintf(stderr, "engine: new failed save %d\n", rc);
		return NULL;
	}
	fprintf(stderr, "engine: new %s\n", session->path().c_str());
	return session.release();
}

} // namespace

void
engine_set_crash_handler(EngineCrashFn fn)
{
	gCrash = fn;
}

static bool gBackupUse = true;
static bool gBackupUsed = false;

// Ardour asks this while it opens a session that has a backup.
static int
backup_answer()
{
	gBackupUsed = gBackupUse;
	gBackupUse = true;
	fprintf(stderr, "engine: backup %s\n", gBackupUsed ? "used" : "dropped");
	return gBackupUsed ? 1 : 0;
}

// Ardour calls a session it just opened clean. After a backup it is not: the
// work is in no saved file yet, and closing deletes the backup.
static void
note_backup(ARDOUR::Session* session)
{
	if (gBackupUsed && session != NULL)
		session->set_dirty();
	gBackupUsed = false;
}

void
engine_backup_use(bool use)
{
	gBackupUse = use;
}

bool
engine_backup_found(const char* dir, const char* snap, time_t* backup,
	time_t* saved)
{
	std::string file = Glib::build_filename(dir, ARDOUR::legalize_for_path(
		std::string(snap) + ARDOUR::pending_suffix));
	struct stat info;
	if (stat(file.c_str(), &info) != 0 || !S_ISREG(info.st_mode))
		return false;
	*backup = info.st_mtime;
	file = Glib::build_filename(dir,
		std::string(snap) + ARDOUR::statefile_suffix);
	*saved = stat(file.c_str(), &info) == 0 ? info.st_mtime : 0;
	return true;
}

void
engine_prepare()
{
	static PBD::ScopedConnection asked;
	ARDOUR::Session::AskAboutPendingState.connect_same_thread(asked,
		backup_answer);
	const Paths& p = paths();
	std::string user = ":" + paths_user_plugins();
	setenv("XDG_CONFIG_HOME", p.settings.c_str(), 1);
	setenv("XDG_CACHE_HOME", p.cache.c_str(), 1);
	setenv("XDG_DATA_HOME", p.data.c_str(), 1);
	setenv("TMPDIR", p.temp.c_str(), 1);
	setenv("ARDOUR_DLL_PATH", p.engineLib.c_str(), 1);
	setenv("ARDOUR_DATA_PATH", p.engineShare.c_str(), 1);
	setenv("ARDOUR_CONFIG_PATH", p.engineEtc.c_str(), 1);
	setenv("VAMP_PATH", (p.engineLib + "/vamp").c_str(), 1);
	setenv("LV2_PATH", (p.lv2Core + ":" + paths_system_plugins("LV2")
		+ user).c_str(), 1);
	setenv("LADSPA_PATH", (paths_system_plugins("LADSPA") + user).c_str(), 1);
	setenv("LXVST_PATH", (paths_system_plugins("VST") + user).c_str(), 1);
	unsetenv("ARDOUR_ALSA_DEVICE");
	unsetenv("ARDOUR_ALSA_DEBUG");
	paths_create();
}

bool
engine_start(const char* session_dir, const char* snapshot)
{
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() == kReady)
		return true;

	engine_prepare();
	gPhase.store(kStarting);
	gStatus = "Starting audio engine.";
	fprintf(stderr, "engine: starting\n");

	if (session_dir == NULL || snapshot == NULL || session_dir[0] == '\0') {
		publish_failure("Engine needs a session directory.");
		return false;
	}

	if (!gListening) {
		gLog.listen_to(PBD::warning);
		gLog.listen_to(PBD::error);
		gLog.listen_to(PBD::fatal);
		gListening = true;
	}

	try {
		if (!gInited) {
			if (!ARDOUR::init(false, paths().engineLocale.c_str(), false)) {
				publish_failure("ARDOUR::init failed.");
				return false;
			}
			gInited = true;
			gLoop = new UiLoop();
			PBD::EventLoop::set_event_loop_for_thread(gLoop);
		}
		ensure_pool();

		ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::create();
		if (engine == NULL) {
			publish_failure("AudioEngine::create failed.");
			return false;
		}

		std::string xml = Glib::build_filename(session_dir,
			std::string(snapshot) + ARDOUR::statefile_suffix);
		bool fresh = !Glib::file_test(session_dir, Glib::FILE_TEST_EXISTS);
		float rate = fresh ? 48000 : 0;
		ARDOUR::SampleFormat format;
		std::string version;
		if (!fresh && (ARDOUR::Session::get_info_from_path(xml, rate, format,
				version) != 0 || rate < 1.f)) {
			publish_failure("Cannot read the session sample rate.");
			return false;
		}
		gBackend = "Dummy";
		if (start_alsa(engine, rate))
			gBackend = "ALSA";
		else if (!start_dummy(engine, rate))
			return false;

		ARDOUR::Session* session = fresh
			? create_session(*engine, session_dir, snapshot)
			: (ready_for_session(),
				new ARDOUR::Session(*engine, session_dir, snapshot));
		if (session == NULL) {
			stop_engine();
			publish_failure("Cannot create the session.");
			return false;
		}
		engine->set_session(session);
		gSession = session;
		static PBD::ScopedConnection halted;
		engine->Halted.connect_same_thread(halted, [](const char* why) {
			fprintf(stderr, "engine: audio halted %s\n", why != NULL ? why : "");
			if (!gAudioClosing.load())
				gAudioLost.store(true);
		});
		fprintf(stderr, "engine: session writable %d mount %d\n",
			session->writable() ? 1 : 0,
			directory_is_readonly(session_dir) ? 1 : 0);

		std::string routes;
		int count = 0;
		std::shared_ptr<ARDOUR::RouteList const> list = session->get_routes();
		if (list) {
			for (auto const& route : *list) {
				if (!route)
					continue;
				if (count > 0)
					routes += ", ";
				routes += route->name();
				count++;
			}
		}

		char line[640];
		if (gBackend == "ALSA") {
			snprintf(line, sizeof(line),
				"Connected to libardour.\n"
				"Backend: ALSA\n"
				"Session: %s (%s)\n"
				"Folder: %s\n"
				"Sample rate: %.0f\n"
				"Routes: %s\n"
				"Tracks sum through Master to system playback.",
				snapshot, session->writable() ? "writable" : "read-only",
				session_dir, rate, routes.c_str());
		} else {
			snprintf(line, sizeof(line),
				"Connected to libardour.\n"
				"Backend: None (Dummy)\n"
				"Session: %s (%s)\n"
				"Folder: %s\n"
				"Sample rate: %.0f\n"
				"Routes: %s\n"
				"The sound card is not opened.",
				snapshot, session->writable() ? "writable" : "read-only",
				session_dir, rate, routes.c_str());
		}
		gDetail = line;
		snprintf(line, sizeof(line),
			"%s ready, %s, %.0f Hz, %d routes, playhead %lld",
			gBackend.c_str(), snapshot, rate, count,
			(long long)session->transport_sample());
		gStatus = line;
		note_backup(session);
		use_main_output_for_clicks(session);
		collect_arrangement(session, (int)rate);
		log_master(session);
		gPhase.store(kReady);
		fprintf(stderr, "engine: ready %s\n", gStatus.c_str());
		fprintf(stderr, "engine: routes %s\n", routes.c_str());
		return true;
	} catch (failed_constructor& err) {
		stop_engine();
		publish_failure(std::string("failed_constructor: ") + err.what());
	} catch (ARDOUR::SessionException& err) {
		stop_engine();
		publish_failure(std::string("Session: ") + err.what());
	} catch (std::exception& err) {
		stop_engine();
		publish_failure(std::string("exception: ") + err.what());
	} catch (...) {
		stop_engine();
		publish_failure("Unknown exception while starting the engine.");
	}
	return false;
}

void engine_import_wait();

void
engine_shutdown()
{
	// An import on another thread is using the session about to go.
	engine_import_cancel();
	engine_import_wait();
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() == kIdle && !gInited)
		return;
	gPhase.store(kDown);
	// PluginInsert is a SessionHandleRef. Our extra shared_ptr has to
	// go before delete, or Destroyed logs that it outlived the session.
	reset_bound_inserts();
	if (gSession != NULL) {
		delete gSession;
		gSession = NULL;
	}
	stop_engine();
	if (gInited) {
		ARDOUR::cleanup();
		gInited = false;
	}
	gStatus = "Engine is not connected.";
	gPhase.store(kIdle);
	fprintf(stderr, "engine: stopped\n");
}

bool
engine_ok()
{
	return gPhase.load() == kReady && gSession != NULL;
}

const char*
engine_status()
{
	return gStatus.c_str();
}

const char*
engine_detail()
{
	return gDetail.c_str();
}

const char*
engine_backend()
{
	return gBackend.c_str();
}

void
engine_roll()
{
	if (gPhase.load() != kReady)
		return;
	std::lock_guard<std::mutex> guard(gMu);
	// A mixdown moves the transport itself.
	if (gSession == NULL || gSession->transport_rolling()
		|| gSession->exporting())
		return;
	ensure_pool();
	gSession->request_transport_speed(1.0, ARDOUR::TRS_UI);
	gSession->request_roll(ARDOUR::TRS_UI);
	fprintf(stderr, "engine: roll\n");
}

static ARDOUR::samplepos_t
beat_samples(const Temporal::TempoMap::SharedPtr& map, double beats);

void
engine_stop(double return_beat)
{
	if (gPhase.load() != kReady)
		return;
	std::lock_guard<std::mutex> guard(gMu);
	if (gSession == NULL)
		return;
	ensure_pool();
	bool rolling = gSession->transport_rolling();
	bool take = gRecording.load() != 0 || gSession->get_record_enabled();
	if (!rolling && !take)
		return;
	if (rolling) {
		// A locate sent while the engine is still fading out is dropped, so
		// the way back goes with the stop.
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		if (return_beat >= 0 && map)
			gSession->set_requested_return_sample(
				beat_samples(map, return_beat));
		gSession->request_stop(false, false, ARDOUR::TRS_UI);
	}
	if (take)
		gSession->disable_record(false, true);
	if (take) {
		gRecording.store(0);
		gRecorded.store(1);
	}
	fprintf(stderr, "engine: stop\n");
}

void
engine_goto_zero()
{
	if (gPhase.load() != kReady)
		return;
	std::lock_guard<std::mutex> guard(gMu);
	if (gSession == NULL)
		return;
	ensure_pool();
	gSession->request_locate(0);
}

void
engine_locate_beats(double beats)
{
	if (gPhase.load() != kReady)
		return;
	std::lock_guard<std::mutex> guard(gMu);
	if (gSession == NULL || gSession->exporting())
		return;
	ensure_pool();
	if (beats <= 0.0) {
		gSession->request_locate(0);
		return;
	}
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map) {
		gSession->request_locate(0);
		return;
	}
	Temporal::Beats quarters = Temporal::Beats::from_double(beats);
	gSession->request_locate(map->sample_at(quarters));
}

void
engine_goto_end()
{
	if (gPhase.load() != kReady)
		return;
	std::lock_guard<std::mutex> guard(gMu);
	if (gSession == NULL)
		return;
	ensure_pool();
	gSession->goto_end();
}

bool
engine_rolling()
{
	if (gPhase.load() != kReady)
		return false;
	std::lock_guard<std::mutex> guard(gMu);
	return gSession != NULL && gSession->transport_rolling();
}

double
engine_bpm()
{
	return gBpm;
}

static void
refresh_bpm()
{
	double b0 = beats_at_sample(0);
	double b1 = beats_at_sample((ARDOUR::samplepos_t)gRate);
	gBpm = (b1 - b0) * 60.0;
	if (gBpm < 1.0 || gBpm > 999.0)
		gBpm = 120.0;
}

bool
engine_meter(int* beats_per_bar, int* beat_unit)
{
	if (!engine_ok())
		return false;
	ensure_pool();
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return false;
	Temporal::MeterPoint const& meter = map->meter_at(Temporal::timepos_t());
	*beats_per_bar = (int)meter.divisions_per_bar();
	*beat_unit = (int)meter.note_value();
	return *beats_per_bar > 0 && *beat_unit > 0;
}

int
engine_set_timeline(double bpm, int beats_per_bar, int beat_unit)
{
	if (!engine_ok())
		return 0;
	if (bpm < 20.0)
		bpm = 20.0;
	if (bpm > 320.0)
		bpm = 320.0;
	if (beats_per_bar < 1)
		beats_per_bar = 1;
	if (beats_per_bar > 12)
		beats_per_bar = 12;
	if (beat_unit != 2 && beat_unit != 4 && beat_unit != 8 && beat_unit != 16)
		beat_unit = 4;
	ensure_pool();
	Temporal::TempoMap::SharedPtr current = Temporal::TempoMap::read();
	if (current) {
		double have = current->tempo_at(Temporal::timepos_t()).note_types_per_minute();
		Temporal::MeterPoint const& meter = current->meter_at(Temporal::timepos_t());
		if (fabs(have - bpm) < 0.05
			&& (int)meter.divisions_per_bar() == beats_per_bar
			&& (int)meter.note_value() == beat_unit)
			return 1;
	}
	try {
		Temporal::TempoMap::WritableSharedPtr map = Temporal::TempoMap::write_copy();
		if (!map)
			return 0;
		Temporal::TempoMap::set(map);
		map->set_tempo(Temporal::Tempo(bpm, 4), Temporal::timepos_t());
		map->set_meter(Temporal::Meter((int8_t)beats_per_bar, (int8_t)beat_unit),
			Temporal::timepos_t());
		Temporal::TempoMap::update(map);
	} catch (const std::exception& error) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: tempo failed %s\n", error.what());
		return 0;
	} catch (...) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: tempo failed\n");
		return 0;
	}
	refresh_bpm();
	fprintf(stderr, "engine: tempo %.2f meter %d/%d\n", gBpm,
		beats_per_bar, beat_unit);
	return 2;
}

bool
engine_region_beats(const char* id, double* start, double* length,
	double* offset, double* source)
{
	if (id == NULL || id[0] == '\0' || start == NULL || length == NULL
		|| offset == NULL || source == NULL || !engine_ok())
		return false;
	ensure_pool();
	try {
		std::shared_ptr<ARDOUR::Region> region
			= ARDOUR::RegionFactory::region_by_id(PBD::ID(id));
		if (!region)
			return false;
		ARDOUR::samplepos_t position = region->position().samples();
		ARDOUR::samplecnt_t span = region->length().samples();
		ARDOUR::samplepos_t skip = region->start().samples();
		*start = beats_at_sample(position);
		*length = beats_at_sample(position + span) - *start;
		if (*length < 0.01)
			*length = 0.01;
		*offset = beats_at_sample(skip);
		ARDOUR::samplecnt_t sourceLength = skip + span;
		const ARDOUR::SourceList& sources = region->sources();
		for (size_t c = 0; c < sources.size() && c < 2; c++) {
			std::shared_ptr<ARDOUR::AudioSource> audio
				= std::dynamic_pointer_cast<ARDOUR::AudioSource>(sources[c]);
			if (audio && audio->readable_length_samples() > sourceLength)
				sourceLength = audio->readable_length_samples();
		}
		*source = beats_at_sample(sourceLength);
		if (*source < *offset + *length)
			*source = *offset + *length;
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: region beats failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: region beats failed\n");
		return false;
	}
}

bool
engine_set_loop(int on, double start_beat, double end_beat)
{
	if (!engine_ok())
		return false;
	if (end_beat <= start_beat + 0.01)
		return false;
	ensure_pool();
	ARDOUR::Session* session = NULL;
	{
		std::lock_guard<std::mutex> lock(gMu);
		if (gPhase.load() != kReady || gSession == NULL)
			return false;
		session = gSession;
	}
	if (session->locations() == NULL)
		return false;
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return false;
	try {
		ARDOUR::samplepos_t start = map->sample_at(
			Temporal::Beats::from_double(start_beat < 0 ? 0 : start_beat));
		ARDOUR::samplepos_t end = map->sample_at(
			Temporal::Beats::from_double(end_beat));
		if (end <= start)
			return false;
		ARDOUR::Location* location = session->locations()->auto_loop_location();
		if (location == NULL) {
			location = new ARDOUR::Location(*session,
				Temporal::timepos_t(start), Temporal::timepos_t(end),
				"Loop", ARDOUR::Location::IsAutoLoop);
			session->locations()->add(location);
		} else {
			location->set(Temporal::timepos_t(start), Temporal::timepos_t(end));
		}
		session->set_auto_loop_location(location);
		session->request_play_loop(on != 0, true);
		fprintf(stderr, "engine: loop %s %.2f %.2f\n",
			on ? "on" : "off", start_beat, end_beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: loop failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: loop failed\n");
		return false;
	}
}

int
engine_sample_rate()
{
	return gRate;
}

bool
engine_pipeline(float* cpu, int* latency_us, int* xruns)
{
	if (cpu != NULL)
		*cpu = 0;
	if (latency_us != NULL)
		*latency_us = 0;
	if (xruns != NULL)
		*xruns = 0;
	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	if (engine == NULL)
		return false;
	float load = engine->get_dsp_load();
	int period = engine->usecs_per_cycle();
	int io = 0;
	int runs = 0;
	{
		std::lock_guard<std::mutex> guard(gMu);
		if (gPhase.load() == kReady && gSession != NULL) {
			runs = (int)gSession->get_xrun_count();
			double rate = (double)gSession->nominal_sample_rate();
			double samples = (double)gSession->io_latency();
			if (rate > 1.0 && samples > 0.0)
				io = (int)(samples * 1000000.0 / rate + 0.5);
		}
	}
	if (period < 0)
		period = 0;
	if (cpu != NULL)
		*cpu = load;
	if (latency_us != NULL)
		*latency_us = io > 0 ? io : period;
	if (xruns != NULL)
		*xruns = runs;
	return true;
}

int
engine_track_count()
{
	if (gPhase.load() != kReady)
		return 0;
	return (int)gTracks.size();
}

namespace {

struct BoundInsert {
	std::string track;
	std::string name;
	std::shared_ptr<ARDOUR::Processor> proc;
};

std::vector<BoundInsert> gInserts;

void
reset_bound_inserts()
{
	gInserts.clear();
}

void
drop_bound_inserts(const char* track)
{
	if (track == NULL)
		return;
	for (size_t i = 0; i < gInserts.size();) {
		if (gInserts[i].track == track)
			gInserts.erase(gInserts.begin() + (long)i);
		else
			i++;
	}
}

bool
path_has(const std::string& have, const char* want)
{
	if (want == NULL || want[0] == '\0')
		return false;
	if (have == want)
		return true;
	size_t n = strlen(want);
	if (have.size() < n || have.compare(0, n, want) != 0)
		return false;
	if (have.size() == n)
		return true;
	return have[n] == '/' || want[n - 1] == '/';
}

bool
plug_matches(const ARDOUR::PluginInfo& info, const EnginePlug& want)
{
	if (want.name[0] != '\0' && info.name != want.name)
		return false;
	bool uid = want.uid[0] != '\0';
	bool path = want.path[0] != '\0';
	if (!uid && !path)
		return false;
	if (uid && info.unique_id != want.uid)
		return false;
	if (path && !path_has(info.path, want.path) && info.unique_id != want.path)
		return false;
	return true;
}

const ARDOUR::PluginInfoList*
plugs_for(int format)
{
	ARDOUR::PluginManager& mgr = ARDOUR::PluginManager::instance();
	switch (format) {
		case kFormatLadspa:
			return &mgr.ladspa_plugin_info();
		case kFormatLv2:
			return &mgr.lv2_plugin_info();
		case kFormatVst2:
			return &mgr.lxvst_plugin_info();
		case kFormatVst3:
			return &mgr.vst3_plugin_info();
		default:
			return NULL;
	}
}

std::shared_ptr<ARDOUR::PluginInfo>
find_plug(const EnginePlug& want)
{
	const ARDOUR::PluginInfoList* list = plugs_for(want.format);
	if (list != NULL) {
		for (auto const& info : *list) {
			if (info && plug_matches(*info, want))
				return info;
		}
	}
	// The manager never scans the VST3 folders. The bridge does.
	if (want.format == kFormatVst3)
		return vst3_plugin_info(want.name, want.path, want.uid);
	// Only the name is known.
	if (want.format < 0) {
		const int formats[] = {
			kFormatLv2, kFormatVst3, kFormatVst2, kFormatLadspa
		};
		for (int format : formats) {
			list = plugs_for(format);
			if (list == NULL)
				continue;
			for (auto const& info : *list) {
				if (info && info->name == want.name)
					return info;
			}
		}
	}
	return std::shared_ptr<ARDOUR::PluginInfo>();
}

std::shared_ptr<ARDOUR::PluginInfo>
instrument_named(const char* name)
{
	if (name == NULL || name[0] == '\0')
		return std::shared_ptr<ARDOUR::PluginInfo>();
	const int formats[] = {
		kFormatLv2, kFormatVst3, kFormatVst2, kFormatLadspa
	};
	for (int format : formats) {
		const ARDOUR::PluginInfoList* list = plugs_for(format);
		if (list == NULL)
			continue;
		for (auto const& info : *list) {
			if (!info || !info->is_instrument())
				continue;
			if (info->name == name)
				return info;
		}
	}
	return std::shared_ptr<ARDOUR::PluginInfo>();
}

bool
input_control(const std::shared_ptr<ARDOUR::Plugin>& plugin, int index,
	uint32_t* id, ARDOUR::ParameterDescriptor* desc)
{
	if (!plugin || index < 0)
		return false;
	int seen = 0;
	for (uint32_t n = 0; n < 128; n++) {
		bool ok = false;
		uint32_t which = plugin->nth_parameter(n, ok);
		if (!ok)
			return false;
		if (!plugin->parameter_is_input(which))
			continue;
		if (seen != index) {
			seen++;
			continue;
		}
		if (desc != NULL && plugin->get_parameter_descriptor(which, *desc) != 0)
			return false;
		if (id != NULL)
			*id = which;
		return true;
	}
	return false;
}

float
norm_of(const std::shared_ptr<ARDOUR::PluginInsert>& insert, int index)
{
	if (!insert)
		return 0.5f;
	std::shared_ptr<ARDOUR::Plugin> plugin = insert->plugin();
	uint32_t id = 0;
	ARDOUR::ParameterDescriptor desc;
	if (!input_control(plugin, index, &id, &desc))
		return 0.5f;
	std::shared_ptr<ARDOUR::AutomationControl> control
		= insert->automation_control(Evoral::Parameter(ARDOUR::PluginAutomation, 0, id));
	float real = control ? (float)control->get_value() : plugin->get_parameter(id);
	float norm = desc.to_interface(real);
	if (norm < 0.f)
		norm = 0.f;
	if (norm > 1.f)
		norm = 1.f;
	return norm;
}

bool
write_norm(const std::shared_ptr<ARDOUR::PluginInsert>& insert, int index, float norm)
{
	if (!insert)
		return false;
	if (norm < 0.f)
		norm = 0.f;
	if (norm > 1.f)
		norm = 1.f;
	std::shared_ptr<ARDOUR::Plugin> plugin = insert->plugin();
	uint32_t id = 0;
	ARDOUR::ParameterDescriptor desc;
	if (!input_control(plugin, index, &id, &desc))
		return false;
	std::shared_ptr<ARDOUR::AutomationControl> control
		= insert->automation_control(Evoral::Parameter(ARDOUR::PluginAutomation, 0, id));
	if (!control)
		return false;
	control->set_value(desc.from_interface(norm), PBD::Controllable::NoGroup);
	return true;
}

std::shared_ptr<ARDOUR::PluginInsert>
insert_named(const char* track, const char* name)
{
	if (track == NULL || name == NULL)
		return std::shared_ptr<ARDOUR::PluginInsert>();
	for (size_t i = 0; i < gInserts.size(); i++) {
		if (gInserts[i].track != track || gInserts[i].name != name)
			continue;
		return std::dynamic_pointer_cast<ARDOUR::PluginInsert>(gInserts[i].proc);
	}
	return std::shared_ptr<ARDOUR::PluginInsert>();
}

std::shared_ptr<ARDOUR::Route> route_named(ARDOUR::Session* session,
	const std::string& name);

// The settings of plug-ins that were taken off a track, for undo.
std::map<std::string, std::shared_ptr<XMLNode> > gPutAway;

bool
has_side_input(const std::shared_ptr<ARDOUR::PluginInsert>& insert)
{
	return insert && insert->sidechain_input_pins().n_audio() > 0;
}

std::shared_ptr<ARDOUR::Route>
side_source(ARDOUR::Session* session,
	const std::shared_ptr<ARDOUR::PluginInsert>& insert)
{
	std::shared_ptr<ARDOUR::IO> input
		= insert ? insert->sidechain_input() : std::shared_ptr<ARDOUR::IO>();
	if (session == NULL || !input)
		return std::shared_ptr<ARDOUR::Route>();
	std::shared_ptr<ARDOUR::RouteList const> all = session->get_routes();
	for (auto const& route : *all) {
		if (route->output() && input->connected_to(route->output()))
			return route;
	}
	return std::shared_ptr<ARDOUR::Route>();
}

bool
connect_side_input(const std::shared_ptr<ARDOUR::Route>& route,
	const std::shared_ptr<ARDOUR::PluginInsert>& insert,
	const std::shared_ptr<ARDOUR::Route>& source)
{
	if (!route || !has_side_input(insert))
		return false;
	if (!source)
		return !insert->has_sidechain() || route->remove_sidechain(insert);
	if (source == route || route->feeds(source)
		|| source->n_outputs().n_audio() == 0)
		return false;
	if (!insert->has_sidechain() && !route->add_sidechain(insert))
		return false;
	std::shared_ptr<ARDOUR::IO> input = insert->sidechain_input();
	if (!input)
		return false;
	input->disconnect();
	uint32_t from = 0;
	std::vector<std::string> outs;
	for (; from < source->output()->n_ports().n_total(); from++) {
		std::shared_ptr<ARDOUR::Port> port = source->output()->nth(from);
		if (port && port->type() == ARDOUR::DataType::AUDIO)
			outs.push_back(port->name());
	}
	// Mono is heard on both sides.
	size_t side = 0;
	for (uint32_t i = 0; i < input->n_ports().n_total(); i++) {
		std::shared_ptr<ARDOUR::Port> port = input->nth(i);
		if (!port || port->type() != ARDOUR::DataType::AUDIO)
			continue;
		if (input->connect(port, outs[std::min(side, outs.size() - 1)]) != 0)
			return false;
		side++;
	}
	return side > 0;
}

std::string
put_away_key(const std::string& track, const std::string& name)
{
	return track + "\n" + name;
}

// A plug-in for this route, not on it yet. state is what an insert like it
// saved: all its settings and their automation. NULL starts it fresh.
std::shared_ptr<ARDOUR::PluginInsert>
make_insert(ARDOUR::Session* session, const std::shared_ptr<ARDOUR::Route>& route,
	const std::shared_ptr<ARDOUR::PluginInfo>& info, const XMLNode* state)
{
	std::shared_ptr<ARDOUR::Plugin> plug = info->load(*session);
	if (!plug)
		return std::shared_ptr<ARDOUR::PluginInsert>();
	// The file fallback starts at one channel so the route is not
	// marked as a generator. The module's own buses replace that.
	if (info->creator == "VST3") {
		info->n_inputs = plug->input_streams();
		info->n_outputs = plug->output_streams();
	}
	std::shared_ptr<ARDOUR::PluginInsert> insert(
		new ARDOUR::PluginInsert(*session, *route, plug));
	std::string uid;
	if (state != NULL && state->get_property("unique-id", uid)
		&& uid == plug->unique_id()) {
		// The side input is connected afterwards. The one it had may still be
		// there, and two cannot have the same name.
		XMLNode alone(*state);
		alone.remove_nodes_and_delete("type", "sidechain");
		insert->set_state(alone, PBD::Stateful::current_state_version);
	}
	return insert;
}

// The track that the side input of a saved plug-in hears.
std::shared_ptr<ARDOUR::Route>
saved_side_source(ARDOUR::Session* session, const XMLNode& state)
{
	XMLNode* side = NULL;
	for (XMLNode* node : state.children()) {
		std::string type;
		if (node->get_property("type", type) && type == "sidechain")
			side = node;
	}
	std::string other;
	std::vector<const XMLNode*> look;
	if (side != NULL)
		look.push_back(side);
	while (!look.empty() && other.empty()) {
		const XMLNode* node = look.back();
		look.pop_back();
		if (node->name() == "Connection")
			node->get_property("other", other);
		for (const XMLNode* child : node->children())
			look.push_back(child);
	}
	size_t slash = other.rfind('/');
	return slash == std::string::npos ? std::shared_ptr<ARDOUR::Route>()
		: route_named(session, other.substr(0, slash));
}

// The engine looks for VST3s in its own folders only. One from ours comes out
// of a session file, or back with a deleted track, as an unknown processor
// that has all the settings but makes no sound. Put the plug-in there.
void
revive_vst3(ARDOUR::Session* session)
{
	bool clean = !session->dirty();
	std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
	for (auto const& route : *routes) {
		std::vector<std::shared_ptr<ARDOUR::Processor> > unknown;
		route->foreach_processor([&](std::weak_ptr<ARDOUR::Processor> weak) {
			std::shared_ptr<ARDOUR::Processor> proc = weak.lock();
			if (std::dynamic_pointer_cast<ARDOUR::UnknownProcessor>(proc))
				unknown.push_back(proc);
		});
		for (auto const& proc : unknown) {
			std::unique_ptr<XMLNode> state(&proc->get_state());
			std::string type;
			std::string uid;
			std::string name;
			std::string path;
			if (!state->get_property("type", type) || type != "vst3"
				|| !state->get_property("unique-id", uid)
				|| !state->get_property("name", name)
				|| !plugin_find_vst3(uid, &path))
				continue;
			std::shared_ptr<ARDOUR::PluginInfo> info
				= vst3_plugin_info(name.c_str(), path.c_str(), uid.c_str());
			std::shared_ptr<ARDOUR::PluginInsert> insert;
			try {
				if (info)
					insert = make_insert(session, route, info, state.get());
			} catch (...) {
			}
			bool good = insert
				&& route->replace_processor(proc, insert, NULL) == 0;
			fprintf(stderr, "engine: insert %s on %s %s\n", name.c_str(),
				route->name().c_str(), good ? "found again" : "not found again");
			std::shared_ptr<ARDOUR::Route> source
				= saved_side_source(session, *state);
			if (good && source && !connect_side_input(route, insert, source))
				fprintf(stderr, "engine: side input of %s on %s not found again\n",
					name.c_str(), route->name().c_str());
		}
	}
	// The song is still what its file says.
	if (clean && session->dirty())
		session->set_clean();
}

void
take_route_inserts(const std::shared_ptr<ARDOUR::Route>& route, EngineTrack* info)
{
	if (!route)
		return;
	int n = 0;
	std::string track = route->name();
	route->foreach_processor([&](std::weak_ptr<ARDOUR::Processor> weak) {
		if (n >= 4)
			return;
		std::shared_ptr<ARDOUR::Processor> proc = weak.lock();
		std::shared_ptr<ARDOUR::PluginInsert> insert
			= std::dynamic_pointer_cast<ARDOUR::PluginInsert>(proc);
		if (!insert)
			return;
		std::shared_ptr<ARDOUR::Plugin> plugin = insert->plugin();
		if (!plugin)
			return;
		std::string name = plugin->name();
		if (name.empty())
			return;
		if (info != NULL) {
			copy_text(info->insert[n], sizeof(info->insert[n]), name);
			info->insert_on[n] = insert->enabled() ? 1 : 0;
			for (int knob = 0; knob < 3; knob++)
				info->knob[n][knob] = norm_of(insert, knob);
			fprintf(stderr, "engine: insert %s on %s knobs %.2f %.2f %.2f %s\n",
				name.c_str(), track.c_str(),
				info->knob[n][0], info->knob[n][1], info->knob[n][2],
				info->insert_on[n] ? "on" : "bypassed");
		}
		BoundInsert bound;
		bound.track = track;
		bound.name = name;
		bound.proc = insert;
		gInserts.push_back(bound);
		n++;
	});
}

void
fill_aux_sends(const std::shared_ptr<ARDOUR::Route>& route,
	std::shared_ptr<ARDOUR::InternalSend>* out, int max)
{
	for (int i = 0; i < max; i++)
		out[i].reset();
	if (!route || max < 1)
		return;
	int n = 0;
	route->foreach_processor([&](std::weak_ptr<ARDOUR::Processor> weak) {
		if (n >= max)
			return;
		std::shared_ptr<ARDOUR::InternalSend> send
			= std::dynamic_pointer_cast<ARDOUR::InternalSend>(weak.lock());
		if (!send || send->role() != ARDOUR::Delivery::Aux)
			return;
		out[n++] = send;
	});
}

void
take_route_sends(const std::shared_ptr<ARDOUR::Route>& route, EngineTrack* info)
{
	if (!route || info == NULL)
		return;
	std::shared_ptr<ARDOUR::InternalSend> sends[2];
	fill_aux_sends(route, sends, 2);
	for (int slot = 0; slot < 2; slot++) {
		if (!sends[slot] || !sends[slot]->target_route())
			continue;
		copy_text(info->send[slot], sizeof(info->send[slot]),
			sends[slot]->target_route()->name());
		fprintf(stderr, "engine: send %s %d %s\n",
			route->name().c_str(), slot + 1, info->send[slot]);
	}
}

std::shared_ptr<ARDOUR::Route>
route_named(ARDOUR::Session* session, const std::string& name)
{
	if (session == NULL)
		return std::shared_ptr<ARDOUR::Route>();
	std::shared_ptr<ARDOUR::RouteList const> list = session->get_routes();
	if (!list)
		return std::shared_ptr<ARDOUR::Route>();
	for (auto const& route : *list) {
		if (!route)
			continue;
		if (route->is_master() || route->is_auditioner() || route->is_monitor())
			continue;
		if (route->name() == name)
			return route;
	}
	return std::shared_ptr<ARDOUR::Route>();
}

bool
route_takes_instrument(const std::shared_ptr<ARDOUR::Route>& route)
{
	if (!route)
		return false;
	ARDOUR::PresentationInfo::Flag flags = route->presentation_info().flags();
	if ((flags & ARDOUR::PresentationInfo::MidiTrack) != 0)
		return true;
	if ((flags & ARDOUR::PresentationInfo::MidiBus) != 0)
		return true;
	if (route->data_type() == ARDOUR::DataType::MIDI)
		return true;
	return route->n_inputs().n_midi() > 0;
}

std::shared_ptr<ARDOUR::Route>
route_for_control(ARDOUR::Session* session, const char* name)
{
	if (session == NULL || name == NULL || name[0] == '\0')
		return std::shared_ptr<ARDOUR::Route>();
	std::shared_ptr<ARDOUR::Route> master = session->master_out();
	if (master && master->name() == name)
		return master;
	return route_named(session, name);
}

ARDOUR::Session*
borrow_session()
{
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady || gSession == NULL)
		return NULL;
	return gSession;
}

void
port_tail(const std::string& full, char* dest, size_t size)
{
	const char* text = full.c_str();
	const char* slash = strrchr(text, '/');
	if (slash != NULL && slash[1] != '\0')
		text = slash + 1;
	copy_text(dest, size, text);
}

// "In Left" or the name of the keyboard, not the port name of the driver.
std::string
hardware_label(const std::string& port)
{
	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	std::string label = engine != NULL
		? engine->get_pretty_name_by_name(port) : std::string();
	if (!label.empty())
		return label;
	return port.compare(0, 7, "system:") == 0 ? port.substr(7) : port;
}

void
append_other(const std::string& full, std::string* into)
{
	const char* text = full.c_str();
	if (strncmp(text, "ardour-ui:", 10) == 0)
		text += 10;
	if (!into->empty())
		*into += ", ";
	*into += strncmp(text, "system:", 7) == 0
		|| strncmp(text, "extern:", 7) == 0 ? hardware_label(full) : text;
}

int
list_inputs(const std::shared_ptr<ARDOUR::Route>& route, EngineInput* out, int max)
{
	if (!route || out == NULL || max <= 0 || !route->input())
		return 0;
	std::shared_ptr<ARDOUR::PortSet const> ports = route->input()->ports();
	if (!ports)
		return 0;
	ARDOUR::DataType type = ports->num_ports(ARDOUR::DataType::AUDIO) > 0
		? ARDOUR::DataType::AUDIO : ARDOUR::DataType::MIDI;
	size_t n = ports->num_ports(type);
	int count = 0;
	for (size_t i = 0; i < n && count < max; i++) {
		std::shared_ptr<ARDOUR::Port> port = ports->port(type, i);
		if (!port)
			continue;
		port_tail(port->name(), out[count].port, sizeof(out[count].port));
		std::string others;
		std::vector<std::string> live;
		port->get_connections(live);
		if (!live.empty()) {
			for (size_t c = 0; c < live.size(); c++)
				append_other(live[c], &others);
		} else {
			XMLNode& state = port->get_state();
			const XMLNodeList& kids = state.children();
			for (XMLNodeList::const_iterator it = kids.begin(); it != kids.end(); ++it) {
				if ((*it)->name() != "ExtConnection")
					continue;
				std::string other;
				if (!(*it)->get_property("other", other) || other.empty())
					continue;
				append_other(other, &others);
			}
			delete &state;
		}
		if (others.empty())
			others = "not connected";
		copy_text(out[count].other, sizeof(out[count].other), others);
		count++;
	}
	return count;
}

std::shared_ptr<ARDOUR::Port>
audio_port(const std::shared_ptr<ARDOUR::IO>& io, int channel)
{
	if (!io || channel < 0)
		return std::shared_ptr<ARDOUR::Port>();
	std::shared_ptr<ARDOUR::PortSet> ports = io->ports();
	if (!ports)
		return std::shared_ptr<ARDOUR::Port>();
	if ((uint32_t)channel >= ports->num_ports(ARDOUR::DataType::AUDIO))
		return std::shared_ptr<ARDOUR::Port>();
	return ports->port(ARDOUR::DataType::AUDIO, (uint32_t)channel);
}

// An audio input of a route, or the one MIDI input of a MIDI track.
std::shared_ptr<ARDOUR::Port>
input_port(const std::shared_ptr<ARDOUR::Route>& route, int channel)
{
	std::shared_ptr<ARDOUR::Port> port = audio_port(route->input(), channel);
	if (port || channel != 0 || !route->input())
		return port;
	std::shared_ptr<ARDOUR::PortSet> ports = route->input()->ports();
	if (!ports || ports->num_ports(ARDOUR::DataType::MIDI) == 0)
		return port;
	return ports->port(ARDOUR::DataType::MIDI, 0);
}

// The hardware inputs of one type.
std::vector<std::string>
hardware_inputs(ARDOUR::DataType type)
{
	return physical_ports(type, true);
}

// A MIDI track that has no input yet hears every keyboard.
static void
connect_sources(const std::shared_ptr<ARDOUR::Route>& route)
{
	std::shared_ptr<ARDOUR::Port> port = input_port(route, 0);
	if (!port || port->connected())
		return;
	std::vector<std::string> sources = hardware_inputs(port->type());
	if (port->type() == ARDOUR::DataType::AUDIO) {
		// The first input left, the second right. One input goes to both.
		std::shared_ptr<ARDOUR::Port> right = audio_port(route->input(), 1);
		if (sources.empty() || (right && right->connected()))
			return;
		route->input()->connect(port, sources[0]);
		if (right)
			route->input()->connect(right, sources[sources.size() > 1 ? 1 : 0]);
		fprintf(stderr, "engine: input %s -> %s\n", sources[0].c_str(),
			route->name().c_str());
		return;
	}
	for (size_t i = 0; i < sources.size(); i++) {
		int rc = route->input()->connect(port, sources[i]);
		fprintf(stderr, "engine: keyboard %s -> %s %d\n", sources[i].c_str(),
			route->name().c_str(), rc);
	}
}

int
set_port_other(const std::shared_ptr<ARDOUR::IO>& io,
	const std::shared_ptr<ARDOUR::Port>& port, const std::string& other)
{
	if (!io || !port)
		return -1;
	std::vector<std::string> live;
	port->get_connections(live);
	bool already = false;
	for (size_t i = 0; i < live.size(); i++) {
		if (!other.empty() && live[i] == other) {
			already = true;
			continue;
		}
		if (io->disconnect(port, live[i]) != 0) {
			fprintf(stderr, "engine: disconnect %s from %s failed\n",
				port->name().c_str(), live[i].c_str());
		}
	}
	if (other.empty() || already)
		return 0;
	int rc = io->connect(port, other);
	if (rc != 0) {
		fprintf(stderr, "engine: connect %s to %s failed %d\n",
			port->name().c_str(), other.c_str(), rc);
	}
	return rc;
}

// "Main Out" for the only pair, "Main Out 3-4" when there are more.
static std::string
hardware_pair_label(const std::string& port)
{
	bool main = port.compare(0, 7, "system:") == 0;
	size_t digits = port.find_last_not_of("0123456789") + 1;
	int pair = (atoi(port.c_str() + digits) - 1) / 2;
	std::string base = port.substr(0, digits);
	size_t others = 0;
	std::vector<std::string> all
		= physical_ports(ARDOUR::DataType::AUDIO, false);
	for (size_t i = 0; i < all.size(); i++)
		others += all[i].compare(0, base.size(), base) == 0;
	std::string label = main ? "Main Out" : "Second Out";
	if (others > 2) {
		label += " " + std::to_string(pair * 2 + 1) + "-"
			+ std::to_string(pair * 2 + 2);
	}
	return label;
}

// What a route's output goes into, by the name of the port at the other end.
static std::string
destination_label(const std::string& port)
{
	if (port.compare(0, 7, "system:") == 0 || port.compare(0, 7, "extern:") == 0)
		return port.find("playback_") != std::string::npos
			&& port.find("midi") == std::string::npos
			? hardware_pair_label(port) : hardware_label(port);
	size_t colon = port.find(':');
	size_t from = colon == std::string::npos ? 0 : colon + 1;
	size_t slash = port.rfind('/');
	return port.substr(from, slash == std::string::npos || slash < from
		? std::string::npos : slash - from);
}

// The port that carries a route's sound, or its notes when it has none.
static ARDOUR::DataType
output_type(const std::shared_ptr<ARDOUR::PortSet const>& ports)
{
	return ports->num_ports(ARDOUR::DataType::AUDIO) == 0
		&& ports->num_ports(ARDOUR::DataType::MIDI) > 0
		? ARDOUR::DataType::MIDI : ARDOUR::DataType::AUDIO;
}

void
output_label_of(const std::shared_ptr<ARDOUR::Route>& route, char* dest, size_t size)
{
	copy_text(dest, size, "Off");
	if (!route || !route->output())
		return;
	std::shared_ptr<ARDOUR::PortSet const> ports = route->output()->ports();
	if (!ports)
		return;
	ARDOUR::DataType type = output_type(ports);
	std::set<std::string> found;
	for (uint32_t i = 0; i < ports->num_ports(type); i++) {
		std::shared_ptr<ARDOUR::Port> port = ports->port(type, i);
		std::vector<std::string> live;
		if (port)
			port->get_connections(live);
		for (size_t c = 0; c < live.size(); c++)
			found.insert(destination_label(live[c]));
	}
	if (found.size() == 1)
		copy_text(dest, size, *found.begin());
	else if (found.size() > 1)
		copy_text(dest, size, "Several");
}

// The channel a MIDI track listens to is its capture filter. The engine
// changes the channel of recorded notes only, so a track with a channel out
// uses the capture filter to change what is played live. The channel in is
// then kept with the track, and filtered where the notes arrive.
const char* const kMidiNode = "MediaWerksMidi";

int
midi_channel_in(const std::shared_ptr<ARDOUR::MidiTrack>& track)
{
	uint16_t mask = track->get_capture_channel_mask();
	switch (track->get_capture_channel_mode()) {
		case ARDOUR::FilterChannels:
			return mask == 0xffff || mask == 0 ? 0 : ffs(mask);
		case ARDOUR::ForceChannel: {
			XMLNode* node = track->extra_xml(kMidiNode);
			int channel = 0;
			if (node != NULL)
				node->get_property("channel-in", channel);
			return channel < 0 || channel > 16 ? 0 : channel;
		}
		default:
			return 0;
	}
}

int
midi_channel_out(const std::shared_ptr<ARDOUR::MidiTrack>& track)
{
	uint16_t mask = track->get_playback_channel_mask();
	return track->get_playback_channel_mode() != ARDOUR::ForceChannel
		|| mask == 0 ? 0 : ffs(mask);
}

// The filter at the port is not part of a saved song: called for every track
// that is read.
void
filter_midi_port(const std::shared_ptr<ARDOUR::MidiTrack>& track)
{
	if (!track->input())
		return;
	std::shared_ptr<ARDOUR::MidiPort> port = track->input()->midi(0);
	if (!port)
		return;
	int channel = track->get_capture_channel_mode() == ARDOUR::ForceChannel
		? midi_channel_in(track) : 0;
	ARDOUR::MidiPort::MidiFilter filter;
	if (channel > 0) {
		filter = [channel](ARDOUR::MidiBuffer& notes, ARDOUR::MidiBuffer&) {
			for (ARDOUR::MidiBuffer::iterator i = notes.begin();
					i != notes.end();) {
				Evoral::Event<samplepos_t> event(*i, false);
				if (event.is_channel_event() && event.channel() != channel - 1)
					i = notes.erase(i);
				else
					++i;
			}
			return true;
		};
	}
	PBD::Mutex::Lock lock(
		ARDOUR::AudioEngine::instance()->process_lock());
	port->set_inbound_filter(filter);
}

void
log_ports(const char* name, const std::shared_ptr<ARDOUR::IO>& io, const char* side)
{
	if (io == NULL)
		return;
	std::shared_ptr<ARDOUR::PortSet const> ports = io->ports();
	if (!ports)
		return;
	size_t n = ports->num_ports(ARDOUR::DataType::AUDIO);
	for (size_t i = 0; i < n; i++) {
		std::shared_ptr<ARDOUR::Port> port = ports->port(ARDOUR::DataType::AUDIO, i);
		if (!port)
			continue;
		std::vector<std::string> connected;
		port->get_connections(connected);
		fprintf(stderr, "engine: ports %s %s %u %s ->",
			name, side, (unsigned)(i + 1), port->name().c_str());
		if (connected.empty())
			fprintf(stderr, " (none)");
		for (size_t c = 0; c < connected.size(); c++)
			fprintf(stderr, " %s", connected[c].c_str());
		fprintf(stderr, "\n");
	}
}

void
fill_strip(const std::shared_ptr<ARDOUR::Route>& route, EngineStrip* out)
{
	memset(out, 0, sizeof(*out));
	out->fader = kFaderUnity;
	if (!route)
		return;
	copy_text(out->name, sizeof(out->name), route->name());
	std::shared_ptr<ARDOUR::GainControl> gain = route->gain_control();
	if (gain)
		out->fader = fader_pos_from_gain((float)gain->get_value());
	std::shared_ptr<ARDOUR::AutomationControl> pan = route->pan_azimuth_control();
	if (pan)
		out->pan = (float)((pan->get_value() * 2.0) - 1.0);
	if (route->mute_control())
		out->mute = route->mute_control()->muted_by_self() ? 1 : 0;
	if (route->solo_control())
		out->solo = route->solo_control()->self_soloed() ? 1 : 0;
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (track && track->rec_enable_control())
		out->rec = track->rec_enable_control()->get_value() >= 0.5 ? 1 : 0;
	if (route->monitoring_control()) {
		out->input = route->monitoring_control()->monitoring_choice()
			== ARDOUR::MonitorInput ? 1 : 0;
	}
	fprintf(stderr,
		"engine: strip %s fader %.2f (%+.1f dB) pan %.2f mute %d solo %d rec %d monitor %d\n",
		out->name, out->fader, fader_db(out->fader), out->pan,
		out->mute, out->solo, out->rec, out->input);
	std::shared_ptr<ARDOUR::MidiTrack> midi
		= std::dynamic_pointer_cast<ARDOUR::MidiTrack>(route);
	if (midi)
		filter_midi_port(midi);
	log_ports(out->name, route->input(), "in");
	log_ports(out->name, route->output(), "out");
	EngineInput inputs[8];
	int nIn = list_inputs(route, inputs, 8);
	for (int i = 0; i < nIn; i++) {
		fprintf(stderr, "engine: input %s %s -> %s\n",
			out->name, inputs[i].port, inputs[i].other);
	}
}

void
log_gain_step(const char* name, double coeff)
{
	float db = coeff <= 0.0000001 ? -90.f : fader_db(fader_pos_from_gain((float)coeff));
	int step = (int)lroundf(db * 2.f);
	struct Slot {
		char name[96];
		int step;
		int used;
	};
	static Slot slots[16];
	for (int i = 0; i < 16; i++) {
		if (!slots[i].used || strcmp(slots[i].name, name) != 0)
			continue;
		if (slots[i].step == step)
			return;
		slots[i].step = step;
		fprintf(stderr, "engine: gain %s %+.1f dB\n", name, db);
		return;
	}
	for (int i = 0; i < 16; i++) {
		if (slots[i].used)
			continue;
		slots[i].used = 1;
		snprintf(slots[i].name, sizeof(slots[i].name), "%s", name);
		slots[i].step = step;
		fprintf(stderr, "engine: gain %s %+.1f dB\n", name, db);
		return;
	}
}

} // namespace

// Without its instrument a track has no sound outputs for a moment. The new
// ones go where the old ones went, or to Master when there were none. Left to
// itself the engine takes Master for each track, or nothing for one that came
// back by undo.
class RouteOutputs {
public:
	RouteOutputs(const std::shared_ptr<ARDOUR::Route>& route)
		:
		fRoute(route),
		fMode(ARDOUR::Config->get_output_auto_connect())
	{
		for (uint32_t i = 0; std::shared_ptr<ARDOUR::Port> port
				= audio_port(route->output(), i); i++) {
			std::vector<std::string> to;
			port->get_connections(to);
			fTo.push_back(to);
		}
		ARDOUR::Config->set_output_auto_connect(ARDOUR::ManualConnect);
	}

	~RouteOutputs()
	{
		std::shared_ptr<ARDOUR::Route> master = fRoute->session().master_out();
		for (uint32_t i = 0; std::shared_ptr<ARDOUR::Port> port
				= audio_port(fRoute->output(), i); i++) {
			std::vector<std::string> to;
			if (!fTo.empty())
				to = fTo[i % fTo.size()];
			else if (master && master != fRoute) {
				std::shared_ptr<ARDOUR::Port> other
					= audio_port(master->input(), i % 2);
				if (other)
					to.push_back(other->name());
			}
			std::vector<std::string> now;
			port->get_connections(now);
			for (const std::string& each : to) {
				if (std::find(now.begin(), now.end(), each) == now.end()
					&& fRoute->output()->connect(port, each) != 0)
					fprintf(stderr, "engine: connect %s to %s failed\n",
						port->name().c_str(), each.c_str());
			}
		}
		ARDOUR::Config->set_output_auto_connect(fMode);
	}

private:
	std::shared_ptr<ARDOUR::Route>			fRoute;
	std::vector<std::vector<std::string> >	fTo;
	ARDOUR::AutoConnectOption				fMode;
};

void
engine_set_inserts(const char* track, const EnginePlug* plugs, int count,
	bool back)
{
	if (track == NULL || track[0] == '\0')
		return;
	if (count < 0)
		count = 0;
	if (count > 4)
		count = 4;
	if (plugs == NULL)
		count = 0;

	std::vector<EnginePlug> wanted;
	for (int i = 0; i < count; i++) {
		if (plugs[i].name[0] == '\0')
			continue;
		if (plugs[i].format == kFormatClap)
			continue;
		wanted.push_back(plugs[i]);
	}

	std::vector<std::string> current;
	for (size_t i = 0; i < gInserts.size(); i++) {
		if (gInserts[i].track == track)
			current.push_back(gInserts[i].name);
	}
	bool same = current.size() == wanted.size();
	for (size_t i = 0; same && i < wanted.size(); i++) {
		if (current[i] != wanted[i].name)
			same = false;
	}
	if (same)
		return;

	ensure_pool();
	ARDOUR::Session* session = NULL;
	std::shared_ptr<ARDOUR::Route> route;
	{
		std::lock_guard<std::mutex> guard(gMu);
		if (gPhase.load() != kReady || gSession == NULL)
			return;
		session = gSession;
		// route_named skips the master bus. Effects on Master still have
		// to land on that route, ahead of its fader.
		route = route_for_control(session, track);
	}
	if (!route) {
		if (!wanted.empty()) {
			fprintf(stderr, "engine: no route named %s, insert not heard\n",
				track);
		}
		return;
	}

	std::map<std::string, std::shared_ptr<XMLNode> > keptState;
	std::map<std::string, std::shared_ptr<ARDOUR::Route> > keptSide;
	RouteOutputs outputs(route);
	std::map<std::string, std::shared_ptr<ARDOUR::PluginInfo> > keptInfo;
	for (size_t i = 0; i < gInserts.size(); i++) {
		if (gInserts[i].track != track)
			continue;
		std::shared_ptr<ARDOUR::PluginInsert> insert
			= std::dynamic_pointer_cast<ARDOUR::PluginInsert>(gInserts[i].proc);
		if (!insert)
			continue;
		if (insert->plugin())
			keptInfo[gInserts[i].name] = insert->plugin()->get_info();
		keptState[gInserts[i].name].reset(&insert->get_state());
		keptSide[gInserts[i].name] = side_source(session, insert);
	}

	for (size_t i = 0; i < gInserts.size();) {
		if (gInserts[i].track != track) {
			i++;
			continue;
		}
		int removed = route->remove_processor(gInserts[i].proc, NULL, true);
		if (removed != 0) {
			fprintf(stderr, "engine: remove insert %s on %s failed %d\n",
				gInserts[i].name.c_str(), track, removed);
		}
		gInserts.erase(gInserts.begin() + (long)i);
	}

	Temporal::TempoMap::fetch();
	for (size_t i = 0; i < wanted.size(); i++) {
		const EnginePlug& want = wanted[i];
		std::shared_ptr<ARDOUR::PluginInfo> info = find_plug(want);
		if (!info && keptInfo.count(want.name) != 0)
			info = keptInfo[want.name];
		if (!info) {
			fprintf(stderr, "engine: insert %s on %s unknown (%s)\n",
				want.name, track, want.path[0] != '\0' ? want.path : want.uid);
			continue;
		}
		if (info->is_instrument() && !route_takes_instrument(route)) {
			fprintf(stderr, "engine: insert %s on %s refused, instrument\n",
				want.name, track);
			continue;
		}
		std::string away = put_away_key(track, want.name);
		std::shared_ptr<XMLNode> state;
		if (keptState.count(want.name) != 0)
			state = keptState[want.name];
		else if (back && gPutAway.count(away) != 0)
			state = gPutAway[away];
		std::shared_ptr<ARDOUR::PluginInsert> insert;
		try {
			insert = make_insert(session, route, info, state.get());
		} catch (std::exception& err) {
			fprintf(stderr, "engine: insert %s on %s did not load (%s)\n",
				want.name, track, err.what());
			continue;
		} catch (...) {
			insert.reset();
		}
		if (!insert) {
			fprintf(stderr, "engine: insert %s on %s did not load\n",
				want.name, track);
			continue;
		}
		int added = route->add_processor(insert, ARDOUR::PreFader, NULL, true);
		if (added != 0) {
			fprintf(stderr, "engine: insert %s on %s failed %d\n",
				want.name, track, added);
			continue;
		}
		BoundInsert bound;
		bound.track = track;
		bound.name = want.name;
		bound.proc = insert;
		gInserts.push_back(bound);
		fprintf(stderr, "engine: insert %s on %s\n", want.name, track);
		if (keptSide[want.name])
			connect_side_input(route, insert, keptSide[want.name]);
	}

	for (size_t i = 0; i < current.size(); i++) {
		bool kept = false;
		for (size_t n = 0; n < gInserts.size(); n++) {
			if (gInserts[n].track == track && gInserts[n].name == current[i])
				kept = true;
		}
		if (!kept) {
			gPutAway[put_away_key(track, current[i])] = keptState[current[i]];
			plugin_release_insert(track, current[i].c_str());
		}
	}
}

bool
engine_set_insert_enabled(const char* track, const char* name, int enabled)
{
	if (track == NULL || track[0] == '\0' || name == NULL || name[0] == '\0')
		return false;
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return false;
	bool want = enabled != 0;
	if (insert->enabled() == want)
		return true;
	insert->enable(want);
	fprintf(stderr, "engine: insert %s on %s %s\n",
		name, track, want ? "on" : "bypassed");
	return true;
}

bool
engine_set_insert_param(const char* track, const char* name, int index, float norm)
{
	if (track == NULL || name == NULL || name[0] == '\0' || index < 0)
		return false;
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return false;
	return write_norm(insert, index, norm);
}

std::shared_ptr<ARDOUR::Plugin>
engine_insert_plugin(const char* track, const char* name)
{
	if (track == NULL || track[0] == '\0' || name == NULL || name[0] == '\0')
		return std::shared_ptr<ARDOUR::Plugin>();
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady)
		return std::shared_ptr<ARDOUR::Plugin>();
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert || insert->get_count() < 1)
		return std::shared_ptr<ARDOUR::Plugin>();
	return insert->plugin(0);
}

int
engine_insert_params(const char* track, const char* name, float* out, int max)
{
	if (out == NULL || max <= 0)
		return 0;
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return 0;
	int count = max;
	if (count > 8)
		count = 8;
	int got = 0;
	for (int i = 0; i < count; i++) {
		uint32_t id = 0;
		if (!input_control(insert->plugin(), i, &id, NULL))
			break;
		out[i] = norm_of(insert, i);
		got++;
	}
	return got;
}

static std::shared_ptr<ARDOUR::AutomationControl>
knob_control(const std::shared_ptr<ARDOUR::PluginInsert>& insert, uint32_t id)
{
	return insert->automation_control(
		Evoral::Parameter(ARDOUR::PluginAutomation, 0, id));
}

static void
read_knob(const std::shared_ptr<ARDOUR::PluginInsert>& insert, EngineKnob& knob)
{
	std::shared_ptr<ARDOUR::AutomationControl> control
		= knob_control(insert, knob.id);
	if (!control)
		return;
	const ARDOUR::ParameterDescriptor& desc = control->desc();
	double real = control->get_value();
	float norm = desc.to_interface(real);
	knob.norm = norm < 0.f ? 0.f : norm > 1.f ? 1.f : norm;
	std::string text;
	if (!insert->plugin()->print_parameter(knob.id, text) || text.empty())
		text = ARDOUR::value_as_string(desc, real);
	knob.text = text;
}

bool
engine_insert_knobs(const char* track, const char* name,
	std::vector<EngineKnob>& out)
{
	out.clear();
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return false;
	std::shared_ptr<ARDOUR::Plugin> plugin = insert->plugin();
	uint32_t count = plugin->parameter_count();
	for (uint32_t n = 0; n < count; n++) {
		bool ok = false;
		uint32_t id = plugin->nth_parameter(n, ok);
		if (!ok || !plugin->parameter_is_input(id)
			|| !plugin->parameter_is_control(id))
			continue;
		std::shared_ptr<ARDOUR::AutomationControl> control
			= knob_control(insert, id);
		if (!control)
			continue;
		std::string label = plugin->describe_parameter(
			Evoral::Parameter(ARDOUR::PluginAutomation, 0, id));
		if (label == "hidden")
			continue;
		const ARDOUR::ParameterDescriptor& desc = control->desc();
		EngineKnob knob;
		knob.id = id;
		knob.label = label.empty() ? desc.label : label;
		knob.norm = 0.f;
		float normal = desc.to_interface(desc.normal);
		knob.normal = normal < 0.f ? 0.f : normal > 1.f ? 1.f : normal;
		knob.toggle = desc.toggled;
		read_knob(insert, knob);
		out.push_back(knob);
	}
	return true;
}

bool
engine_refresh_knobs(const char* track, const char* name,
	std::vector<EngineKnob>& knobs, const std::vector<int>& which)
{
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return false;
	for (int i : which) {
		if (i >= 0 && i < (int)knobs.size())
			read_knob(insert, knobs[(size_t)i]);
	}
	return true;
}

bool
engine_set_knob(const char* track, const char* name, uint32_t id, float norm)
{
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_named(track, name);
	if (!insert)
		return false;
	std::shared_ptr<ARDOUR::AutomationControl> control
		= knob_control(insert, id);
	if (!control)
		return false;
	const ARDOUR::ParameterDescriptor& desc = control->desc();
	float real = desc.from_interface(norm < 0.f ? 0.f : norm > 1.f ? 1.f : norm);
	// A list of named choices has nothing between them.
	if (desc.enumeration && desc.scale_points && !desc.scale_points->empty()) {
		float best = desc.scale_points->begin()->second;
		for (auto const& point : *desc.scale_points) {
			if (fabsf(point.second - real) < fabsf(best - real))
				best = point.second;
		}
		real = best;
	}
	control->set_value(real, PBD::Controllable::NoGroup);
	return true;
}

bool
engine_strip(int index, EngineStrip* out)
{
	if (out == NULL || gPhase.load() != kReady)
		return false;
	if (index < 0 || index >= (int)gTracks.size())
		return false;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> route = route_named(session, gTracks[(size_t)index].name);
	if (!route)
		return false;
	fill_strip(route, out);
	return true;
}

bool
engine_master(EngineStrip* out)
{
	if (out == NULL)
		return false;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> master = session->master_out();
	if (!master)
		return false;
	fill_strip(master, out);
	return true;
}

bool
engine_master_chain(EngineTrack* out)
{
	if (out == NULL || gPhase.load() != kReady)
		return false;
	if (gMasterChain.name[0] == '\0')
		return false;
	*out = gMasterChain;
	return true;
}

int
engine_inputs(const char* name, EngineInput* out, int max)
{
	if (out == NULL || max <= 0)
		return 0;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return 0;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route)
		return 0;
	return list_inputs(route, out, max);
}

int
engine_input_choices(const char* name, int channel, EngineEnd* out, int max)
{
	if (out == NULL || max <= 0 || channel < 0)
		return 0;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return 0;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route)
		return 0;
	std::shared_ptr<ARDOUR::Port> ours = input_port(route, channel);
	if (!ours)
		return 0;

	std::vector<std::string> live;
	ours->get_connections(live);
	int count = 0;
	memset(&out[0], 0, sizeof(out[0]));
	copy_text(out[0].label, sizeof(out[0].label), "Off");
	out[0].current = live.empty() ? 1 : 0;
	count = 1;

	std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
	bool midi = ours->type() == ARDOUR::DataType::MIDI;
	if (routes && !midi) {
		for (ARDOUR::RouteList::const_iterator it = routes->begin();
			it != routes->end() && count < max; ++it) {
			std::shared_ptr<ARDOUR::Route> other = *it;
			if (!other || other->name() == route->name())
				continue;
			std::shared_ptr<ARDOUR::Port> src = audio_port(other->output(), channel);
			if (!src)
				continue;
			EngineEnd& row = out[count];
			memset(&row, 0, sizeof(row));
			copy_text(row.id, sizeof(row.id), src->name());
			copy_text(row.label, sizeof(row.label), other->name());
			for (size_t c = 0; c < live.size(); c++) {
				if (live[c] == src->name())
					row.current = 1;
			}
			count++;
		}
	}

	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	if (engine != NULL && count < max) {
		std::vector<std::string> caps = hardware_inputs(ours->type());
		for (size_t i = 0; i < caps.size() && count < max; i++) {
			bool seen = false;
			for (int row = 0; row < count; row++) {
				if (caps[i] == out[row].id)
					seen = true;
			}
			if (seen)
				continue;
			EngineEnd& row = out[count];
			memset(&row, 0, sizeof(row));
			copy_text(row.id, sizeof(row.id), caps[i]);
			copy_text(row.label, sizeof(row.label), hardware_label(caps[i]));
			for (size_t c = 0; c < live.size(); c++) {
				if (live[c] == caps[i])
					row.current = 1;
			}
			count++;
		}
	}
	return count;
}

bool
engine_set_input(const char* name, int channel, const char* other_port)
{
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route)
		return false;
	std::shared_ptr<ARDOUR::Port> port = input_port(route, channel);
	if (!port)
		return false;
	std::string dest = other_port != NULL ? other_port : "";
	if (dest == "Off")
		dest.clear();
	if (!dest.empty()) {
		ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
		if (engine == NULL || !engine->get_port_by_name(dest)) {
			fprintf(stderr, "engine: input %s no port %s\n",
				route->name().c_str(), dest.c_str());
			return false;
		}
		std::shared_ptr<ARDOUR::Port> self = audio_port(route->output(), channel);
		if (self && self->name() == dest)
			return false;
	}
	int rc = set_port_other(route->input(), port, dest);
	fprintf(stderr, "engine: input %s %s -> %s\n",
		route->name().c_str(), port->name().c_str(),
		dest.empty() ? "(none)" : dest.c_str());
	log_ports(route->name().c_str(), route->input(), "in");
	return rc == 0;
}

int
engine_output_choices(const char* name, EngineEnd* out, int max)
{
	ARDOUR::Session* session = borrow_session();
	if (out == NULL || max <= 0 || session == NULL)
		return 0;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->output())
		return 0;
	std::shared_ptr<ARDOUR::PortSet const> ports = route->output()->ports();
	if (!ports)
		return 0;
	char now[96];
	output_label_of(route, now, sizeof(now));
	int count = 0;
	auto add = [&](const std::string& id, const std::string& label) {
		if (count >= max)
			return;
		EngineEnd& row = out[count++];
		memset(&row, 0, sizeof(row));
		copy_text(row.id, sizeof(row.id), id);
		copy_text(row.label, sizeof(row.label), label);
		row.current = label == now;
	};
	add("", "Off");
	if (output_type(ports) == ARDOUR::DataType::MIDI) {
		std::vector<std::string> all
			= physical_ports(ARDOUR::DataType::MIDI, false);
		for (size_t i = 0; i < all.size(); i++)
			add("port:" + all[i], hardware_label(all[i]));
		return count;
	}
	std::shared_ptr<ARDOUR::Route> master = session->master_out();
	if (master && !route->is_master())
		add("route:" + master->name(), master->name());
	// Only tracks go into a bus, so no bus can end up feeding itself.
	if (std::dynamic_pointer_cast<ARDOUR::Track>(route)) {
		std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
		for (auto const& other : *routes) {
			if (other && !std::dynamic_pointer_cast<ARDOUR::Track>(other)
				&& !other->is_singleton() && audio_port(other->input(), 0))
				add("route:" + other->name(), other->name());
		}
	}
	std::vector<std::string> all = physical_ports(ARDOUR::DataType::AUDIO, false);
	std::string last;
	for (size_t i = 0; i < all.size(); i++) {
		std::string label = hardware_pair_label(all[i]);
		if (label != last)
			add("port:" + all[i], label);
		last = label;
	}
	return count;
}

bool
engine_set_output(const char* name, const char* id)
{
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL || id == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->output())
		return false;
	std::shared_ptr<ARDOUR::PortSet> ports = route->output()->ports();
	if (!ports)
		return false;
	ARDOUR::DataType type = output_type(ports);
	uint32_t n = ports->num_ports(type);
	if (n == 0)
		return false;
	// Where the left and the right side go.
	std::string to[2];
	std::string want = id;
	if (want.compare(0, 6, "route:") == 0) {
		std::shared_ptr<ARDOUR::Route> other
			= route_for_control(session, want.c_str() + 6);
		std::shared_ptr<ARDOUR::Port> left
			= other ? audio_port(other->input(), 0) : NULL;
		if (!left || other == route || type != ARDOUR::DataType::AUDIO)
			return false;
		std::shared_ptr<ARDOUR::Port> right = audio_port(other->input(), 1);
		to[0] = left->name();
		to[1] = right ? right->name() : to[0];
	} else if (want.compare(0, 5, "port:") == 0) {
		std::vector<std::string> all = physical_ports(type, false);
		std::vector<std::string>::iterator at
			= std::find(all.begin(), all.end(), want.substr(5));
		if (at == all.end())
			return false;
		to[0] = to[1] = *at;
		if (type == ARDOUR::DataType::AUDIO && at + 1 != all.end()
			&& hardware_pair_label(at[0]) == hardware_pair_label(at[1]))
			to[1] = at[1];
	} else if (!want.empty())
		return false;

	bool ok = true;
	for (uint32_t i = 0; i < n; i++) {
		std::shared_ptr<ARDOUR::Port> port = ports->port(type, i);
		if (set_port_other(route->output(), port, to[i % 2]) != 0)
			ok = false;
		// One channel is heard on both sides.
		if (n == 1 && to[1] != to[0]
			&& route->output()->connect(port, to[1]) != 0)
			ok = false;
	}
	char label[96];
	output_label_of(route, label, sizeof(label));
	fprintf(stderr, "engine: output %s -> %s (%s)\n",
		route->name().c_str(), id, label);
	log_ports(route->name().c_str(), route->output(), "out");
	return ok;
}

static std::shared_ptr<ARDOUR::MidiTrack>
midi_track_named(const char* name)
{
	ARDOUR::Session* session = borrow_session();
	return std::dynamic_pointer_cast<ARDOUR::MidiTrack>(session == NULL
		? std::shared_ptr<ARDOUR::Route>() : route_for_control(session, name));
}

int
engine_midi_channel(const char* name, bool out)
{
	std::shared_ptr<ARDOUR::MidiTrack> track = midi_track_named(name);
	if (!track)
		return -1;
	return out ? midi_channel_out(track) : midi_channel_in(track);
}

bool
engine_set_midi_channel(const char* name, bool out, int channel)
{
	std::shared_ptr<ARDOUR::MidiTrack> track = midi_track_named(name);
	if (!track || channel < 0 || channel > 16)
		return false;
	ensure_pool();
	int in = out ? midi_channel_in(track) : channel;
	int force = out ? channel : midi_channel_out(track);
	track->extra_xml(kMidiNode, true)->set_property("channel-in", in);
	track->set_playback_channel_mode(force == 0 ? ARDOUR::AllChannels
		: ARDOUR::ForceChannel, force == 0 ? 0xffff : 1 << (force - 1));
	if (force > 0)
		track->set_capture_channel_mode(ARDOUR::ForceChannel,
			1 << (force - 1));
	else
		track->set_capture_channel_mode(in == 0 ? ARDOUR::AllChannels
			: ARDOUR::FilterChannels, in == 0 ? 0xffff : 1 << (in - 1));
	filter_midi_port(track);
	if (borrow_session() != NULL)
		borrow_session()->set_dirty();
	fprintf(stderr, "engine: midi channel %s %s %d\n", name,
		out ? "out" : "in", channel);
	return true;
}

// The sound cards, from the kernel's own list. "hw:ID,0" stays the same when
// cards are plugged in another order.
std::vector<EngineDevice>
engine_audio_devices()
{
	std::map<int, std::pair<std::string, std::string> > cards;
	std::vector<EngineDevice> found;
	char line[512];
	FILE* file = fopen("/proc/asound/cards", "r");
	if (file == NULL)
		return found;
	while (fgets(line, sizeof(line), file) != NULL) {
		int number = 0;
		char id[64];
		// " 0 [Intel          ]: HDA-Intel - HDA Intel"
		if (sscanf(line, " %d [%63[^] ]", &number, id) != 2)
			continue;
		line[strcspn(line, "\n")] = '\0';
		const char* name = strstr(line, " - ");
		cards[number] = std::make_pair(std::string(id),
			std::string(name != NULL ? name + 3 : id));
	}
	fclose(file);
	file = fopen("/proc/asound/pcm", "r");
	if (file == NULL)
		return found;
	std::map<int, int> each;
	std::vector<int> owner;
	std::vector<std::string> part;
	while (fgets(line, sizeof(line), file) != NULL) {
		int card = 0;
		int number = 0;
		char id[128];
		// "00-03: HDMI 0 : HDMI 0 : playback 1 : capture 1"
		if (sscanf(line, "%d-%d: %127[^:]", &card, &number, id) != 3
			|| cards.find(card) == cards.end())
			continue;
		EngineDevice device;
		device.id = "hw:" + cards[card].first + "," + std::to_string(number);
		device.name = cards[card].second;
		device.output = strstr(line, ": playback ") != NULL;
		device.input = strstr(line, ": capture ") != NULL;
		found.push_back(device);
		each[card]++;
		owner.push_back(card);
		part.push_back(id);
	}
	fclose(file);
	for (size_t i = 0; i < found.size(); i++) {
		if (each[owner[i]] < 2)
			continue;
		size_t end = part[i].find_last_not_of(' ');
		found[i].name += ", " + part[i].substr(0, end + 1) + " ("
			+ found[i].id.substr(found[i].id.rfind(',') + 1) + ")";
	}
	return found;
}

bool
engine_audio_restart()
{
	ARDOUR::AudioEngine* engine = ARDOUR::AudioEngine::instance();
	ARDOUR::Session* session = borrow_session();
	if (engine == NULL || session == NULL || session->exporting())
		return false;
	ensure_pool();
	Temporal::TempoMap::fetch();
	if (session->transport_rolling()) {
		session->request_stop(false, false, ARDOUR::TRS_UI);
		for (int i = 0; i < 100 && session->transport_rolling(); i++)
			Glib::usleep(10000);
	}
	gAudioLost.store(false);
	gAudioClosing = true;
	engine->stop();
	bool ok = start_alsa(engine, (float)session->nominal_sample_rate());
	gAudioClosing = false;
	fprintf(stderr, "engine: audio restarted %d\n", ok ? 1 : 0);
	return ok;
}

bool
engine_audio_lost()
{
	return gAudioLost.exchange(false);
}

std::string
engine_audio_problem()
{
	std::string problem = gAudioProblem;
	gAudioProblem.clear();
	return problem;
}

void
engine_output_label(const char* name, char* dest, int size)
{
	if (dest == NULL || size <= 0)
		return;
	dest[0] = '\0';
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route)
		return;
	output_label_of(route, dest, (size_t)size);
}

// Why the last save, copy, rename, open or new session did not work.
static std::string gProblem;

// The session that was open was read from disk again after a failure.
static bool gReopened = false;

bool
engine_session_reopened()
{
	bool was = gReopened;
	gReopened = false;
	return was;
}

const char*
engine_session_problem()
{
	return gProblem.c_str();
}

static const char* kReadOnly = "This session is read-only.";
static const char* kNotReady = "The audio engine is not running.";
static const char* kBadName = "That name cannot be used for a session.";
static const char* kTaken
	= "There is already a file or folder with that name there.";
static const char* kNoWrite = "It could not be written. The disk may be full, "
	"or you may not be allowed to write in that folder.";

bool
engine_save()
{
	gProblem = kNotReady;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	if (!session->writable()) {
		gProblem = kReadOnly;
		fprintf(stderr, "engine: save refused, session is read-only\n");
		return false;
	}
	int rc = session->save_state("");
	gProblem = rc != 0 ? kNoWrite : "";
	fprintf(stderr, "engine: save %d\n", rc);
	return rc == 0;
}

bool
engine_dirty()
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	return session->dirty();
}

void
engine_backup()
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL || !session->writable()
		|| session->actively_recording() || session->exporting())
		return;
	ensure_pool();
	Temporal::TempoMap::fetch();
	gint64 begin = g_get_monotonic_time();
	int rc = session->save_state("", true);
	fprintf(stderr, "engine: backup %d %d ms\n", rc,
		(int)((g_get_monotonic_time() - begin) / 1000));
}

bool
engine_session_info(char* dir, int dirSize, char* snap, int snapSize)
{
	if (dir != NULL && dirSize > 0)
		dir[0] = '\0';
	if (snap != NULL && snapSize > 0)
		snap[0] = '\0';
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	if (dir != NULL && dirSize > 0)
		snprintf(dir, (size_t)dirSize, "%s", session->path().c_str());
	if (snap != NULL && snapSize > 0)
		snprintf(snap, (size_t)snapSize, "%s", session->snap_name().c_str());
	return true;
}

std::string
engine_mixdown_folder()
{
	ARDOUR::Session* session = borrow_session();
	return session != NULL ? session->session_directory().export_path()
		: std::string();
}

void
engine_media_files(std::vector<std::string>* out)
{
	out->clear();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return;
	std::set<std::string> found;
	session->foreach_source([&found](std::shared_ptr<ARDOUR::Source> source) {
		std::shared_ptr<ARDOUR::AudioFileSource> file
			= std::dynamic_pointer_cast<ARDOUR::AudioFileSource>(source);
		if (!file || file->empty())
			return;
		// name%L and name%R are one stereo sound, listed as its left half.
		// engine_import_read() finds the right half again.
		const std::string& path = file->path();
		size_t dot = path.rfind('.');
		if (dot != std::string::npos && dot >= 2 && path[dot - 2] == '%'
			&& path[dot - 1] != 'L')
			return;
		if (access(path.c_str(), R_OK) == 0)
			found.insert(path);
	});
	out->assign(found.begin(), found.end());
}

static bool
restore_session(ARDOUR::AudioEngine* audio, const std::string& dir,
	const std::string& snap)
{
	try {
		ready_for_session();
		gSession = new ARDOUR::Session(*audio, dir, snap);
		return gSession != NULL;
	} catch (failed_constructor& err) {
		fprintf(stderr, "engine: restore failed %s\n", err.what());
	} catch (ARDOUR::SessionException& err) {
		fprintf(stderr, "engine: restore failed %s\n", err.what());
	} catch (std::exception& err) {
		fprintf(stderr, "engine: restore failed %s\n", err.what());
	} catch (...) {
		fprintf(stderr, "engine: restore failed\n");
	}
	gSession = NULL;
	return false;
}

// Drops the current session and installs the one make() returns.
// make() runs with no session installed. On a throw or a NULL, the
// previous session is opened again. The audio device stays running.
template <typename Make>
static bool
exchange_session(Make make, const char* tag)
{
	gProblem = kNotReady;
	ARDOUR::AudioEngine* audio = ARDOUR::AudioEngine::instance();
	if (audio == NULL || !audio->running()) {
		fprintf(stderr, "engine: %s refused, engine down\n", tag);
		return false;
	}
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady || gSession == NULL) {
		fprintf(stderr, "engine: %s refused, not ready\n", tag);
		return false;
	}
	ensure_pool();
	if (gSession->transport_rolling())
		gSession->request_stop(false, false, ARDOUR::TRS_UI);
	std::string oldDir = gSession->path();
	std::string oldSnap = gSession->snap_name();
	gProblem = strcmp(tag, "new") == 0 ? kNoWrite
		: "The session file could not be read.";
	gPhase.store(kStarting);
	gInserts.clear();
	gPutAway.clear();
	gGone.clear();
	gGoneLinks.clear();
	gTakeLink.disconnect();
	delete gSession;
	gSession = NULL;
	try {
		gSession = make(audio);
	} catch (failed_constructor& err) {
		fprintf(stderr, "engine: %s failed %s\n", tag, err.what());
		gSession = NULL;
	} catch (ARDOUR::SessionException& err) {
		fprintf(stderr, "engine: %s failed %s\n", tag, err.what());
		gSession = NULL;
	} catch (std::exception& err) {
		fprintf(stderr, "engine: %s failed %s\n", tag, err.what());
		gSession = NULL;
	} catch (...) {
		fprintf(stderr, "engine: %s failed\n", tag);
		gSession = NULL;
	}
	if (gSession == NULL) {
		if (!restore_session(audio, oldDir, oldSnap)) {
			gTracks.clear();
			gRegions.clear();
			gPhase.store(kIdle);
			gStatus = "Engine is not connected.";
			gProblem += " The session you had open could not be opened again.";
			fprintf(stderr, "engine: %s restore failed\n", tag);
			return false;
		}
		collect_arrangement(gSession, gRate > 0 ? gRate : 48000);
		gPhase.store(kReady);
		gReopened = true;
		fprintf(stderr, "engine: %s restored %s\n", tag, oldSnap.c_str());
		return false;
	}
	int rate = (int)audio->sample_rate();
	if (rate < 1)
		rate = gRate > 0 ? gRate : 48000;
	note_backup(gSession);
	use_main_output_for_clicks(gSession);
	collect_arrangement(gSession, rate);
	char line[240];
	snprintf(line, sizeof(line), "%s ready, %s",
		gBackend.c_str(), gSession->snap_name().c_str());
	gStatus = line;
	gPhase.store(kReady);
	return true;
}

bool
engine_has_snapshot(const char* name)
{
	ARDOUR::Session* session = borrow_session();
	return session != NULL && session_word(name)
		&& Glib::file_test(Glib::build_filename(session->path(),
			std::string(name) + ARDOUR::statefile_suffix),
			Glib::FILE_TEST_EXISTS);
}

bool
engine_save_snapshot(const char* name, int switch_to)
{
	gProblem = kNotReady;
	if (!session_word(name)) {
		gProblem = kBadName;
		fprintf(stderr, "engine: snapshot refused\n");
		return false;
	}
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady || gSession == NULL) {
		fprintf(stderr, "engine: snapshot refused, not ready\n");
		return false;
	}
	if (!gSession->writable()) {
		gProblem = kReadOnly;
		fprintf(stderr, "engine: snapshot refused, session is read-only\n");
		return false;
	}
	// switch_to_snapshot asserts when the name is the current snapshot.
	bool same = gSession->snap_name() == name;
	if (switch_to && same) {
		gProblem = "That is the name of the session you are in.";
		fprintf(stderr, "engine: snapshot refused %s\n", name);
		return false;
	}
	int rc;
	if (!switch_to && same)
		rc = gSession->save_state("");
	else
		rc = gSession->save_state(name, false, switch_to != 0);
	gProblem = rc != 0 ? kNoWrite : "";
	fprintf(stderr, "engine: snapshot %s %s %d\n", name,
		switch_to ? "switch" : "stay", rc);
	if (rc == 0 && switch_to)
		collect_arrangement(gSession, gRate > 0 ? gRate : 48000);
	return rc == 0;
}

bool
engine_save_copy(const char* parent, const char* name, int switch_to,
	int copy_media, int copy_external, int include_media)
{
	char dest[PATH_MAX];
	gProblem = kNotReady;
	if (!child_dir(parent, name, dest, sizeof(dest))) {
		gProblem = session_word(name) ? "That folder does not exist." : kBadName;
		fprintf(stderr, "engine: save-as refused\n");
		return false;
	}
	if (Glib::file_test(dest, Glib::FILE_TEST_EXISTS)) {
		gProblem = kTaken;
		fprintf(stderr, "engine: save-as refused, exists %s\n", dest);
		return false;
	}
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady || gSession == NULL) {
		fprintf(stderr, "engine: save-as refused, not ready\n");
		return false;
	}
	if (!gSession->writable()) {
		gProblem = kReadOnly;
		fprintf(stderr, "engine: save-as refused, session is read-only\n");
		return false;
	}
	ensure_pool();
	if (gSession->transport_rolling())
		gSession->request_stop(false, false, ARDOUR::TRS_UI);
	ARDOUR::Session::SaveAs spec;
	spec.new_parent_folder = Glib::path_get_dirname(dest);
	spec.new_name = name;
	spec.switch_to = switch_to != 0;
	spec.include_media = include_media != 0;
	spec.copy_media = copy_media != 0;
	spec.copy_external = copy_external != 0;
	int rc = gSession->save_as(spec);
	const char* folder = spec.final_session_folder_name.empty()
		? dest : spec.final_session_folder_name.c_str();
	gProblem = "";
	if (rc != 0) {
		gProblem = spec.failure_message.empty() ? std::string(kNoWrite)
			: spec.failure_message;
		fprintf(stderr, "engine: save-as failed %s\n",
			spec.failure_message.c_str());
	}
	fprintf(stderr, "engine: save-as %s %s %d\n", folder,
		switch_to ? "switch" : "stay", rc);
	if (rc == 0 && switch_to)
		collect_arrangement(gSession, gRate > 0 ? gRate : 48000);
	return rc == 0;
}

bool
engine_rename_session(const char* name)
{
	gProblem = kNotReady;
	if (!session_word(name)) {
		gProblem = kBadName;
		fprintf(stderr, "engine: rename refused\n");
		return false;
	}
	std::lock_guard<std::mutex> guard(gMu);
	if (gPhase.load() != kReady || gSession == NULL) {
		fprintf(stderr, "engine: rename refused, not ready\n");
		return false;
	}
	std::string current = gSession->path();
	// Session::rename renames the directory too.
	std::string before = current;
	int rc = gSession->rename(name);
	std::string after = gSession->path();
	bool changed = !same_path(before.c_str(), after.c_str());
	fprintf(stderr, "engine: rename %s %d\n", after.c_str(), rc);
	if (rc != 0 || !changed) {
		gProblem = rc == -1 ? kTaken : kNoWrite;
		if (rc == 0)
			gProblem = "Stop recording first, and check that the session is "
				"not read-only.";
		return false;
	}
	gProblem = "";
	collect_arrangement(gSession, gRate > 0 ? gRate : 48000);
	return true;
}

bool
engine_open_session(const char* dir, const char* snap)
{
	gProblem = "The session is not there any more.";
	if (!session_word(snap) || dir == NULL || dir[0] == '\0') {
		fprintf(stderr, "engine: open refused\n");
		return false;
	}
	char folder[PATH_MAX];
	if (!resolve_path(dir, folder, sizeof(folder))) {
		fprintf(stderr, "engine: open refused\n");
		return false;
	}
	std::string xml = Glib::build_filename(folder,
		std::string(snap) + ARDOUR::statefile_suffix);
	if (!Glib::file_test(xml, Glib::FILE_TEST_IS_REGULAR)) {
		fprintf(stderr, "engine: open refused, missing %s\n", xml.c_str());
		return false;
	}
	float rate = 0;
	ARDOUR::SampleFormat format;
	std::string version;
	if (ARDOUR::Session::get_info_from_path(xml, rate, format, version) != 0
		|| rate < 1.f) {
		gProblem = "The session file could not be read.";
		fprintf(stderr, "engine: open refused, unreadable %s\n", xml.c_str());
		return false;
	}
	ARDOUR::AudioEngine* audio = ARDOUR::AudioEngine::instance();
	if (audio != NULL && fabs((double)audio->sample_rate() - (double)rate) > 1.0) {
		char text[160];
		snprintf(text, sizeof(text), "The session was made at %.0f Hz, and the "
			"sound card runs at %.0f Hz.", rate,
			(double)audio->sample_rate());
		gProblem = text;
		fprintf(stderr, "engine: open refused, rate %.0f\n", rate);
		return false;
	}
	std::string folderStr(folder);
	std::string snapStr(snap);
	bool ok = exchange_session([&](ARDOUR::AudioEngine* engine) -> ARDOUR::Session* {
		ready_for_session();
		return new ARDOUR::Session(*engine, folderStr, snapStr);
	}, "open");
	if (!ok || gSession == NULL)
		return false;
	fprintf(stderr, "engine: open %s %s tracks %d regions %d\n",
		gSession->snap_name().c_str(), gSession->path().c_str(),
		(int)gTracks.size(), (int)gRegions.size());
	return true;
}

bool
engine_new_session(const char* parent, const char* name)
{
	char dest[PATH_MAX];
	if (!child_dir(parent, name, dest, sizeof(dest))) {
		gProblem = session_word(name) ? "That folder does not exist." : kBadName;
		fprintf(stderr, "engine: new refused\n");
		return false;
	}
	if (Glib::file_test(dest, Glib::FILE_TEST_EXISTS)) {
		gProblem = kTaken;
		fprintf(stderr, "engine: new refused, exists %s\n", dest);
		return false;
	}
	std::string destStr(dest);
	std::string nameStr(name);
	bool ok = exchange_session([&](ARDOUR::AudioEngine* engine) -> ARDOUR::Session* {
		return create_session(*engine, destStr, nameStr);
	}, "new");
	return ok && gSession != NULL;
}

float
engine_set_gain(const char* name, float position)
{
	ensure_pool();
	if (position < 0.f)
		position = 0.f;
	if (position > 1.f)
		position = 1.f;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return position;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->gain_control())
		return position;

	double want = gain_from_fader(position);
	std::shared_ptr<ARDOUR::GainControl> gain = route->gain_control();
	double applied = want;
	if (applied < gain->lower())
		applied = gain->lower();
	if (applied > gain->upper())
		applied = gain->upper();
	if (fabs(gain->get_value() - applied) > 0.0001)
		gain->set_value(applied, PBD::Controllable::NoGroup);
	// mastervolume is the LAN amp. It stays inactive unless
	// use-master-volume is on. Keep it with the audible fader.
	if (route->is_master() && route->volume_control()) {
		std::shared_ptr<ARDOUR::GainControl> volume = route->volume_control();
		double master = applied;
		if (master < volume->lower())
			master = volume->lower();
		if (master > volume->upper())
			master = volume->upper();
		if (fabs(volume->get_value() - master) > 0.0001)
			volume->set_value(master, PBD::Controllable::NoGroup);
	}
	log_gain_step(route->name().c_str(), applied);
	if (fabs(applied - want) < 0.0001)
		return position;
	return fader_pos_from_gain((float)applied);
}

float
engine_set_pan(const char* name, float pan)
{
	ensure_pool();
	if (pan < -1.f)
		pan = -1.f;
	if (pan > 1.f)
		pan = 1.f;
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return pan;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	std::shared_ptr<ARDOUR::AutomationControl> control;
	if (route)
		control = route->pan_azimuth_control();
	if (!control) {
		static char warned[8][96];
		static int nwarn = 0;
		const char* label = name != NULL ? name : "";
		bool seen = false;
		for (int i = 0; i < nwarn; i++) {
			if (strcmp(warned[i], label) == 0)
				seen = true;
		}
		if (!seen && nwarn < 8) {
			snprintf(warned[nwarn], sizeof(warned[0]), "%s", label);
			nwarn++;
			fprintf(stderr, "engine: pan %s has no azimuth\n", label);
		}
		return pan;
	}
	double azimuth = ((double)pan + 1.0) / 2.0;
	if (azimuth < control->lower())
		azimuth = control->lower();
	if (azimuth > control->upper())
		azimuth = control->upper();
	if (fabs(control->get_value() - azimuth) > 0.0001)
		control->set_value(azimuth, PBD::Controllable::NoGroup);
	float shown = (float)((control->get_value() * 2.0) - 1.0);
	int step = (int)lroundf(shown * 20.f);
	struct Slot {
		char name[96];
		int step;
		int used;
	};
	static Slot slots[8];
	const char* label = route->name().c_str();
	for (int i = 0; i < 8; i++) {
		if (!slots[i].used || strcmp(slots[i].name, label) != 0)
			continue;
		if (slots[i].step == step)
			return shown;
		slots[i].step = step;
		fprintf(stderr, "engine: pan %s %.2f\n", label, shown);
		return shown;
	}
	for (int i = 0; i < 8; i++) {
		if (slots[i].used)
			continue;
		slots[i].used = 1;
		snprintf(slots[i].name, sizeof(slots[i].name), "%s", label);
		slots[i].step = step;
		fprintf(stderr, "engine: pan %s %.2f\n", label, shown);
		break;
	}
	return shown;
}

bool
engine_set_mute(const char* name, int on)
{
	// Mute is a realtime control. set_value queues a SessionEvent, and
	// that allocation fatals on a thread that has no event pool.
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return true;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->mute_control())
		return false;
	bool want = on != 0;
	if (route->mute_control()->muted_by_self() == want)
		return true;
	route->mute_control()->set_value(want ? 1.0 : 0.0, PBD::Controllable::NoGroup);
	fprintf(stderr, "engine: mute %s %d\n", route->name().c_str(), want ? 1 : 0);
	return true;
}

bool
engine_set_solo(const char* name, int on)
{
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return true;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->can_solo() || !route->solo_control()) {
		fprintf(stderr, "engine: %s cannot solo\n", name != NULL ? name : "");
		return false;
	}
	bool want = on != 0;
	if (route->solo_control()->self_soloed() == want)
		return true;
	route->solo_control()->set_value(want ? 1.0 : 0.0, PBD::Controllable::NoGroup);
	fprintf(stderr, "engine: solo %s %d\n", route->name().c_str(), want ? 1 : 0);
	return true;
}

bool
engine_set_rec(const char* name, int on)
{
	// Record enable queues a realtime SessionEvent, same as mute.
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return true;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (!track || !track->rec_enable_control()) {
		fprintf(stderr, "engine: rec refused %s\n",
			name != NULL ? name : "");
		return false;
	}
	bool want = on != 0;
	std::shared_ptr<ARDOUR::AutomationControl> control
		= track->rec_enable_control();
	bool held = (control->get_value() >= 0.5) == want;
	if (!held)
		control->set_value(want ? 1.0 : 0.0, PBD::Controllable::NoGroup);
	std::string device = "none";
	size_t capture = 0;
	ARDOUR::AudioEngine* audio = ARDOUR::AudioEngine::instance();
	std::vector<std::string> caps;
	if (audio != NULL) {
		std::shared_ptr<ARDOUR::AudioBackend> backend = audio->current_backend();
		if (backend && !backend->input_device_name().empty())
			device = backend->input_device_name();
		std::vector<std::string> inputs;
		audio->get_physical_inputs(ARDOUR::DataType::AUDIO, inputs);
		capture = inputs.size();
		ARDOUR::PortFlags flags = (ARDOUR::PortFlags)(
			ARDOUR::IsOutput | ARDOUR::IsPhysical);
		audio->get_ports("", ARDOUR::DataType::AUDIO, flags, caps);
		std::sort(caps.begin(), caps.end());
	}
	if (want) {
		connect_sources(route);
		// Songs saved before had "playback only" here, which keeps an armed
		// track's input silent.
		if (track->monitoring_control()
			&& track->monitoring_control()->monitoring_choice()
				== ARDOUR::MonitorDisk) {
			track->monitoring_control()->set_value(
				(double)(int)ARDOUR::MonitorAuto, PBD::Controllable::NoGroup);
		}
	}
	if (want && route->input()) {
		uint32_t n = route->n_inputs().n_audio();
		if (n > 2)
			n = 2;
		for (uint32_t ch = 0; ch < n; ch++) {
			std::shared_ptr<ARDOUR::Port> port = audio_port(route->input(),
				(int)ch);
			if (!port)
				continue;
			std::vector<std::string> live;
			port->get_connections(live);
			if (!live.empty())
				continue;
			std::vector<std::string> captures;
			for (size_t i = 0; i < caps.size(); i++) {
				if (caps[i].find("capture_") != std::string::npos)
					captures.push_back(caps[i]);
			}
			// A mono microphone goes to both sides. Without any input the
			// track stays open; it never records another track unasked.
			std::string dest;
			if (!captures.empty())
				dest = captures[ch < captures.size() ? ch : 0];
			if (dest.empty())
				continue;
			set_port_other(route->input(), port, dest);
			fprintf(stderr, "engine: rec source %s -> %s\n",
				port->name().c_str(), dest.c_str());
		}
	}
	fprintf(stderr, "engine: rec %s %d input %s capture %zu%s\n",
		route->name().c_str(), want ? 1 : 0, device.c_str(), capture,
		held ? " held" : "");
	return true;
}

bool
engine_side_input(const char* track, const char* insert, char* source, int cap)
{
	if (source != NULL && cap > 0)
		source[0] = '\0';
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	std::shared_ptr<ARDOUR::PluginInsert> found = insert_named(track, insert);
	if (session == NULL || !has_side_input(found))
		return false;
	std::shared_ptr<ARDOUR::Route> from = side_source(session, found);
	if (from && source != NULL)
		copy_text(source, (size_t)cap, from->name().c_str());
	return true;
}

bool
engine_set_side_input(const char* track, const char* insert, const char* source)
{
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> from;
	bool none = source == NULL || source[0] == '\0';
	if (!none)
		from = route_named(session, source);
	bool done = (none || from) && connect_side_input(
		route_for_control(session, track), insert_named(track, insert), from);
	fprintf(stderr, "engine: side input of %s on %s: %s%s\n",
		insert != NULL ? insert : "", track != NULL ? track : "",
		none ? "none" : source, done ? "" : " refused");
	return done;
}

bool
engine_set_send(const char* name, int slot, const char* dest)
{
	if (slot < 0 || slot > 1)
		return false;
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return true;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route) {
		fprintf(stderr, "engine: send refused %s\n",
			name != NULL ? name : "");
		return false;
	}
	bool off = dest == NULL || dest[0] == '\0' || strcmp(dest, "Off") == 0;
	std::shared_ptr<ARDOUR::Route> target;
	if (!off) {
		target = route_for_control(session, dest);
		if (!target || target == route || target->is_monitor()
			|| target->is_auditioner() || route->is_monitor()
			|| route->is_auditioner()) {
			fprintf(stderr, "engine: send refused %s -> %s\n",
				route->name().c_str(), dest);
			return false;
		}
	}
	std::shared_ptr<ARDOUR::InternalSend> sends[2];
	fill_aux_sends(route, sends, 2);
	if (!off && sends[slot] && sends[slot]->target_route() == target) {
		fprintf(stderr, "engine: send %s %d %s\n",
			route->name().c_str(), slot + 1, target->name().c_str());
		return true;
	}
	for (int other = 0; other < 2 && !off; other++) {
		if (other == slot || !sends[other])
			continue;
		if (sends[other]->target_route() != target)
			continue;
		fprintf(stderr, "engine: send refused %s duplicate %s\n",
			route->name().c_str(), target->name().c_str());
		return false;
	}
	std::shared_ptr<ARDOUR::Processor> before;
	if (!off) {
		if (slot == 0 && sends[1])
			before = sends[1];
		else
			before = route->before_processor_for_placement(ARDOUR::PreFader);
	}
	if (sends[slot]) {
		int removed = route->remove_processor(sends[slot], NULL, true);
		if (removed != 0) {
			fprintf(stderr, "engine: send %s %d remove failed %d\n",
				route->name().c_str(), slot + 1, removed);
			return false;
		}
	}
	if (off) {
		fprintf(stderr, "engine: send %s %d off\n",
			route->name().c_str(), slot + 1);
		return true;
	}
	Temporal::TempoMap::fetch();
	session->add_internal_send(target, before, route);
	fill_aux_sends(route, sends, 2);
	bool landed = false;
	for (int i = 0; i < 2; i++) {
		if (sends[i] && sends[i]->target_route() == target)
			landed = true;
	}
	if (!landed) {
		fprintf(stderr, "engine: send refused %s -> %s\n",
			route->name().c_str(), target->name().c_str());
		return false;
	}
	fprintf(stderr, "engine: send %s %d %s\n",
		route->name().c_str(), slot + 1, target->name().c_str());
	return true;
}

bool
engine_set_monitor(const char* name, int on)
{
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return true;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->monitoring_control())
		return false;
	// Automatic plays the track, and its input while it is armed.
	if (on)
		connect_sources(route);
	int choice = on ? (int)ARDOUR::MonitorInput : (int)ARDOUR::MonitorAuto;
	std::shared_ptr<ARDOUR::MonitorControl> control = route->monitoring_control();
	if ((int)control->monitoring_choice() == choice)
		return true;
	control->set_value((double)choice, PBD::Controllable::NoGroup);
	fprintf(stderr, "engine: monitor %s %s\n", route->name().c_str(),
		on ? "input" : "auto");
	return true;
}

float
engine_meter(const char* name)
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return 0.f;
	std::shared_ptr<ARDOUR::Route> route = route_for_control(session, name);
	if (!route || !route->peak_meter())
		return 0.f;
	std::shared_ptr<ARDOUR::PeakMeter> meter = route->peak_meter();
	ARDOUR::ChanCount streams = meter->input_streams();
	uint32_t midi = streams.n_midi();
	uint32_t audio = streams.n_audio();
	if (audio == 0) {
		// An armed MIDI track is metered before its instrument: only notes
		// there, and their level is 0 to 1.
		float strongest = 0.f;
		for (uint32_t i = 0; i < midi; i++)
			strongest = std::max(strongest,
				meter->meter_level(i, ARDOUR::MeterPeak));
		return std::min(strongest, 1.f);
	}
	if (audio > 2)
		audio = 2;
	float db = -1.0e30f;
	bool any = false;
	for (uint32_t i = 0; i < audio; i++) {
		float level = meter->meter_level(midi + i, ARDOUR::MeterPeak);
		if (level > db) {
			db = level;
			any = true;
		}
	}
	if (!any)
		return 0.f;
	return fader_pos_from_db(db);
}

void
engine_keep_clean()
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL || session->writable())
		return;
	if (session->dirty())
		session->unset_dirty(false);
}

bool
engine_track(int index, EngineTrack* out)
{
	if (out == NULL || gPhase.load() != kReady)
		return false;
	if (index < 0 || index >= (int)gTracks.size())
		return false;
	*out = gTracks[(size_t)index];
	return true;
}

int
engine_region_count()
{
	if (gPhase.load() != kReady)
		return 0;
	return (int)gRegions.size();
}

bool
engine_region(int index, EngineRegion* out)
{
	if (out == NULL || gPhase.load() != kReady)
		return false;
	if (index < 0 || index >= (int)gRegions.size())
		return false;
	*out = gRegions[(size_t)index];
	if (out->channels == 0) {
		MidiSeen& seen = gMidiSeen[out->id];
		seen.start = out->start_beats;
		seen.length = out->length_beats;
	}
	return true;
}

double
engine_playhead_beats()
{
	if (gPhase.load() != kReady)
		return 0;
	std::lock_guard<std::mutex> guard(gMu);
	if (gSession == NULL)
		return 0;
	// use() asserts a thread-local map. The window thread has never fetched one.
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return 0;
	Temporal::Beats beats = map->quarters_at_sample(gSession->transport_sample());
	return Temporal::DoubleableBeats(beats).to_double();
}

static const int64_t kRegionSlack = 64;

static ARDOUR::samplepos_t
beat_samples(const Temporal::TempoMap::SharedPtr& map, double beats)
{
	if (!map)
		return 0;
	if (beats < 0)
		beats = 0;
	return map->sample_at(Temporal::Beats::from_double(beats));
}

static ARDOUR::samplecnt_t
beat_span(const Temporal::TempoMap::SharedPtr& map, double beats)
{
	ARDOUR::samplepos_t zero = beat_samples(map, 0);
	ARDOUR::samplepos_t at = beat_samples(map, beats);
	if (at < zero)
		return 0;
	return at - zero;
}

static bool
samples_near(int64_t a, int64_t b)
{
	int64_t delta = a - b;
	if (delta < 0)
		delta = -delta;
	return delta <= kRegionSlack;
}

static std::shared_ptr<ARDOUR::Playlist>
playlist_named(ARDOUR::Session* session, const std::string& name)
{
	std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (!track || track->data_type() != ARDOUR::DataType::AUDIO)
		return std::shared_ptr<ARDOUR::Playlist>();
	return track->playlist();
}

static const char*
clip_label(const Clip& clip)
{
	if (clip.name.Length() > 0)
		return clip.name.String();
	return "region";
}

static void sync_automation(const Song& song);

static std::shared_ptr<ARDOUR::Track> track_holding(ARDOUR::Session* session,
	const std::shared_ptr<ARDOUR::Region>& region);

static bool
sync_midi(ARDOUR::Session* session, Song& song,
	const Temporal::TempoMap::SharedPtr& map)
{
	auto at_beat = [&map](double beat) {
		return Temporal::timepos_t(map->quarters_at_sample(
			beat_samples(map, beat)));
	};
	auto playlist_of = [session](const char* name) {
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(
				route_named(session, name));
		return track && track->data_type() == ARDOUR::DataType::MIDI
			? track->playlist() : std::shared_ptr<ARDOUR::Playlist>();
	};
	bool changed = false;
	std::set<std::string> wanted;
	std::vector<std::pair<size_t, std::shared_ptr<ARDOUR::Region> > > shape;
	for (size_t i = 0; i < song.clips.size(); i++) {
		Clip& clip = song.clips[i];
		if (clip.audio || clip.regionId.Length() == 0)
			continue;
		std::string id = clip.regionId.String();
		std::shared_ptr<ARDOUR::Region> region
			= ARDOUR::RegionFactory::region_by_id(PBD::ID(id));
		wanted.insert(id);
		if (!region || clip.track < 0 || clip.track >= (int)song.tracks.size())
			continue;
		std::shared_ptr<ARDOUR::Playlist> dest = playlist_of(
			song.tracks[(size_t)clip.track].name.String());
		if (!dest)
			continue;
		for (size_t k = 0; k < i; k++) {
			// A second clip with the same id is a copy.
			if (song.clips[k].regionId != clip.regionId)
				continue;
			MidiSeen seen = gMidiSeen[id];
			// Not marked as a whole file, or the playlist would take a copy
			// of this copy.
			region = ARDOUR::RegionFactory::create(region,
				region->derive_properties());
			if (!region)
				break;
			dest->add_region(region, at_beat(seen.start), 1, false);
			id = region->id().to_s();
			clip.regionId = id.c_str();
			wanted.insert(id);
			gMidiSeen[id] = seen;
			changed = true;
			break;
		}
		if (!region)
			continue;
		std::shared_ptr<ARDOUR::Playlist> home = region->playlist();
		if (home != dest) {
			Temporal::timepos_t at = region->position();
			if (home)
				home->remove_region(region);
			dest->add_region(region, at, 1, false);
			changed = true;
		}
		shape.push_back(std::make_pair(i, region));
	}
	// Copies are made before anything is trimmed, so a split has the whole
	// region to take its second half from.
	for (size_t n = 0; n < shape.size(); n++) {
		const Clip& clip = song.clips[shape[n].first];
		std::shared_ptr<ARDOUR::Region> region = shape[n].second;
		MidiSeen& seen = gMidiSeen[clip.regionId.String()];
		if (region->muted() != clip.muted) {
			region->set_muted(clip.muted);
			changed = true;
		}
		const double near = 0.002;
		double end = clip.startBeat + clip.lengthBeats;
		bool start = fabs(clip.startBeat - seen.start) > near;
		bool length = fabs(clip.lengthBeats - seen.length) > near;
		if (seen.length <= 0 || (!start && !length))
			continue;
		if (start && length && fabs(end - seen.start - seen.length) <= near)
			region->trim_front(at_beat(clip.startBeat));
		else {
			if (start)
				region->set_position(at_beat(clip.startBeat));
			if (length)
				region->trim_end(at_beat(end));
		}
		seen.start = clip.startBeat;
		seen.length = clip.lengthBeats;
		changed = true;
		fprintf(stderr, "engine: midi region %s %.2f %.2f\n",
			region->name().c_str(), seen.start, seen.length);
	}
	for (std::map<std::string, MidiSeen>::iterator it = gMidiSeen.begin();
		it != gMidiSeen.end();) {
		if (wanted.count(it->first) != 0) {
			++it;
			continue;
		}
		std::shared_ptr<ARDOUR::Region> region
			= ARDOUR::RegionFactory::region_by_id(PBD::ID(it->first));
		// Those on a playlist the track no longer uses stay on it.
		if (region && track_holding(session, region)) {
			region->playlist()->remove_region(region);
			fprintf(stderr, "engine: midi region %s remove\n",
				region->name().c_str());
			changed = true;
		}
		gMidiSeen.erase(it++);
	}
	return changed;
}

// Puts the tracks in the order the window has them.
static void
sync_track_order(ARDOUR::Session* session, const Song& song)
{
	std::vector<std::shared_ptr<ARDOUR::Stripable> > rows;
	std::vector<ARDOUR::PresentationInfo::order_t> orders;
	for (size_t i = 0; i < song.tracks.size(); i++) {
		std::shared_ptr<ARDOUR::Stripable> row = route_named(session,
			song.tracks[i].name.String());
		if (!row)
			row = session->vca_manager().vca_by_name(
				song.tracks[i].name.String());
		if (!row)
			return;
		rows.push_back(row);
		orders.push_back(row->presentation_info().order());
	}
	// A track that undo made again can have the same number as another one.
	bool right = true;
	for (size_t i = 1; i < orders.size(); i++)
		right = right && orders[i - 1] < orders[i];
	if (right)
		return;
	std::sort(orders.begin(), orders.end());
	for (size_t i = 1; i < orders.size(); i++)
		orders[i] = std::max(orders[i], orders[i - 1] + 1);
	ARDOUR::PresentationInfo::ChangeSuspender hold;
	for (size_t i = 0; i < rows.size(); i++)
		rows[i]->set_presentation_order(orders[i]);
	session->set_dirty();
	fprintf(stderr, "engine: track order set\n");
}

bool
engine_sync_arrangement(Song& song)
{
	if (!engine_ok())
		return false;
	static int depth = 0;
	if (depth != 0)
		return false;
	struct Guard {
		int& depth;
		explicit Guard(int& depth)
			:
			depth(depth)
		{
			depth++;
		}
		~Guard()
		{
			depth--;
		}
	} guard(depth);

	ensure_pool();

	ARDOUR::Session* session = NULL;
	{
		std::lock_guard<std::mutex> lock(gMu);
		if (gPhase.load() != kReady || gSession == NULL)
			return false;
		session = gSession;
	}

	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map) {
		fprintf(stderr, "engine: arrange sync has no tempo map\n");
		return false;
	}

	bool switched = false;
	try {
		// Undo over a change of playlist brings the old one back first.
		for (size_t i = 0; i < song.tracks.size(); i++) {
			const Track& row = song.tracks[i];
			std::shared_ptr<ARDOUR::Track> track
				= std::dynamic_pointer_cast<ARDOUR::Track>(
					route_named(session, row.name.String()));
			if (!track || !track->playlist() || row.playlist.Length() == 0
				|| track->playlist()->id().to_s() == row.playlist.String())
				continue;
			switched = engine_use_playlist(row.name.String(),
				row.playlist.String()) || switched;
		}
		if (switched)
			collect_arrangement(session, gRate);

		struct Want {
			int index;
			std::string id;
			std::string track;
			bool midi;
			bool routed;
			bool hold;
			ARDOUR::samplepos_t position;
			ARDOUR::samplecnt_t length;
			ARDOUR::samplepos_t offset;
			bool muted;
		};

		// A locked clip stays put. Moved on the screen, it goes back to where
		// the engine has it. A second clip with the same id is a copy.
		std::map<std::string, int> uses;
		for (size_t i = 0; i < song.clips.size(); i++)
			uses[song.clips[i].regionId.String()]++;
		for (size_t i = 0; i < song.clips.size(); i++) {
			Clip& clip = song.clips[i];
			if (clip.regionId.Length() == 0 || uses[clip.regionId.String()] > 1)
				continue;
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::region_by_id(
					PBD::ID(clip.regionId.String()));
			if (!region || !region->locked())
				continue;
			for (size_t k = 0; k < gRegions.size(); k++) {
				if (clip.regionId != gRegions[k].id)
					continue;
				clip.track = gRegions[k].track;
				clip.startBeat = (float)gRegions[k].start_beats;
				clip.lengthBeats = (float)gRegions[k].length_beats;
				clip.offsetBeats = (float)gRegions[k].offset_beats;
			}
		}

		std::vector<Want> wants;
		for (int i = 0; i < (int)song.clips.size(); i++) {
			const Clip& clip = song.clips[(size_t)i];
			if (clip.regionId.Length() == 0)
				continue;
			Want want;
			want.index = i;
			want.id = clip.regionId.String();
			want.midi = false;
			want.routed = false;
			want.hold = false;
			want.track.clear();
			if (clip.track >= 0 && clip.track < (int)song.tracks.size()) {
				const Track& track = song.tracks[(size_t)clip.track];
				want.track = track.name.String();
				want.midi = track.midi;
			}
			want.position = beat_samples(map, clip.startBeat);
			want.length = beat_span(map, clip.lengthBeats);
			if (want.length < 1)
				want.length = 1;
			want.offset = beat_span(map, clip.offsetBeats);
			want.muted = clip.muted;
			wants.push_back(want);
		}

		for (size_t i = 0; i < wants.size(); i++) {
			Want& want = wants[i];
			const char* name = clip_label(song.clips[(size_t)want.index]);
			if (want.track.empty()) {
				fprintf(stderr, "engine: region %s track missing\n", name);
				continue;
			}
			// sync_midi() has these.
			if (want.midi)
				continue;
			if (playlist_named(session, want.track))
				want.routed = true;
			else {
				fprintf(stderr, "engine: region %s track %s missing\n",
					name, want.track.c_str());
			}
		}

		std::map<std::string, std::vector<int> > groups;
		for (int i = 0; i < (int)wants.size(); i++)
			groups[wants[(size_t)i].id].push_back(i);

		for (auto& group : groups) {
			if (group.second.size() < 2)
				continue;
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::region_by_id(PBD::ID(group.first));
			if (!region) {
				fprintf(stderr, "engine: region %s missing\n",
					clip_label(song.clips[(size_t)wants[(size_t)group.second[0]].index]));
				continue;
			}

			bool split = false;
			int earlier = group.second[0];
			int later = group.second[0];
			if (group.second.size() == 2) {
				earlier = group.second[0];
				later = group.second[1];
				if (wants[(size_t)later].position < wants[(size_t)earlier].position) {
					int swap = earlier;
					earlier = later;
					later = swap;
				}
				const Want& head = wants[(size_t)earlier];
				const Want& tail = wants[(size_t)later];
				split = head.routed && tail.routed && head.track == tail.track
					&& samples_near(tail.offset, head.offset + head.length)
					&& samples_near(tail.position, head.position + (ARDOUR::samplepos_t)head.length);
			}

			if (split) {
				std::shared_ptr<ARDOUR::Playlist> playlist = region->playlist();
				ARDOUR::samplepos_t begin = region->position().samples();
				ARDOUR::samplepos_t end = begin + region->length().samples();
				ARDOUR::samplepos_t cut = wants[(size_t)later].position;
				bool inside = playlist && cut > begin && cut < end;
				std::set<std::string> before;
				if (inside) {
					std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
					if (listed) {
						for (auto const& item : *listed) {
							if (item)
								before.insert(item->id().to_s());
						}
					}
					playlist->split_region(region, Temporal::timepos_t(cut));
				}
				struct Born {
					std::string id;
					ARDOUR::samplepos_t position;
				};
				std::vector<Born> born;
				if (inside) {
					std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
					if (listed) {
						for (auto const& item : *listed) {
							if (!item)
								continue;
							std::string id = item->id().to_s();
							if (before.find(id) != before.end())
								continue;
							Born piece;
							piece.id = id;
							piece.position = item->position().samples();
							born.push_back(piece);
						}
					}
				}
				if (born.size() == 2) {
					if (born[1].position < born[0].position) {
						Born swap = born[0];
						born[0] = born[1];
						born[1] = swap;
					}
					song.clips[(size_t)wants[(size_t)earlier].index].regionId.SetTo(born[0].id.c_str());
					song.clips[(size_t)wants[(size_t)later].index].regionId.SetTo(born[1].id.c_str());
					wants[(size_t)earlier].id = born[0].id;
					wants[(size_t)later].id = born[1].id;
					fprintf(stderr, "engine: region %s split at %lld\n",
						clip_label(song.clips[(size_t)wants[(size_t)earlier].index]),
						(long long)cut);
				} else {
					wants[(size_t)earlier].hold = true;
					wants[(size_t)later].hold = true;
					fprintf(stderr, "engine: region %s split missed\n",
						clip_label(song.clips[(size_t)wants[(size_t)earlier].index]));
				}
				continue;
			}

			int keeper = group.second[0];
			int64_t best = -1;
			ARDOUR::samplepos_t rpos = region->position().samples();
			ARDOUR::samplepos_t roff = region->start().samples();
			for (size_t n = 0; n < group.second.size(); n++) {
				int index = group.second[n];
				const Want& want = wants[(size_t)index];
				if (!want.routed)
					continue;
				int64_t score = 0;
				int64_t dpos = (int64_t)want.position - (int64_t)rpos;
				int64_t doff = (int64_t)want.offset - (int64_t)roff;
				if (dpos < 0)
					dpos = -dpos;
				if (doff < 0)
					doff = -doff;
				score = dpos + doff;
				if (best < 0 || score < best) {
					best = score;
					keeper = index;
				}
			}
			for (size_t n = 0; n < group.second.size(); n++) {
				int index = group.second[n];
				if (index == keeper)
					continue;
				Want& want = wants[(size_t)index];
				if (!want.routed)
					continue;
				std::shared_ptr<ARDOUR::Playlist> dest
					= playlist_named(session, want.track);
				std::shared_ptr<ARDOUR::Region> copy
					= ARDOUR::RegionFactory::create(
						std::static_pointer_cast<const ARDOUR::Region>(region),
						true);
				if (!dest || !copy) {
					song.clips[(size_t)want.index].regionId.SetTo("");
					want.id.clear();
					want.routed = false;
					fprintf(stderr, "engine: region %s copy missed\n",
						clip_label(song.clips[(size_t)want.index]));
					continue;
				}
				dest->add_region(copy, Temporal::timepos_t(want.position), 1, false);
				std::string id = copy->id().to_s();
				song.clips[(size_t)want.index].regionId.SetTo(id.c_str());
				want.id = id;
				fprintf(stderr, "engine: region %s copy\n",
					clip_label(song.clips[(size_t)want.index]));
			}
		}

		std::set<std::string> referenced;
		for (size_t i = 0; i < song.clips.size(); i++) {
			if (song.clips[i].regionId.Length() > 0)
				referenced.insert(song.clips[i].regionId.String());
		}

		std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
		if (routes) {
			for (auto const& route : *routes) {
				if (!route)
					continue;
				if (route->is_master() || route->is_auditioner() || route->is_monitor())
					continue;
				std::shared_ptr<ARDOUR::Track> track
					= std::dynamic_pointer_cast<ARDOUR::Track>(route);
				if (!track || track->data_type() != ARDOUR::DataType::AUDIO)
					continue;
				std::shared_ptr<ARDOUR::Playlist> playlist = track->playlist();
				if (!playlist)
					continue;
				std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
				if (!listed)
					continue;
				std::vector<std::shared_ptr<ARDOUR::Region> > held;
				for (auto const& region : *listed) {
					if (region)
						held.push_back(region);
				}
				for (size_t i = 0; i < held.size(); i++) {
					std::shared_ptr<ARDOUR::Region> region = held[i];
					if (!region || region->whole_file())
						continue;
					if (referenced.find(region->id().to_s()) != referenced.end())
						continue;
					std::string name = region->name();
					playlist->remove_region(region);
					fprintf(stderr, "engine: region %s remove\n", name.c_str());
				}
			}
		}

		std::set<std::string> shaped;
		for (size_t i = 0; i < wants.size(); i++) {
			Want& want = wants[i];
			if (!want.routed || want.hold || want.id.empty())
				continue;
			if (!shaped.insert(want.id).second)
				continue;
			const Clip& clip = song.clips[(size_t)want.index];
			want.id = clip.regionId.String();
			if (want.id.empty())
				continue;
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::region_by_id(PBD::ID(want.id));
			if (!region) {
				fprintf(stderr, "engine: region %s missing\n", clip_label(clip));
				continue;
			}
			std::shared_ptr<ARDOUR::Playlist> dest = playlist_named(session, want.track);
			if (!dest)
				continue;
			std::shared_ptr<ARDOUR::Playlist> home = region->playlist();
			bool trackChange = false;
			if (!home) {
				dest->add_region(region, Temporal::timepos_t(want.position), 1, false);
				trackChange = true;
			} else if (home != dest) {
				home->remove_region(region);
				dest->add_region(region, Temporal::timepos_t(want.position), 1, false);
				trackChange = true;
			}

			bool trimmed = false;
			bool moved = false;
			ARDOUR::samplecnt_t curLen = region->length().samples();
			ARDOUR::samplepos_t curOff = region->start().samples();
			ARDOUR::samplepos_t curPos = region->position().samples();
			// Shorten first. set_start refuses when the new offset plus
			// the old length runs past the source.
			if (want.length < curLen && !samples_near((int64_t)want.length, (int64_t)curLen)) {
				region->set_length(Temporal::timecnt_t((ARDOUR::samplepos_t)want.length));
				trimmed = true;
			}
			if (!samples_near((int64_t)want.offset, (int64_t)curOff)) {
				region->set_start(Temporal::timepos_t(want.offset));
				trimmed = true;
			}
			curLen = region->length().samples();
			if (!samples_near((int64_t)want.length, (int64_t)curLen)) {
				region->set_length(Temporal::timecnt_t((ARDOUR::samplepos_t)want.length));
				trimmed = true;
			}
			curPos = region->position().samples();
			if (!samples_near((int64_t)want.position, (int64_t)curPos)) {
				region->set_position(Temporal::timepos_t(want.position));
				moved = true;
			}
			bool muteChange = region->muted() != want.muted;
			if (muteChange)
				region->set_muted(want.muted);

			const char* name = clip_label(clip);
			if (trackChange)
				fprintf(stderr, "engine: region %s track %s\n", name, want.track.c_str());
			if (moved) {
				fprintf(stderr, "engine: region %s move %lld\n", name,
					(long long)region->position().samples());
			}
			if (trimmed)
				fprintf(stderr, "engine: region %s trim\n", name);
			if (muteChange) {
				fprintf(stderr, "engine: region %s %s\n", name,
					want.muted ? "mute" : "unmute");
			}

			std::shared_ptr<ARDOUR::AudioRegion> audio
				= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
			if (!audio)
				continue;
			float wantScale = clip.scaleAmplitude;
			float curScale = audio->scale_amplitude();
			if (fabsf(wantScale - curScale) > 0.0001f) {
				audio->set_scale_amplitude(wantScale);
				float kept = audio->scale_amplitude();
				float db = accurate_coefficient_to_dB(fabsf(kept));
				fprintf(stderr, "engine: region %s gain %.3f (%+.1f dB)\n",
					name, kept, db);
			}
			if (clip.fadeIn && audio->fade_in_length().samples() < 1)
				audio->set_default_fade_in();
			if (audio->fade_in_active() != clip.fadeIn) {
				audio->set_fade_in_active(clip.fadeIn);
				fprintf(stderr, "engine: region %s fade-in %s\n", name,
					clip.fadeIn ? "on" : "off");
			}
			if (clip.fadeOut && audio->fade_out_length().samples() < 1)
				audio->set_default_fade_out();
			if (audio->fade_out_active() != clip.fadeOut) {
				audio->set_fade_out_active(clip.fadeOut);
				fprintf(stderr, "engine: region %s fade-out %s\n", name,
					clip.fadeOut ? "on" : "off");
			}
		}
		sync_track_order(session, song);
		sync_automation(song);
		Temporal::TempoMap::fetch();
		if (sync_midi(session, song, map) || switched) {
			collect_arrangement(session, gRate);
			return true;
		}
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: arrange sync failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: arrange sync failed\n");
	}
	return false;
}

static bool
midi_file_path(const char* path)
{
	if (path == NULL)
		return false;
	size_t n = strlen(path);
	if (n >= 5) {
		const char* tail = path + n - 5;
		if ((tail[0] == '.' )
			&& (tail[1] == 'm' || tail[1] == 'M')
			&& (tail[2] == 'i' || tail[2] == 'I')
			&& (tail[3] == 'd' || tail[3] == 'D')
			&& (tail[4] == 'i' || tail[4] == 'I'))
			return true;
	}
	if (n >= 4) {
		const char* tail = path + n - 4;
		if ((tail[0] == '.')
			&& (tail[1] == 'm' || tail[1] == 'M')
			&& (tail[2] == 'i' || tail[2] == 'I')
			&& (tail[3] == 'd' || tail[3] == 'D'))
			return true;
	}
	return false;
}

static std::string
import_leaf(const char* path)
{
	std::string leaf = path != NULL ? path : "";
	size_t slash = leaf.find_last_of('/');
	if (slash != std::string::npos)
		leaf = leaf.substr(slash + 1);
	size_t dot = leaf.find_last_of('.');
	if (dot != std::string::npos && dot > 0)
		leaf = leaf.substr(0, dot);
	if (leaf.empty())
		leaf = "audio";
	return leaf;
}

static void
fill_placement(const std::shared_ptr<ARDOUR::Region>& region, EnginePlacement* out)
{
	memset(out, 0, sizeof(*out));
	if (!region)
		return;
	copy_text(out->id, sizeof(out->id), region->id().to_s());
	copy_text(out->name, sizeof(out->name), region->name());
	ARDOUR::samplecnt_t length = region->length().samples();
	ARDOUR::samplepos_t offset = region->start().samples();
	out->length_beats = samples_to_beats((double)length);
	if (out->length_beats < 0.01)
		out->length_beats = 0.01;
	ARDOUR::samplecnt_t sourceLength = offset + length;
	const ARDOUR::SourceList& sources = region->sources();
	int channels = (int)sources.size();
	if (channels < 1)
		channels = 1;
	if (channels > 2)
		channels = 2;
	out->channels = channels;
	for (int c = 0; c < channels; c++) {
		if ((size_t)c >= sources.size() || !sources[(size_t)c])
			continue;
		std::shared_ptr<ARDOUR::AudioSource> audio
			= std::dynamic_pointer_cast<ARDOUR::AudioSource>(sources[(size_t)c]);
		if (audio && audio->readable_length_samples() > sourceLength)
			sourceLength = audio->readable_length_samples();
		std::shared_ptr<ARDOUR::FileSource> file
			= std::dynamic_pointer_cast<ARDOUR::FileSource>(sources[(size_t)c]);
		if (file)
			copy_text(out->path[c], sizeof(out->path[c]), file->path());
	}
	out->source_beats = samples_to_beats((double)sourceLength);
	if (out->source_beats < out->length_beats)
		out->source_beats = out->length_beats;
}

struct EngineImport {
	std::string			path;
	ARDOUR::SourceList	sources;
	// Of a MIDI file: the name of each source, and the first tempo and meter.
	bool				midi = false;
	std::vector<std::string> names;
	double				bpm = 0;
	int					beats = 0;
	int					unit = 0;
};

// The read in progress. The lock keeps it alive while it is looked at.
static std::mutex gImportMu;
static ARDOUR::InterThreadInfo* gImport = NULL;
static std::atomic<bool> gImportStop(false);
static std::atomic<int> gImportReads(0);
// 0..1 of an export, which runs in place of an import.
static std::atomic<float> gExportDone(0.f);
// The share of the bar an import has when it is one step of several.
static std::atomic<float> gPartFrom(0.f);
static std::atomic<float> gPartSize(1.f);

namespace {
struct ImportWatch {
	ImportWatch(ARDOUR::InterThreadInfo* status)
	{
		std::lock_guard<std::mutex> lock(gImportMu);
		gImport = status;
	}
	~ImportWatch()
	{
		std::lock_guard<std::mutex> lock(gImportMu);
		gImport = NULL;
	}
};

struct ImportCount {
	ImportCount() { gImportReads++; }
	~ImportCount() { gImportReads--; }
};
}

float
engine_import_progress()
{
	std::lock_guard<std::mutex> lock(gImportMu);
	return gImport != NULL ? gPartFrom.load()
		+ gPartSize.load() * (float)gImport->progress : gExportDone.load();
}

void
engine_import_cancel()
{
	gImportStop.store(true);
	std::lock_guard<std::mutex> lock(gImportMu);
	if (gImport != NULL)
		gImport->cancel = true;
}

bool
engine_import_cancelled()
{
	return gImportStop.load();
}

void
engine_import_allow()
{
	gImportStop.store(false);
	gPartFrom.store(0.f);
	gPartSize.store(1.f);
	gExportDone.store(0.f);
}

void
engine_import_wait()
{
	while (gImportReads.load() > 0)
		usleep(10000);
}

// The sources of a file that is in the session already. A left half brings
// the right half with it.
static ARDOUR::SourceList
session_sources(ARDOUR::Session* session, const std::string& path)
{
	std::string other;
	size_t dot = path.rfind('.');
	if (dot != std::string::npos && dot >= 2 && path.compare(dot - 2, 2, "%L") == 0) {
		other = path;
		other[dot - 1] = 'R';
	}
	std::shared_ptr<ARDOUR::Source> left;
	std::shared_ptr<ARDOUR::Source> right;
	session->foreach_source([&](std::shared_ptr<ARDOUR::Source> source) {
		std::shared_ptr<ARDOUR::AudioFileSource> file
			= std::dynamic_pointer_cast<ARDOUR::AudioFileSource>(source);
		if (!file || file->empty() || !file->within_session())
			return;
		if (file->path() == path)
			left = source;
		else if (!other.empty() && file->path() == other)
			right = source;
	});
	ARDOUR::SourceList sources;
	if (left && (other.empty() || right)) {
		sources.push_back(left);
		if (right)
			sources.push_back(right);
	}
	return sources;
}

// A track name from a MIDI file, which may be in any encoding, as UTF-8 and
// without what a track name cannot have.
static std::string
midi_part_name(const std::string& raw)
{
	std::string text = raw;
	if (!g_utf8_validate(raw.data(), (gssize)raw.size(), NULL)) {
		text.clear();
		for (size_t i = 0; i < raw.size(); i++) {
			unsigned char c = (unsigned char)raw[i];
			if (c < 0x80)
				text += (char)c;
			else {
				text += (char)(0xc0 | (c >> 6));
				text += (char)(0x80 | (c & 0x3f));
			}
		}
	}
	std::string name;
	size_t count = 0;
	for (const char* at = text.c_str(); *at != '\0' && count < 48;
			at = g_utf8_next_char(at)) {
		gunichar c = g_utf8_get_char(at);
		if (g_unichar_iscntrl(c))
			continue;
		if (c == '/' || c == '\\' || c == ':' || c == '%')
			name += '-';
		else
			name.append(at, (size_t)(g_utf8_next_char(at) - at));
		count++;
	}
	size_t from = name.find_first_not_of(" \t");
	if (from == std::string::npos)
		return "";
	return name.substr(from, name.find_last_not_of(" \t") - from + 1);
}

// The name each track of a MIDI file gives itself, as it is in the file. The
// engine's own reader needs a character table that Kanso OS does not have.
static std::vector<std::string>
midi_track_names(const char* path)
{
	std::vector<std::string> names;
	std::string data;
	try {
		data = Glib::file_get_contents(path);
	} catch (...) {
		return names;
	}
	const unsigned char* d = (const unsigned char*)data.data();
	size_t size = data.size();
	size_t at = 0;
	while (at + 8 <= size) {
		size_t length = ((size_t)d[at + 4] << 24) | ((size_t)d[at + 5] << 16)
			| ((size_t)d[at + 6] << 8) | d[at + 7];
		bool track = memcmp(d + at, "MTrk", 4) == 0;
		at += 8;
		size_t end = length > size - at ? size : at + length;
		if (track) {
			names.push_back("");
			size_t p = at;
			int status = 0;
			auto number = [&]() {
				size_t value = 0;
				for (int i = 0; i < 4 && p < end; i++) {
					unsigned char c = d[p++];
					value = (value << 7) | (c & 0x7f);
					if ((c & 0x80) == 0)
						break;
				}
				return value;
			};
			while (p < end) {
				number();
				if (p >= end)
					break;
				if (d[p] >= 0x80)
					status = d[p++];
				if (status == 0xff) {
					if (p >= end)
						break;
					int kind = d[p++];
					size_t text = number();
					if (text > end - p)
						break;
					if (kind == 3) {
						names.back().assign((const char*)d + p, text);
						break;
					}
					p += text;
				} else if (status == 0xf0 || status == 0xf7) {
					size_t skip = number();
					if (skip > end - p)
						break;
					p += skip;
				} else if (status >= 0x80 && status < 0xf0)
					p += (status & 0xe0) == 0xc0 ? 1 : 2;
				else
					break;
			}
		}
		at = end;
	}
	return names;
}

// Each track of the file becomes one source. NULL when there are no notes.
static EngineImport*
read_midi_file(ARDOUR::Session* session, const char* path)
{
	std::unique_ptr<EngineImport> read(new EngineImport);
	read->path = path;
	read->midi = true;
	std::vector<std::string> names = midi_track_names(path);
	{
		Evoral::SMF file;
		if (file.open(path) != 0) {
			fprintf(stderr, "engine: import failed, not a midi file %s\n", path);
			return NULL;
		}
		if (file.num_tempos() > 0) {
			std::unique_ptr<Evoral::SMF::Tempo> tempo(file.nth_tempo(0));
			if (tempo && tempo->microseconds_per_quarter_note > 0) {
				read->bpm = tempo->tempo();
				read->beats = tempo->numerator;
				read->unit = tempo->denominator;
			}
		}
		fprintf(stderr, "engine: midi file %d tracks, %d tempos, %.2f bpm %d/%d\n",
			(int)file.num_tracks(), file.num_tempos(), read->bpm, read->beats,
			read->unit);
	}
	ARDOUR::ImportStatus status;
	status.paths.push_back(path);
	status.quality = ARDOUR::SrcBest;
	status.freeze = false;
	status.replace_existing_source = false;
	status.split_midi_channels = false;
	status.import_markers = false;
	// "t1", "t2": a name out of the file could be one no file can have.
	status.midi_track_name_source = ARDOUR::SMFTrackNumber;
	status.all_done = false;
	status.current = 0;
	status.total = 1;
	ImportWatch watch(&status);
	if (gImportStop.load())
		return NULL;
	// The import rounds to bars, for which this thread needs the map.
	Temporal::TempoMap::fetch();
	session->import_files(status);
	if (status.cancel)
		return NULL;
	for (auto const& source : status.sources) {
		if (!source || source->empty()
			|| source->type() != ARDOUR::DataType::MIDI)
			continue;
		size_t number = 1;
		if (names.size() > 1 && source->name()[0] == 't')
			number = (size_t)atoi(source->name().c_str() + 1);
		read->sources.push_back(source);
		read->names.push_back(number >= 1 && number <= names.size()
			? midi_part_name(names[number - 1]) : std::string());
	}
	if (read->sources.empty()) {
		fprintf(stderr, "engine: import failed, no notes %s\n", path);
		return NULL;
	}
	return read.release();
}

void
engine_thread_ready()
{
	ensure_pool();
	Temporal::TempoMap::fetch();
}

bool
engine_import_is_midi(const char* path)
{
	return midi_file_path(path);
}

bool
engine_import_tempo(const EngineImport* read, double* bpm, int* beats, int* unit)
{
	if (read == NULL || read->bpm < 20. || read->bpm > 320.)
		return false;
	*bpm = read->bpm;
	bool known = read->beats >= 1 && read->beats <= 12 && (read->unit == 2
		|| read->unit == 4 || read->unit == 8 || read->unit == 16);
	*beats = known ? read->beats : 4;
	*unit = known ? read->unit : 4;
	return true;
}

int
engine_import_place_midi(EngineImport* read, const char* track, double beat,
	std::string* first)
{
	std::unique_ptr<EngineImport> held(read);
	ARDOUR::Session* session = borrow_session();
	if (read == NULL || !read->midi || !engine_ok() || session == NULL)
		return 0;
	ensure_pool();
	int placed = 0;
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::use();
		Temporal::Beats at = map->quarters_at_sample(
			beat_samples(map, beat < 0 ? 0 : beat));
		std::shared_ptr<ARDOUR::PluginInfo> synth
			= instrument_named("ACE Reasonable Synth");
		std::string leaf = midi_part_name(import_leaf(read->path.c_str()));
		for (size_t i = 0; i < read->sources.size(); i++) {
			std::string name = read->names[i];
			if (name.empty())
				name = leaf;
			std::shared_ptr<ARDOUR::Track> lane;
			if (i == 0 && track != NULL && track[0] != '\0')
				lane = std::dynamic_pointer_cast<ARDOUR::MidiTrack>(
					route_named(session, track));
			if (!lane) {
				std::shared_ptr<ARDOUR::RouteGroup> group;
				std::list<std::shared_ptr<ARDOUR::MidiTrack> > made
					= session->new_midi_track(
						ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
						ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
						true, synth, NULL, group, 1, name,
						ARDOUR::PresentationInfo::max_order,
						ARDOUR::Normal, false);
				if (made.empty() || !made.front())
					break;
				lane = made.front();
			}
			if (!lane->playlist())
				continue;
			// To the end of the bar the last note is in.
			Temporal::Beats length = read->sources[i]->length().beats();
			double bar = map->meter_at(Temporal::timepos_t(at)).divisions_per_bar()
				* 4.0 / map->meter_at(Temporal::timepos_t(at)).note_value();
			double beats = Temporal::DoubleableBeats(length).to_double();
			length = Temporal::Beats::from_double(
				std::max(1.0, ceil(beats / bar - 0.001)) * bar);
			PBD::PropertyList plist;
			plist.add(ARDOUR::Properties::start,
				Temporal::timepos_t(Temporal::Beats()));
			plist.add(ARDOUR::Properties::length, Temporal::timecnt_t(length,
				Temporal::timepos_t(Temporal::Beats())));
			plist.add(ARDOUR::Properties::name, name);
			plist.add(ARDOUR::Properties::layer, 0);
			plist.add(ARDOUR::Properties::whole_file, false);
			plist.add(ARDOUR::Properties::opaque, true);
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::create(read->sources[i], plist);
			if (!region)
				continue;
			lane->playlist()->add_region(region, Temporal::timepos_t(at), 1,
				false);
			if (placed++ == 0 && first != NULL)
				*first = lane->name();
			fprintf(stderr, "engine: import midi %s on %s %.2f beats\n",
				name.c_str(), lane->name().c_str(), beats);
		}
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: import failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: import failed\n");
	}
	return placed;
}

EngineImport*
engine_import_read(const char* path)
{
	static std::mutex one;
	ImportCount count;
	std::lock_guard<std::mutex> only(one);
	if (path == NULL || path[0] == '\0' || gImportStop.load() || !engine_ok()) {
		fprintf(stderr, "engine: import refused\n");
		return NULL;
	}
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return NULL;
	try {
		if (midi_file_path(path))
			return read_midi_file(session, path);
		ARDOUR::SourceList here = session_sources(session, path);
		if (!here.empty()) {
			EngineImport* read = new EngineImport;
			read->path = path;
			size_t half = read->path.rfind("%L.");
			if (here.size() == 2 && half != std::string::npos)
				read->path.erase(half, 2);
			read->sources = here;
			return read;
		}

		ARDOUR::ImportStatus status;
		status.paths.push_back(path);
		status.quality = ARDOUR::SrcBest;
		status.freeze = false;
		status.replace_existing_source = false;
		status.split_midi_channels = false;
		status.import_markers = false;
		status.midi_track_name_source = ARDOUR::SMFTrackName;
		status.all_done = false;
		status.current = 0;
		status.total = 1;
		// Tells progress and cancel where to look, and takes it back before
		// status goes away.
		ImportWatch watch(&status);
		if (gImportStop.load())
			return NULL;
		session->import_files(status);
		if (status.cancel || status.sources.empty()) {
			fprintf(stderr, "engine: import failed %s\n", path);
			return NULL;
		}

		ARDOUR::SourceList sources;
		for (auto const& source : status.sources) {
			if (!source || source->empty())
				continue;
			if (source->type() != ARDOUR::DataType::AUDIO)
				continue;
			sources.push_back(source);
		}
		if (sources.empty()) {
			fprintf(stderr, "engine: import failed %s\n", path);
			return NULL;
		}

		EngineImport* read = new EngineImport;
		read->path = path;
		read->sources = sources;
		return read;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: import failed %s\n", error.what());
		return NULL;
	} catch (...) {
		fprintf(stderr, "engine: import failed\n");
		return NULL;
	}
}

void
engine_import_paths(const EngineImport* read, std::string* a, std::string* b)
{
	std::string* out[] = { a, b };
	for (size_t i = 0; i < 2; i++) {
		out[i]->clear();
		if (read == NULL || i >= read->sources.size())
			continue;
		std::shared_ptr<ARDOUR::FileSource> file
			= std::dynamic_pointer_cast<ARDOUR::FileSource>(read->sources[i]);
		if (file)
			*out[i] = file->path();
	}
}

bool
engine_import_place(EngineImport* read, const char* track, double beat,
	EnginePlacement* out)
{
	std::unique_ptr<EngineImport> held(read);
	if (out != NULL)
		memset(out, 0, sizeof(*out));
	if (read == NULL || track == NULL || track[0] == '\0' || out == NULL
		|| !engine_ok())
		return false;
	const char* path = read->path.c_str();
	const ARDOUR::SourceList& sources = read->sources;
	ensure_pool();
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return false;
	try {
		std::shared_ptr<ARDOUR::Playlist> playlist = playlist_named(session, track);
		if (!playlist) {
			fprintf(stderr, "engine: import refused %s\n", track);
			return false;
		}
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		if (!map) {
			fprintf(stderr, "engine: import failed %s\n", path);
			return false;
		}
		if (beat < 0)
			beat = 0;
		ARDOUR::samplepos_t position = beat_samples(map, beat);

		std::set<std::string> before;
		std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
		if (listed) {
			for (auto const& item : *listed) {
				if (item)
					before.insert(item->id().to_s());
			}
		}

		std::string regionName = import_leaf(path);
		int bump = 1;
		while (ARDOUR::RegionFactory::region_by_name(regionName)) {
			regionName = import_leaf(path) + "." + std::to_string(bump);
			bump++;
		}

		PBD::PropertyList plist;
		plist.add(ARDOUR::Properties::start, Temporal::timepos_t(Temporal::AudioTime));
		plist.add(ARDOUR::Properties::length, sources[0]->length());
		plist.add(ARDOUR::Properties::name, regionName);
		plist.add(ARDOUR::Properties::layer, 0);
		plist.add(ARDOUR::Properties::whole_file, true);
		plist.add(ARDOUR::Properties::external, true);
		plist.add(ARDOUR::Properties::opaque, true);
		std::shared_ptr<ARDOUR::Region> whole
			= ARDOUR::RegionFactory::create(sources, plist);
		if (!whole) {
			fprintf(stderr, "engine: import failed %s\n", path);
			return false;
		}
		playlist->add_region(whole, Temporal::timepos_t(position), 1, false);

		std::shared_ptr<ARDOUR::Region> placed;
		listed = playlist->region_list();
		if (listed) {
			for (auto const& item : *listed) {
				if (!item || item->whole_file())
					continue;
				if (before.find(item->id().to_s()) != before.end())
					continue;
				placed = item;
			}
		}
		if (!placed) {
			fprintf(stderr, "engine: import missed %s\n", path);
			return false;
		}
		fill_placement(placed, out);
		fprintf(stderr, "engine: import %s %s %s\n",
			out->name, track, out->id);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: import failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: import failed\n");
		return false;
	}
}

bool
engine_combine_regions(const std::vector<std::string>& ids, EnginePlacement* out)
{
	if (out != NULL)
		memset(out, 0, sizeof(*out));
	if (ids.size() < 2 || out == NULL || !engine_ok()
		|| borrow_session() == NULL) {
		fprintf(stderr, "engine: combine refused\n");
		return false;
	}
	ensure_pool();
	try {
		ARDOUR::RegionList list;
		std::shared_ptr<ARDOUR::Playlist> playlist;
		for (size_t i = 0; i < ids.size(); i++) {
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::region_by_id(PBD::ID(ids[i]));
			if (region && i == 0)
				playlist = region->playlist();
			if (!region || !playlist || region->playlist() != playlist
				|| playlist->data_type() != ARDOUR::DataType::AUDIO) {
				fprintf(stderr, "engine: combine refused\n");
				return false;
			}
			list.push_back(region);
		}
		// Region math calls TempoMap::use(), which asserts unless this
		// thread has fetched the map.
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::Region> born = playlist->combine(list,
			std::shared_ptr<ARDOUR::Track>());
		if (!born) {
			fprintf(stderr, "engine: combine failed\n");
			return false;
		}
		fill_placement(born, out);
		fprintf(stderr, "engine: combine %d into %s\n", (int)ids.size(),
			born->name().c_str());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: combine failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: combine failed\n");
	}
	return false;
}

static ARDOUR::PresentationInfo::order_t
route_order(ARDOUR::Session* session, int position, const char* relative)
{
	ARDOUR::PresentationInfo::order_t order = ARDOUR::PresentationInfo::max_order;
	if (position == 0)
		return 0;
	if (position != 1 && position != 2)
		return order;
	std::shared_ptr<ARDOUR::Route> anchor = route_named(session,
		relative != NULL ? relative : "");
	if (!anchor)
		return order;
	order = anchor->presentation_info().order();
	if (position == 2 && order < ARDOUR::PresentationInfo::max_order)
		order = order + 1;
	return order;
}

static bool
take_instrument(const EnginePlug* want, ARDOUR::Session* session,
	std::shared_ptr<ARDOUR::PluginInfo>* out)
{
	out->reset();
	if (want == NULL)
		return true;
	try {
		*out = find_plug(*want);
		// The session looks at the channels before it loads the plug-in. One from
		// a file has to be loaded once to know them.
		if (*out && (*out)->creator == "VST3") {
			std::shared_ptr<ARDOUR::Plugin> plug = (*out)->load(*session);
			if (plug) {
				(*out)->n_inputs = plug->input_streams();
				(*out)->n_outputs = plug->output_streams();
			} else
				out->reset();
		}
	} catch (...) {
		out->reset();
	}
	if (!*out) {
		fprintf(stderr, "engine: instrument %s unknown\n", want->name);
		return false;
	}
	return true;
}

bool
engine_add_audio_route(const char* name, int channels, int count, int bus,
	int position, const char* relative)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	if (channels < 1)
		channels = 2;
	if (channels > 2)
		channels = 2;
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	ensure_pool();
	ARDOUR::Session* session = NULL;
	{
		std::lock_guard<std::mutex> lock(gMu);
		if (gPhase.load() != kReady || gSession == NULL) {
			fprintf(stderr, "engine: route refused\n");
			return false;
		}
		session = gSession;
	}
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::PresentationInfo::order_t order = route_order(session,
			position, relative);
		std::shared_ptr<ARDOUR::RouteGroup> group;
		std::string made;
		if (bus) {
			ARDOUR::RouteList routes = session->new_audio_route(channels,
				channels, group, (uint32_t)count, name,
				ARDOUR::PresentationInfo::AudioBus, order);
			if (routes.empty() || !routes.front()) {
				fprintf(stderr, "engine: route failed\n");
				return false;
			}
			made = routes.front()->name();
			fprintf(stderr, "engine: route %s bus\n", made.c_str());
		} else {
			ARDOUR::AudioTrackList tracks = session->new_audio_track(channels,
				channels, group, (uint32_t)count, name, order, ARDOUR::Normal,
				false, false);
			if (tracks.empty() || !tracks.front()) {
				fprintf(stderr, "engine: route failed\n");
				return false;
			}
			made = tracks.front()->name();
			fprintf(stderr, "engine: route %s track\n", made.c_str());
		}
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route failed\n");
		return false;
	}
}

// The audio thread tells a track about its cables a little later than they
// are pulled. A track deleted before that is a crash, so wait a few rounds.
static void
let_go(ARDOUR::Session* session, std::shared_ptr<ARDOUR::Route>& route)
{
	ARDOUR::AudioEngine& engine = session->engine();
	if (engine.running()) {
		ARDOUR::samplecnt_t until = engine.processed_samples()
			+ 4 * (ARDOUR::samplecnt_t)engine.samples_per_cycle();
		for (int i = 0; i < 300 && engine.processed_samples() < until; i++)
			usleep(1000);
	}
	route.reset();
}

// Keeps the links of one track that begin or end at the one being removed.
static void
note_links(ARDOUR::Session* session,
	const std::shared_ptr<ARDOUR::Route>& route, int removed)
{
	GoneLink link;
	link.from = stripable_key(route->id().to_s());
	std::shared_ptr<ARDOUR::InternalSend> sends[2];
	fill_aux_sends(route, sends, 2);
	for (int slot = 0; slot < 2; slot++) {
		if (!sends[slot] || !sends[slot]->target_route())
			continue;
		link.to = stripable_key(sends[slot]->target_route()->id().to_s());
		link.vca = false;
		link.gain = (float)sends[slot]->gain_control()->get_value();
		if (link.from == removed || link.to == removed)
			gGoneLinks.push_back(link);
	}
	link.vca = false;
	link.gain = 1;
	for (uint32_t i = 0; std::shared_ptr<ARDOUR::Processor> proc
			= route->nth_plugin(i); i++) {
		std::shared_ptr<ARDOUR::Route> source = side_source(session,
			std::dynamic_pointer_cast<ARDOUR::PluginInsert>(proc));
		if (!source)
			continue;
		link.to = stripable_key(source->id().to_s());
		link.side = proc->name();
		if (link.from == removed || link.to == removed)
			gGoneLinks.push_back(link);
	}
	link.side.clear();
	ARDOUR::VCAList vcas = session->vca_manager().vcas();
	for (auto const& vca : vcas) {
		link.to = stripable_key(vca->id().to_s());
		link.vca = true;
		link.gain = 1;
		if ((link.from == removed || link.to == removed)
			&& route->assigned_to(&session->vca_manager(), vca))
			gGoneLinks.push_back(link);
	}
}

// Makes the kept links whose two ends are both there.
static void
restore_links(ARDOUR::Session* session)
{
	std::map<int, std::shared_ptr<ARDOUR::Route> > routes;
	std::map<int, std::shared_ptr<ARDOUR::VCA> > vcas;
	std::shared_ptr<ARDOUR::RouteList const> all = session->get_routes();
	for (auto const& route : *all)
		routes[stripable_key(route->id().to_s())] = route;
	ARDOUR::VCAList masters = session->vca_manager().vcas();
	for (auto const& vca : masters)
		vcas[stripable_key(vca->id().to_s())] = vca;
	std::vector<GoneLink> later;
	for (size_t i = 0; i < gGoneLinks.size(); i++) {
		const GoneLink& link = gGoneLinks[i];
		if (routes.count(link.from) == 0
			|| (link.vca ? vcas.count(link.to) : routes.count(link.to)) == 0) {
			later.push_back(link);
			continue;
		}
		std::shared_ptr<ARDOUR::Route> from = routes[link.from];
		if (link.vca) {
			if (!from->assigned_to(&session->vca_manager(), vcas[link.to]))
				from->assign(vcas[link.to]);
			continue;
		}
		std::shared_ptr<ARDOUR::Route> to = routes[link.to];
		if (!link.side.empty()) {
			for (uint32_t n = 0; std::shared_ptr<ARDOUR::Processor> proc
					= from->nth_plugin(n); n++) {
				std::shared_ptr<ARDOUR::PluginInsert> insert
					= std::dynamic_pointer_cast<ARDOUR::PluginInsert>(proc);
				if (proc->name() == link.side && side_source(session, insert) != to)
					connect_side_input(from, insert, to);
			}
			continue;
		}
		std::shared_ptr<ARDOUR::InternalSend> sends[2];
		fill_aux_sends(from, sends, 2);
		bool there = false;
		for (int slot = 0; slot < 2; slot++)
			there = there || (sends[slot] && sends[slot]->target_route() == to);
		if (there)
			continue;
		session->add_internal_send(to,
			from->before_processor_for_placement(ARDOUR::PreFader), from);
		fill_aux_sends(from, sends, 2);
		for (int slot = 0; slot < 2; slot++) {
			if (sends[slot] && sends[slot]->target_route() == to)
				sends[slot]->gain_control()->set_value(link.gain,
					PBD::Controllable::NoGroup);
		}
	}
	gGoneLinks.swap(later);
}

// The state of a removed track names the tracks it sends to by their old
// ids. One that was made anew has another id, one that is gone has none.
static void
point_sends(ARDOUR::Session* session, XMLNode& state)
{
	std::map<int, std::string> ids;
	std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
	for (auto const& route : *routes) {
		std::string id = route->id().to_s();
		ids[stripable_key(id)] = id;
	}
	XMLNodeList nodes = state.children();
	for (XMLNode* node : nodes) {
		std::string target;
		if (node->name() != "Processor" || !node->get_property("target", target))
			continue;
		std::map<int, std::string>::iterator found
			= ids.find(stripable_key(target));
		if (found != ids.end())
			node->set_property("target", found->second);
		else
			state.remove_node_and_delete("Processor", "target", target);
	}
}

static void
remove_stripable(ARDOUR::Session* session,
	std::shared_ptr<ARDOUR::Route> route, std::shared_ptr<ARDOUR::VCA> vca)
{
	std::string id = vca ? vca->id().to_s() : route->id().to_s();
	GoneTrack& gone = gGone[stripable_key(id)];
	gone = GoneTrack();
	gone.id = id;
	gone.vca = vca != NULL;
	gone.gain = 1;
	gone.mute = 0;
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	gone.armed = track && track->rec_enable_control()->get_value() != 0;
	gone.solo = route && route->solo_control()->self_soloed();
	track.reset();
	int key = stripable_key(id);
	{
		std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
		for (auto const& other : *routes)
			note_links(session, other, key);
	}
	if (vca) {
		gone.gain = vca->gain_control()->get_value();
		gone.mute = vca->mute_control()->get_value();
		gone.state.reset(new XMLNode("VCA"));
		session->vca_manager().remove_vca(vca);
		return;
	}
	gone.state.reset(&route->get_state());
	drop_bound_inserts(route->name().c_str());
	session->remove_route(route);
	let_go(session, route);
}

// The audio thread arms or solos a track, a moment after it is asked to.
static bool
wait_for(const std::shared_ptr<ARDOUR::AutomationControl>& control, bool on)
{
	for (int i = 0; i < 300; i++) {
		if ((control->get_value() != 0) == on)
			return true;
		usleep(1000);
	}
	return false;
}

// The engine does not rename a track that is armed, so disarm it meanwhile.
static bool
put_name(const std::shared_ptr<ARDOUR::Stripable>& row, const std::string& name)
{
	if (row->name() == name)
		return true;
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(row);
	bool armed = track && track->rec_enable_control()->get_value() != 0;
	if (armed) {
		track->rec_enable_control()->set_value(0, PBD::Controllable::NoGroup);
		wait_for(track->rec_enable_control(), false);
	}
	row->set_name(name);
	if (armed) {
		track->rec_enable_control()->set_value(1, PBD::Controllable::NoGroup);
		wait_for(track->rec_enable_control(), true);
	}
	if (row->name() == name)
		return true;
	fprintf(stderr, "engine: route name failed %s\n", name.c_str());
	return false;
}

static bool
bring_back(ARDOUR::Session* session, int key, const std::string& name)
{
	std::map<int, GoneTrack>::iterator found = gGone.find(key);
	if (found == gGone.end() || !found->second.state)
		return false;
	GoneTrack& gone = found->second;
	std::shared_ptr<ARDOUR::Route> route;
	std::shared_ptr<ARDOUR::VCA> vca;
	if (gone.vca) {
		ARDOUR::VCAList made = session->vca_manager().create_vca(1, name);
		if (made.empty())
			return false;
		vca = made.front();
		vca->gain_control()->set_value(gone.gain, PBD::Controllable::NoGroup);
		vca->mute_control()->set_value(gone.mute, PBD::Controllable::NoGroup);
		gKeys[vca->id().to_s()] = key;
	} else {
		XMLNode state(*gone.state);
		state.set_property("version", PBD::Stateful::current_state_version);
		state.set_property("name", name);
		point_sends(session, state);
		// Its own name again, not the next free one.
		state.set_property("definitely-add-number", false);
		ARDOUR::RouteList made = session->new_route_from_template(1,
			ARDOUR::PresentationInfo::max_order, state, std::string(),
			ARDOUR::SharePlaylist);
		if (made.empty())
			return false;
		route = made.front();
		gKeys[route->id().to_s()] = key;
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		if (track && gone.armed)
			wait_for(track->rec_enable_control(), true);
		// The engine does not give "Drums" out while there is a "Drums 1".
		put_name(route, name);
		// The state has the solo button, but the engine leaves it off.
		if (gone.solo) {
			route->solo_control()->set_value(1, PBD::Controllable::NoGroup);
			wait_for(route->solo_control(), true);
		}
		// Its playlists follow it, also those it was not using.
		std::vector<std::shared_ptr<ARDOUR::Playlist> > lists;
		session->playlists()->get(lists);
		PBD::ID was(gone.id);
		for (auto const& list : lists) {
			if (list->get_orig_track_id() == was)
				list->set_orig_track_id(route->id());
			if (list->shared_with(was))
				list->unshare_with(was);
			if (list->shared_with(route->id()))
				list->unshare_with(route->id());
		}
	}
	gGone.erase(found);
	fprintf(stderr, "engine: route %s back\n", name.c_str());
	return true;
}

void
engine_put_back_tracks(const Song& song)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL)
		return;
	ensure_pool();
	Temporal::TempoMap::fetch();
	std::set<int> wanted;
	for (size_t i = 0; i < song.tracks.size(); i++)
		wanted.insert(song.tracks[i].key);
	try {
		std::map<int, std::shared_ptr<ARDOUR::Stripable> > live;
		std::vector<std::shared_ptr<ARDOUR::Route> > spare;
		std::shared_ptr<ARDOUR::RouteList const> routes
			= session->get_routes();
		for (auto const& route : *routes) {
			if (route->is_master() || route->is_auditioner()
				|| route->is_monitor() || !arrange_route(route, NULL, NULL))
				continue;
			int key = stripable_key(route->id().to_s());
			if (wanted.count(key) != 0)
				live[key] = route;
			else
				spare.push_back(route);
		}
		routes.reset();
		gInserts.clear();
		while (!spare.empty()) {
			std::shared_ptr<ARDOUR::Route> route = spare.back();
			spare.pop_back();
			remove_stripable(session, std::move(route),
				std::shared_ptr<ARDOUR::VCA>());
		}
		ARDOUR::VCAList vcas = session->vca_manager().vcas();
		for (auto const& vca : vcas) {
			int key = stripable_key(vca->id().to_s());
			if (wanted.count(key) != 0) {
				live[key] = vca;
				continue;
			}
			remove_stripable(session, std::shared_ptr<ARDOUR::Route>(), vca);
		}
		for (size_t i = 0; i < song.tracks.size(); i++) {
			const Track& track = song.tracks[i];
			std::string name = track.name.String();
			if (live.count(track.key) == 0)
				bring_back(session, track.key, name);
			else
				put_name(live[track.key], name);
			if (track.playlist.Length() == 0)
				continue;
			std::shared_ptr<ARDOUR::Playlist> list
				= session->playlists()->by_id(
					PBD::ID(std::string(track.playlist.String())));
			if (list && list->name() != track.playlistName.String())
				list->set_name(track.playlistName.String());
		}
		restore_links(session);
		sync_track_order(session, song);
		collect_arrangement(session, gRate);
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: tracks back failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: tracks back failed\n");
	}
}

bool
engine_remove_route(const char* name)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (name == NULL || name[0] == '\0' || session == NULL) {
		fprintf(stderr, "engine: route remove refused\n");
		return false;
	}
	ensure_pool();
	Temporal::TempoMap::fetch();
	try {
		std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
		std::shared_ptr<ARDOUR::VCA> vca;
		if (!route)
			vca = session->vca_manager().vca_by_name(name);
		if (!route && !vca) {
			fprintf(stderr, "engine: route remove refused %s\n", name);
			return false;
		}
		remove_stripable(session, std::move(route), vca);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: route %s remove\n", name);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route remove failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route remove failed\n");
		return false;
	}
}

bool
engine_rename_route(const char* name, const char* now)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL || name == NULL || now == NULL || now[0] == '\0')
		return false;
	ensure_pool();
	Temporal::TempoMap::fetch();
	std::shared_ptr<ARDOUR::Stripable> row = route_named(session, name);
	if (!row)
		row = session->vca_manager().vca_by_name(name);
	if (!row || route_named(session, now)
		|| session->vca_manager().vca_by_name(now)
		|| !session->io_name_is_legal(now))
		return false;
	try {
		if (!put_name(row, now)) {
			put_name(row, name);
			return false;
		}
		drop_bound_inserts(name);
	} catch (...) {
		return false;
	}
	session->set_dirty();
	collect_arrangement(session, gRate);
	fprintf(stderr, "engine: route %s is now %s\n", name, now);
	return true;
}

static ARDOUR::Session*
ready_session()
{
	std::lock_guard<std::mutex> lock(gMu);
	if (gPhase.load() != kReady || gSession == NULL)
		return NULL;
	return gSession;
}

// The slot-th named plugin insert, matching take_route_inserts.
static std::shared_ptr<ARDOUR::PluginInsert>
insert_at_slot(const std::shared_ptr<ARDOUR::Route>& route, int slot)
{
	std::shared_ptr<ARDOUR::PluginInsert> found;
	if (!route || slot < 0 || slot > 3)
		return found;
	int seen = 0;
	route->foreach_processor([&](std::weak_ptr<ARDOUR::Processor> weak) {
		if (found || seen > slot)
			return;
		std::shared_ptr<ARDOUR::PluginInsert> insert
			= std::dynamic_pointer_cast<ARDOUR::PluginInsert>(weak.lock());
		if (!insert || !insert->plugin())
			return;
		const char* name = insert->plugin()->name();
		if (name == NULL || name[0] == '\0')
			return;
		if (seen == slot)
			found = insert;
		seen++;
	});
	return found;
}

// One input control on one plugin insert. create adds the automation
// control when a point is about to be written.
static bool
plugin_lane(const std::shared_ptr<ARDOUR::Route>& route, int slot, int param,
	PlugLane* out, bool create)
{
	if (!route || out == NULL || param < 0)
		return false;
	std::shared_ptr<ARDOUR::PluginInsert> insert = insert_at_slot(route, slot);
	if (!insert)
		return false;
	uint32_t id = 0;
	ARDOUR::ParameterDescriptor desc;
	if (!input_control(insert->plugin(), param, &id, &desc))
		return false;
	Evoral::Parameter which(ARDOUR::PluginAutomation, 0, id);
	std::shared_ptr<ARDOUR::AutomationControl> control = create
		? insert->automation_control(which, true)
		: insert->automation_control(which);
	if (!control || !control->alist())
		return false;
	out->control = control;
	out->desc = desc;
	return true;
}

static int
auto_points(const Song& song, int track, int kind, int slot, int param)
{
	AutoLane lane;
	lane.kind = kind;
	lane.slot = slot;
	lane.param = param;
	int count = 0;
	for (size_t i = 0; i < song.autos.size(); i++) {
		if (song.autos[i].Matches(track, lane))
			count++;
	}
	return count;
}

static void
sync_automation(const Song& song)
{
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return;
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return;
	for (int t = 0; t < (int)song.tracks.size(); t++) {
		std::shared_ptr<ARDOUR::Route> route = route_named(session,
			song.tracks[(size_t)t].name.String());
		if (!route)
			continue;
		std::shared_ptr<ARDOUR::AutomationControl> controls[2];
		controls[0] = route->gain_control();
		controls[1] = route->pan_azimuth_control();
		for (int kind = 0; kind < 2; kind++) {
			if (!controls[kind] || !controls[kind]->alist())
				continue;
			std::shared_ptr<ARDOUR::AutomationList> list = controls[kind]->alist();
			int count = auto_points(song, t, kind, 0, 0);
			if (count < 2) {
				if (controls[kind]->automation_state() != ARDOUR::Play)
					continue;
				list->clear();
				double manual = controls[kind]->get_value();
				if (kind == 0)
					manual = gain_from_fader(song.tracks[(size_t)t].fader);
				else {
					manual = ((double)song.tracks[(size_t)t].pan + 1.0) / 2.0;
				}
				list->add(Temporal::timepos_t((ARDOUR::samplepos_t)0), manual,
					false, false);
				controls[kind]->set_value(manual, PBD::Controllable::NoGroup);
				controls[kind]->set_automation_state(ARDOUR::Off);
				fprintf(stderr, "engine: auto %s %s off\n",
					route->name().c_str(), kind == 0 ? "gain" : "pan");
				continue;
			}
			list->clear();
			for (size_t i = 0; i < song.autos.size(); i++) {
				const AutoPoint& point = song.autos[i];
				if (point.track != t || point.kind != kind)
					continue;
				double value = point.value;
				if (kind == 0)
					value = gain_from_fader(point.value);
				else
					value = ((double)point.value + 1.0) / 2.0;
				ARDOUR::samplepos_t when = beat_samples(map, point.beat);
				list->add(Temporal::timepos_t(when), value, false, false);
			}
			controls[kind]->set_automation_state(ARDOUR::Play);
			fprintf(stderr, "engine: auto %s %s %d\n",
				route->name().c_str(), kind == 0 ? "gain" : "pan", count);
		}
		for (int slot = 0; slot < 4; slot++) {
			for (int param = 0; param < 3; param++) {
				int plugCount = auto_points(song, t, 2, slot, param);
				PlugLane plug;
				if (!plugin_lane(route, slot, param, &plug, plugCount >= 2)) {
					if (plugCount >= 2)
						fprintf(stderr, "engine: auto %s plugin none\n",
							route->name().c_str());
					continue;
				}
				std::shared_ptr<ARDOUR::AutomationList> list
					= plug.control->alist();
				if (plugCount < 2) {
					if (plug.control->automation_state() != ARDOUR::Play)
						continue;
					list->clear();
					float norm = song.tracks[(size_t)t].knob[slot][param];
					if (norm < 0.f)
						norm = 0.f;
					if (norm > 1.f)
						norm = 1.f;
					double manual = plug.desc.from_interface(norm);
					list->add(Temporal::timepos_t((ARDOUR::samplepos_t)0), manual,
						false, false);
					plug.control->set_value(manual, PBD::Controllable::NoGroup);
					plug.control->set_automation_state(ARDOUR::Off);
					fprintf(stderr, "engine: auto %s plugin off\n",
						route->name().c_str());
					continue;
				}
				list->clear();
				for (size_t i = 0; i < song.autos.size(); i++) {
					const AutoPoint& point = song.autos[i];
					if (point.track != t || point.kind != 2
						|| point.slot != slot || point.param != param)
						continue;
					float norm = point.value;
					if (norm < 0.f)
						norm = 0.f;
					if (norm > 1.f)
						norm = 1.f;
					double stored = plug.desc.from_interface(norm);
					ARDOUR::samplepos_t when = beat_samples(map, point.beat);
					list->add(Temporal::timepos_t(when), stored, false, false);
				}
				plug.control->set_automation_state(ARDOUR::Play);
				fprintf(stderr, "engine: auto %s plugin %d slot %d param %d\n",
					route->name().c_str(), plugCount, slot, param);
			}
		}
	}
}

int
engine_note_count()
{
	return (int)gNotes.size();
}

bool
engine_note(int index, EngineNote* out)
{
	if (out == NULL || index < 0 || index >= (int)gNotes.size())
		return false;
	*out = gNotes[(size_t)index];
	return true;
}

int
engine_auto_count()
{
	return (int)gAutos.size();
}

bool
engine_auto(int index, EngineAuto* out)
{
	if (out == NULL || index < 0 || index >= (int)gAutos.size())
		return false;
	*out = gAutos[(size_t)index];
	return true;
}

bool
engine_recording()
{
	return gRecording.load() != 0;
}

bool
engine_begin_record(int lead, double beat)
{
	if (!engine_ok())
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		if (lead == 1)
			session->request_count_in_record();
		else if (lead == 2) {
			Temporal::TempoMap::fetch();
			ARDOUR::samplepos_t at = beat_samples(Temporal::TempoMap::read(),
				beat);
			session->request_preroll_record_trim(at,
				session->preroll_samples(at));
		} else
			session->maybe_enable_record(false);
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: record failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: record failed\n");
		return false;
	}
	gTakeReady.store(0);
	gTakeLink.disconnect();
	session->RecordPassCompleted.connect_same_thread(gTakeLink,
		[]() { gTakeReady.store(1); });
	gRecorded.store(0);
	gRecording.store(1);
	if (lead == 0)
		engine_roll();
	fprintf(stderr, "engine: record roll\n");
	return true;
}

void
engine_forget_capture()
{
	ARDOUR::Session* session = engine_ok() ? ready_session() : NULL;
	if (session == NULL || !session->transport_rolling())
		return;
	ensure_pool();
	session->request_stop(true, false, ARDOUR::TRS_UI);
	for (int i = 0; i < 50 && session->transport_rolling(); i++)
		usleep(10000);
	session->disable_record(false, true);
	gRecording.store(0);
	gRecorded.store(0);
	fprintf(stderr, "engine: capture dropped\n");
}

int
engine_record_finished()
{
	if (gRecorded.exchange(0) == 0)
		return 0;
	// A slow disk can take a while. An empty take and one made in a loop send
	// no word, so look only a little longer once the engine stands still.
	ARDOUR::Session* taken = ready_session();
	int still = 0;
	for (int i = 0; i < 1000 && gTakeReady.load() == 0 && still < 100; i++) {
		usleep(10000);
		if (taken == NULL || taken->transport_stopped())
			still++;
	}
	fprintf(stderr, "engine: take %s\n",
		gTakeReady.load() != 0 ? "ready" : "without word");
	ARDOUR::Session* session = ready_session();
	if (session != NULL) {
		try {
			collect_arrangement(session, gRate);
		} catch (...) {
			fprintf(stderr, "engine: record reload failed\n");
		}
	}
	fprintf(stderr, "engine: record region %d\n", (int)gRegions.size());
	return 1;
}

static const double kPi = 3.141592653589793;

// The MIDI clips of a track, the top one first.
static std::vector<std::shared_ptr<ARDOUR::MidiRegion> >
midi_regions_on(const std::shared_ptr<ARDOUR::Track>& track)
{
	std::vector<std::shared_ptr<ARDOUR::MidiRegion> > found;
	std::shared_ptr<ARDOUR::Playlist> playlist = track->playlist();
	std::shared_ptr<ARDOUR::RegionList> listed = playlist
		? playlist->region_list() : std::shared_ptr<ARDOUR::RegionList>();
	if (!listed)
		return found;
	for (auto const& region : *listed) {
		if (!region || region->whole_file())
			continue;
		std::shared_ptr<ARDOUR::MidiRegion> midi
			= std::dynamic_pointer_cast<ARDOUR::MidiRegion>(region);
		if (midi && midi->model())
			found.push_back(midi);
	}
	std::stable_sort(found.begin(), found.end(),
		[](const std::shared_ptr<ARDOUR::MidiRegion>& a,
			const std::shared_ptr<ARDOUR::MidiRegion>& b) {
			return a->layer() > b->layer();
		});
	return found;
}

static std::shared_ptr<ARDOUR::MidiRegion>
new_midi_region(ARDOUR::Session* session,
	const std::shared_ptr<ARDOUR::Track>& track, double at, double beats)
{
	Temporal::TempoMap::fetch();
	std::shared_ptr<ARDOUR::MidiSource> src
		= session->create_midi_source_by_stealing_name(track);
	if (!src)
		return std::shared_ptr<ARDOUR::MidiRegion>();
	Temporal::Beats zero;
	Temporal::timecnt_t length(Temporal::Beats::from_double(beats));
	PBD::PropertyList whole;
	whole.add(ARDOUR::Properties::start, Temporal::timepos_t(zero));
	whole.add(ARDOUR::Properties::length, length);
	whole.add(ARDOUR::Properties::automatic, true);
	whole.add(ARDOUR::Properties::whole_file, true);
	whole.add(ARDOUR::Properties::name, src->name());
	whole.add(ARDOUR::Properties::opaque, true);
	std::shared_ptr<ARDOUR::Region> region
		= ARDOUR::RegionFactory::create(src, whole);
	if (!region)
		return std::shared_ptr<ARDOUR::MidiRegion>();
	PBD::PropertyList use;
	use.add(ARDOUR::Properties::name, region->name());
	region = ARDOUR::RegionFactory::create(region, use);
	if (!region)
		return std::shared_ptr<ARDOUR::MidiRegion>();
	Temporal::timepos_t place(Temporal::Beats::from_double(at));
	region->set_position(place);
	track->playlist()->add_region(region, place, 1.f, false);
	return std::dynamic_pointer_cast<ARDOUR::MidiRegion>(region);
}

// The clip that takes a note at this place. The clip there, or the one
// before it, grows to hold the note. It never grows over the next clip or
// over notes it hides; an empty place like that gets a clip of its own.
static std::shared_ptr<ARDOUR::MidiRegion>
midi_region_for(ARDOUR::Session* session,
	const std::shared_ptr<ARDOUR::Track>& track, double start, double length)
{
	std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
		= midi_regions_on(track);
	std::shared_ptr<ARDOUR::MidiRegion> found;
	double foundEnd = 0;
	double next = 1.0e9;
	bool inside = false;
	for (size_t i = 0; i < regions.size(); i++) {
		double from = beats_of(regions[i]->position().beats());
		double to = from + beats_of(regions[i]->length().beats());
		if (from > start + 0.001) {
			if (from < next)
				next = from;
			continue;
		}
		if (inside)
			continue;
		inside = to > start + 0.001;
		if (inside || !found || to > foundEnd) {
			found = regions[i];
			foundEnd = to;
		}
	}
	if (found) {
		double limit = next;
		for (auto const& note : found->model()->notes()) {
			if (!note)
				continue;
			double at = note_beat(found, note->time());
			if (at > foundEnd - 0.001 && at < limit)
				limit = at;
		}
		double want = start + length;
		if (want > foundEnd + 0.001 || !inside)
			want += 1;
		if (want > limit)
			want = limit;
		if (inside || limit > start + 0.05) {
			if (want > foundEnd + 0.001) {
				Temporal::TempoMap::fetch();
				found->set_length(Temporal::timecnt_t(
					Temporal::Beats::from_double(want
						- beats_of(found->position().beats()))));
			}
			return found;
		}
	}
	double at = regions.empty() ? 0 : floor(start + 0.001);
	if (found && at < foundEnd && foundEnd <= start + 0.001)
		at = foundEnd;
	double end = start + length + 1;
	if (end < at + 4)
		end = at + 4;
	if (end > next)
		end = next;
	return new_midi_region(session, track, at, end - at);
}

bool
engine_add_midi_track(const char* name, int count, int position,
	const char* relative, const EnginePlug* instrument)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: route refused, midi\n");
		return false;
	}
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	std::shared_ptr<ARDOUR::PluginInfo> plug;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: route refused, midi\n");
		return false;
	}
	if (!take_instrument(instrument, session, &plug))
		return false;
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::PresentationInfo::order_t order = route_order(session,
			position, relative);
		std::shared_ptr<ARDOUR::RouteGroup> group;
		std::list<std::shared_ptr<ARDOUR::MidiTrack> > made
			= session->new_midi_track(
				ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
				ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
				true, plug, NULL, group, (uint32_t)count, name, order,
				ARDOUR::Normal, false);
		if (made.empty() || !made.front()) {
			fprintf(stderr, "engine: route failed\n");
			return false;
		}
		fprintf(stderr, "engine: route %s midi\n", made.front()->name().c_str());
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route failed\n");
		return false;
	}
}

bool
engine_add_midi_bus(const char* name, int count, int position,
	const char* relative, const EnginePlug* instrument)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	std::shared_ptr<ARDOUR::PluginInfo> plug;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	if (!take_instrument(instrument, session, &plug))
		return false;
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::PresentationInfo::order_t order = route_order(session,
			position, relative);
		std::shared_ptr<ARDOUR::RouteGroup> group;
		ARDOUR::RouteList made = session->new_midi_route(group, (uint32_t)count,
			name, true, plug, NULL, ARDOUR::PresentationInfo::MidiBus, order);
		if (made.empty() || !made.front()) {
			fprintf(stderr, "engine: route failed\n");
			return false;
		}
		fprintf(stderr, "engine: route %s midi bus\n", made.front()->name().c_str());
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route failed\n");
		return false;
	}
}

bool
engine_add_vca(const char* name, int count, int position, const char* relative)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::PresentationInfo::order_t order = route_order(session,
			position, relative);
		ARDOUR::VCAList made = session->vca_manager().create_vca(
			(uint32_t)count, name);
		if (made.empty() || !made.front()) {
			fprintf(stderr, "engine: route failed\n");
			return false;
		}
		if (order != ARDOUR::PresentationInfo::max_order) {
			ARDOUR::PresentationInfo::order_t at = order;
			for (auto const& vca : made) {
				if (!vca)
					continue;
				vca->set_presentation_order(at);
				if (at < ARDOUR::PresentationInfo::max_order)
					at = at + 1;
			}
		}
		fprintf(stderr, "engine: route %s vca\n", made.front()->name().c_str());
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route failed\n");
		return false;
	}
}

bool
engine_add_foldback(const char* name, int channels, int count, int position,
	const char* relative)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	if (channels < 1)
		channels = 2;
	if (channels > 2)
		channels = 2;
	if (count < 1)
		count = 1;
	if (count > 32)
		count = 32;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: route refused\n");
		return false;
	}
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::PresentationInfo::order_t order = route_order(session,
			position, relative);
		std::shared_ptr<ARDOUR::RouteGroup> group;
		ARDOUR::RouteList made = session->new_audio_route(channels, channels,
			group, (uint32_t)count, name, ARDOUR::PresentationInfo::FoldbackBus,
			order);
		if (made.empty() || !made.front()) {
			fprintf(stderr, "engine: route failed\n");
			return false;
		}
		fprintf(stderr, "engine: route %s foldback\n", made.front()->name().c_str());
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: route failed\n");
		return false;
	}
}

static bool
track_holds_audio(const std::shared_ptr<ARDOUR::Track>& track)
{
	if (!track)
		return false;
	std::shared_ptr<ARDOUR::Playlist> playlist = track->playlist();
	if (!playlist)
		return false;
	if (playlist->data_type() == ARDOUR::DataType::MIDI)
		return false;
	std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
	if (!listed)
		return false;
	for (auto const& region : *listed) {
		if (region && region->length().samples() > 0)
			return true;
	}
	return false;
}

static void
restore_audio_track(ARDOUR::Session* session, const std::string& name,
	int channels, ARDOUR::PresentationInfo::order_t order)
{
	if (session == NULL || name.empty())
		return;
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::RouteGroup> group;
		session->new_audio_track(channels, channels, group, 1, name, order,
			ARDOUR::Normal, false, false);
		fprintf(stderr, "engine: midi track restored %s\n", name.c_str());
	} catch (...) {
		fprintf(stderr, "engine: midi track restore failed %s\n", name.c_str());
	}
}

int
engine_ensure_midi_track(const char* name)
{
	if (name == NULL || name[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: midi refused\n");
		return 0;
	}
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: midi refused %s\n", name);
		return 0;
	}
	bool removed = false;
	int channels = 2;
	ARDOUR::PresentationInfo::order_t order = 0;
	std::string kept;
	try {
		std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
		std::shared_ptr<ARDOUR::Track> asTrack
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		if (!route || !asTrack) {
			fprintf(stderr, "engine: midi refused %s\n", name);
			return 0;
		}
		if (route->data_type() == ARDOUR::DataType::MIDI
			|| std::dynamic_pointer_cast<ARDOUR::MidiTrack>(route))
			return 1;
		if (track_holds_audio(asTrack)) {
			fprintf(stderr, "engine: midi refused %s, audio\n", name);
			return 0;
		}
		channels = (int)route->n_outputs().n_audio();
		if (channels < 1)
			channels = 2;
		if (channels > 2)
			channels = 2;
		order = route->presentation_info().order();
		kept = route->name();
		asTrack.reset();
		remove_stripable(session, std::move(route),
			std::shared_ptr<ARDOUR::VCA>());
		removed = true;
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::RouteGroup> group;
		std::shared_ptr<ARDOUR::PluginInfo> plug;
		std::list<std::shared_ptr<ARDOUR::MidiTrack> > made
			= session->new_midi_track(
				ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
				ARDOUR::ChanCount(ARDOUR::DataType::MIDI, 1),
				true, plug, NULL, group, 1, kept, order,
				ARDOUR::Normal, false);
		if (made.empty() || !made.front()) {
			fprintf(stderr, "engine: midi track failed %s\n", kept.c_str());
			restore_audio_track(session, kept, channels, order);
			collect_arrangement(session, gRate);
			return 0;
		}
		fprintf(stderr, "engine: midi track %s\n", made.front()->name().c_str());
		collect_arrangement(session, gRate);
		return 2;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		if (removed)
			restore_audio_track(session, kept, channels, order);
		if (session != NULL)
			collect_arrangement(session, gRate);
		return 0;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		if (removed)
			restore_audio_track(session, kept, channels, order);
		if (session != NULL)
			collect_arrangement(session, gRate);
		return 0;
	}
}

static std::shared_ptr<ARDOUR::Track>
midi_track_named(ARDOUR::Session* session, const char* name)
{
	std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (!track || !track->playlist()
		|| route->data_type() != ARDOUR::DataType::MIDI) {
		fprintf(stderr, "engine: midi refused %s\n", name);
		return std::shared_ptr<ARDOUR::Track>();
	}
	return track;
}

// The clips with these ids, or the first clip of the track when none is.
static std::vector<std::shared_ptr<ARDOUR::MidiRegion> >
midi_regions_chosen(ARDOUR::Session* session, const char* name,
	const std::vector<std::string>& clips)
{
	std::vector<std::shared_ptr<ARDOUR::MidiRegion> > chosen;
	std::shared_ptr<ARDOUR::Track> track = midi_track_named(session, name);
	if (!track)
		return chosen;
	std::vector<std::shared_ptr<ARDOUR::MidiRegion> > all
		= midi_regions_on(track);
	std::shared_ptr<ARDOUR::MidiRegion> first;
	for (size_t i = 0; i < all.size(); i++) {
		if (std::find(clips.begin(), clips.end(), all[i]->id().to_s())
			!= clips.end())
			chosen.push_back(all[i]);
		if (!first || all[i]->position() < first->position())
			first = all[i];
	}
	if (chosen.empty() && first)
		chosen.push_back(first);
	if (chosen.empty())
		fprintf(stderr, "engine: midi refused %s\n", name);
	return chosen;
}

bool
engine_edit_notes(const char* track, const std::vector<NoteEdit>& edits)
{
	if (!engine_ok() || track == NULL || edits.empty())
		return false;
	bool adds = false;
	for (size_t i = 0; i < edits.size(); i++) {
		if (edits[i].op != kNoteDelete
			&& (edits[i].newPitch < 0 || edits[i].newPitch > 127))
			return false;
		if (edits[i].op == kNoteAdd)
			adds = true;
	}
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	if (adds && engine_ensure_midi_track(track) == 0)
		return false;
	typedef Evoral::Sequence<Temporal::Beats>::NotePtr NotePtr;
	typedef ARDOUR::MidiModel::NoteDiffCommand Diff;
	std::vector<std::pair<std::shared_ptr<ARDOUR::MidiModel>, Diff*> > diffs;
	try {
		std::shared_ptr<ARDOUR::Track> lane = midi_track_named(session, track);
		if (!lane)
			return false;
		// Find every note first. Nothing changes when one is missing, and a
		// note that moves cannot be taken for another one.
		std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
			= midi_regions_on(lane);
		std::vector<std::pair<std::shared_ptr<ARDOUR::MidiRegion>, NotePtr> >
			hits(edits.size());
		std::set<NotePtr> used;
		for (size_t i = 0; i < edits.size(); i++) {
			const NoteEdit& edit = edits[i];
			if (edit.op == kNoteAdd)
				continue;
			double best = 0.05;
			for (size_t r = 0; r < regions.size(); r++) {
				for (auto const& note : regions[r]->model()->notes()) {
					if (!note || note->note() != edit.pitch
						|| (edit.channel >= 0 && note->channel() != edit.channel)
						|| used.count(note) != 0
						|| !note_shows(regions[r], note))
						continue;
					double off = fabs(note_beat(regions[r], note->time())
						- edit.start);
					if (off < best) {
						best = off;
						hits[i] = std::make_pair(regions[r], note);
					}
				}
			}
			if (!hits[i].second) {
				fprintf(stderr, "engine: midi no note %s %d %.2f\n", track,
					edit.pitch, edit.start);
				return false;
			}
			used.insert(hits[i].second);
		}
		auto diff = [&diffs](const std::shared_ptr<ARDOUR::MidiRegion>& region) {
			std::shared_ptr<ARDOUR::MidiModel> model = region->model();
			for (size_t i = 0; i < diffs.size(); i++) {
				if (diffs[i].first == model)
					return diffs[i].second;
			}
			diffs.push_back(std::make_pair(model,
				model->new_note_diff_command("notes")));
			return diffs.back().second;
		};
		for (size_t i = 0; i < edits.size(); i++) {
			const NoteEdit& edit = edits[i];
			NotePtr hit = hits[i].second;
			if (edit.op == kNoteDelete) {
				diff(hits[i].first)->remove(hit);
				continue;
			}
			double start = edit.newStart > 0.f ? edit.newStart : 0.0;
			double length = edit.newLength > 0.05f ? edit.newLength : 0.05;
			int velocity = edit.velocity;
			if (velocity < 1)
				velocity = hit && velocity < 0 ? hit->velocity() : 1;
			if (velocity > 127)
				velocity = 127;
			int channel = edit.channel;
			if (channel < 0)
				channel = 0;
			if (channel > 15)
				channel = 15;
			if (hit) {
				channel = hit->channel();
				// Stay as exact as the note is when time or length is not
				// what changes.
				if (fabs(start - note_beat(hits[i].first, hit->time())) < 0.001)
					start = note_beat(hits[i].first, hit->time());
			}
			std::shared_ptr<ARDOUR::MidiRegion> region;
			if (hit && fabs(start - note_beat(hits[i].first, hit->time())) < 0.001
				&& length <= beats_of(hit->length()) + 0.001)
				region = hits[i].first;
			else if (hit) {
				double from = beats_of(hits[i].first->position().beats());
				double to = from + beats_of(hits[i].first->length().beats());
				if (start > from - 0.001 && start + length < to + 0.001)
					region = hits[i].first;
			}
			if (!region)
				region = midi_region_for(session, lane, start, length);
			if (!region || !region->model())
				throw std::runtime_error("no clip for the note");
			Temporal::Beats at = region->start().beats()
				+ Temporal::Beats::from_double(start
					- beats_of(region->position().beats()));
			if (at < Temporal::Beats())
				at = Temporal::Beats();
			if (hit && region == hits[i].first) {
				Diff* cmd = diff(region);
				if (edit.newPitch != (int)hit->note())
					cmd->change(hit, Diff::NoteNumber, (uint8_t)edit.newPitch);
				if (fabs(beats_of(at) - beats_of(hit->time())) > 0.001)
					cmd->change(hit, Diff::StartTime, at);
				if (fabs(length - beats_of(hit->length())) > 0.001)
					cmd->change(hit, Diff::Length,
						Temporal::Beats::from_double(length));
				if (velocity != (int)hit->velocity())
					cmd->change(hit, Diff::Velocity, (uint8_t)velocity);
				continue;
			}
			if (hit)
				diff(hits[i].first)->remove(hit);
			NotePtr note(new Evoral::Note<Temporal::Beats>((uint8_t)channel,
				at, Temporal::Beats::from_double(length),
				(uint8_t)edit.newPitch, (uint8_t)velocity));
			diff(region)->add(note);
		}
		for (size_t i = 0; i < diffs.size(); i++) {
			diffs[i].first->apply_diff_command_only(diffs[i].second);
			delete diffs[i].second;
			diffs[i].second = NULL;
		}
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: midi notes %s %d\n", track, (int)edits.size());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
	}
	for (size_t i = 0; i < diffs.size(); i++)
		delete diffs[i].second;
	collect_arrangement(session, gRate);
	return false;
}

bool
engine_edit_midi(const char* track, const std::vector<std::string>& clips,
	int op, float amount)
{
	if (!engine_ok() || track == NULL)
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
			= midi_regions_chosen(session, track, clips);
		typedef Evoral::Sequence<Temporal::Beats>::NotePtr NotePtr;
		// Clips can share their notes. A note changes once.
		std::set<NotePtr> done;
		bool any = false;
		for (size_t r = 0; r < regions.size(); r++) {
		std::shared_ptr<ARDOUR::MidiRegion> region = regions[r];
		std::shared_ptr<ARDOUR::MidiModel> model = region->model();
		std::string name = region->name();
		std::vector<NotePtr> notes;
		for (auto const& note : model->notes()) {
			if (note && note_shows(region, note) && done.insert(note).second)
				notes.push_back(note);
		}
		if (notes.empty()) {
			fprintf(stderr, "engine: midi empty %s\n", name.c_str());
			continue;
		}
		std::sort(notes.begin(), notes.end(),
			[](const NotePtr& a, const NotePtr& b) { return a->time() < b->time(); });
		ARDOUR::MidiModel::NoteDiffCommand* cmd = model->new_note_diff_command("edit");
		if (op == 0) {
			int shift = (int)lroundf(amount);
			if (shift == 0)
				shift = 1;
			for (size_t i = 0; i < notes.size(); i++) {
				int next = (int)notes[i]->note() + shift;
				if (next < 0)
					next = 0;
				if (next > 127)
					next = 127;
				cmd->change(notes[i], ARDOUR::MidiModel::NoteDiffCommand::NoteNumber,
					(uint8_t)next);
			}
			fprintf(stderr, "engine: midi transpose %s %+d\n", name.c_str(), shift);
		} else if (op == 1) {
			double grid = amount > 0.01f ? amount : 1.0;
			double pos = Temporal::DoubleableBeats(region->position().beats()).to_double();
			double origin = Temporal::DoubleableBeats(region->start().beats()).to_double();
			for (size_t i = 0; i < notes.size(); i++) {
				double at = pos + (Temporal::DoubleableBeats(notes[i]->time()).to_double()
					- origin);
				double snapped = floor((at / grid) + 0.5) * grid;
				double source = origin + (snapped - pos);
				// A note stays inside its clip, or it would vanish.
				double last = origin
					+ beats_of(region->length().beats()) - 0.01;
				while (source > last && source - grid >= origin)
					source -= grid;
				if (source < origin || source > last)
					continue;
				cmd->change(notes[i], ARDOUR::MidiModel::NoteDiffCommand::StartTime,
					Temporal::Beats::from_double(source));
			}
			fprintf(stderr, "engine: midi quantize %s %.3f\n", name.c_str(), grid);
		} else if (op == 2) {
			for (size_t i = 0; i + 1 < notes.size(); i++) {
				// The notes of a chord all reach to the next chord.
				size_t next = i + 1;
				while (next < notes.size() && beats_of(notes[next]->time()
						- notes[i]->time()) < 0.05)
					next++;
				if (next == notes.size())
					continue;
				double len = beats_of(notes[next]->time() - notes[i]->time());
				cmd->change(notes[i], ARDOUR::MidiModel::NoteDiffCommand::Length,
					Temporal::Beats::from_double(len));
			}
			fprintf(stderr, "engine: midi legato %s\n", name.c_str());
		} else if (op == 3) {
			std::vector<size_t> byPitch[128];
			for (size_t i = 0; i < notes.size(); i++) {
				int pitch = (int)notes[i]->note();
				if (pitch < 0 || pitch > 127)
					continue;
				byPitch[pitch].push_back(i);
			}
			int shortened = 0;
			int removed = 0;
			for (int pitch = 0; pitch < 128; pitch++) {
				std::vector<size_t>& group = byPitch[pitch];
				if (group.size() < 2)
					continue;
				std::sort(group.begin(), group.end(),
					[&](size_t a, size_t b) {
						if (notes[a]->time() < notes[b]->time())
							return true;
						if (notes[b]->time() < notes[a]->time())
							return false;
						return a < b;
					});
				for (size_t g = 0; g + 1 < group.size(); g++) {
					NotePtr earlier = notes[group[g]];
					NotePtr next = notes[group[g + 1]];
					double start = Temporal::DoubleableBeats(earlier->time()).to_double();
					double len = Temporal::DoubleableBeats(earlier->length()).to_double();
					double nextStart = Temporal::DoubleableBeats(next->time()).to_double();
					if (start + len <= nextStart + 0.0001)
						continue;
					double keep = nextStart - start;
					// A stub shorter than a tick is the note that lost. Drop it.
					if (keep < 0.05) {
						cmd->remove(earlier);
						removed++;
					} else {
						cmd->change(earlier, ARDOUR::MidiModel::NoteDiffCommand::Length,
							Temporal::Beats::from_double(keep));
						shortened++;
					}
				}
			}
			fprintf(stderr, "engine: midi overlap %s short %d drop %d\n",
				name.c_str(), shortened, removed);
			if (shortened == 0 && removed == 0) {
				delete cmd;
				continue;
			}
		} else {
			delete cmd;
			fprintf(stderr, "engine: midi refused %s\n", name.c_str());
			return false;
		}
		model->apply_diff_command_only(cmd);
		delete cmd;
		any = true;
		}
		if (any)
			collect_arrangement(session, gRate);
		return any;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		return false;
	}
}

static std::shared_ptr<ARDOUR::Region> region_id(const char* id);

static int
drop_other_channels(const std::shared_ptr<ARDOUR::MidiModel>& model, int keep)
{
	if (!model)
		return 0;
	typedef Evoral::Sequence<Temporal::Beats>::NotePtr NotePtr;
	std::vector<NotePtr> drop;
	for (auto const& note : model->notes()) {
		if (note && (int)note->channel() != keep)
			drop.push_back(note);
	}
	if (drop.empty())
		return 0;
	ARDOUR::MidiModel::NoteDiffCommand* cmd = model->new_note_diff_command("channel");
	for (size_t i = 0; i < drop.size(); i++)
		cmd->remove(drop[i]);
	model->apply_diff_command_only(cmd);
	delete cmd;
	return (int)drop.size();
}

bool
engine_midi_patch(const char* track, float beat, int program)
{
	if (!engine_ok() || track == NULL)
		return false;
	if (program < 0)
		program = 1;
	if (program > 127)
		program = 127;
	if (beat < 0.f)
		beat = 0.f;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		std::shared_ptr<ARDOUR::Track> lane = midi_track_named(session, track);
		std::shared_ptr<ARDOUR::MidiRegion> region = lane
			? midi_region_for(session, lane, beat, 0)
			: std::shared_ptr<ARDOUR::MidiRegion>();
		if (!region)
			return false;
		std::shared_ptr<ARDOUR::MidiModel> model = region->model();
		double pos = Temporal::DoubleableBeats(region->position().beats()).to_double();
		double origin = Temporal::DoubleableBeats(region->start().beats()).to_double();
		double at = origin + ((double)beat - pos);
		if (at < 0)
			at = 0;
		typedef Evoral::Sequence<Temporal::Beats>::PatchChangePtr PatchPtr;
		PatchPtr patch(new Evoral::PatchChange<Temporal::Beats>(
			Temporal::Beats::from_double(at), 0, (uint8_t)program, 0));
		ARDOUR::MidiModel::PatchChangeDiffCommand* cmd
			= model->new_patch_change_diff_command("patch");
		cmd->add(patch);
		model->apply_diff_command_only(cmd);
		delete cmd;
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: midi patch %s %d %.2f\n", track, program, beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		return false;
	}
}

bool
engine_midi_transform(const char* track,
	const std::vector<std::string>& clips)
{
	if (!engine_ok() || track == NULL)
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		typedef Evoral::Sequence<Temporal::Beats>::NotePtr NotePtr;
		std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
			= midi_regions_chosen(session, track, clips);
		std::set<NotePtr> done;
		int total = 0;
		for (size_t r = 0; r < regions.size(); r++) {
		std::shared_ptr<ARDOUR::MidiModel> model = regions[r]->model();
		std::vector<NotePtr> notes;
		for (auto const& note : model->notes()) {
			if (note && note_shows(regions[r], note) && done.insert(note).second)
				notes.push_back(note);
		}
		if (notes.size() < 2)
			continue;
		double first = Temporal::DoubleableBeats(notes[0]->time()).to_double();
		double last = first;
		for (size_t i = 1; i < notes.size(); i++) {
			double at = Temporal::DoubleableBeats(notes[i]->time()).to_double();
			if (at < first)
				first = at;
			if (at > last)
				last = at;
		}
		if (last - first < 0.001)
			continue;
		ARDOUR::MidiModel::NoteDiffCommand* cmd = model->new_note_diff_command("reverse");
		int changed = 0;
		for (size_t i = 0; i < notes.size(); i++) {
			double at = Temporal::DoubleableBeats(notes[i]->time()).to_double();
			double next = first + last - at;
			if (fabs(next - at) < 0.001)
				continue;
			cmd->change(notes[i], ARDOUR::MidiModel::NoteDiffCommand::StartTime,
				Temporal::Beats::from_double(next));
			changed++;
		}
		if (changed == 0) {
			delete cmd;
			continue;
		}
		model->apply_diff_command_only(cmd);
		delete cmd;
		total += changed;
		}
		if (total > 0)
			collect_arrangement(session, gRate);
		fprintf(stderr, "engine: midi transform reverse %d\n", total);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		return false;
	}
}

bool
engine_midi_unlink(const char* track, const std::vector<std::string>& clips)
{
	if (!engine_ok() || track == NULL)
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
		std::shared_ptr<ARDOUR::MidiTrack> midi
			= std::dynamic_pointer_cast<ARDOUR::MidiTrack>(route);
		std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
			= midi_regions_chosen(session, track, clips);
		if (regions.empty())
			return false;
		for (size_t r = 0; r < regions.size(); r++) {
		std::shared_ptr<ARDOUR::MidiRegion> region = regions[r];
		if (!midi || !region || !region->playlist()) {
			fprintf(stderr, "engine: midi refused %s\n", track);
			return false;
		}
		std::shared_ptr<ARDOUR::MidiSource> source
			= session->create_midi_source_by_stealing_name(midi);
		if (!source) {
			fprintf(stderr, "engine: midi refused %s\n", track);
			return false;
		}
		std::shared_ptr<ARDOUR::MidiRegion> copy = region->clone(source);
		if (!copy) {
			fprintf(stderr, "engine: midi refused %s\n", track);
			return false;
		}
		copy->set_whole_file(false);
		region->playlist()->replace_region(region, copy, region->position());
		fprintf(stderr, "engine: midi unlink %s\n", copy->name().c_str());
		}
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		return false;
	}
}

bool
engine_midi_deinterlace(const char* track,
	const std::vector<std::string>& clips)
{
	if (!engine_ok() || track == NULL)
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
		std::shared_ptr<ARDOUR::MidiTrack> midi
			= std::dynamic_pointer_cast<ARDOUR::MidiTrack>(route);
		std::vector<std::shared_ptr<ARDOUR::MidiRegion> > regions
			= midi_regions_chosen(session, track, clips);
		std::shared_ptr<ARDOUR::MidiRegion> region = regions.empty()
			? std::shared_ptr<ARDOUR::MidiRegion>() : regions[0];
		std::shared_ptr<ARDOUR::MidiModel> model = region ? region->model()
			: std::shared_ptr<ARDOUR::MidiModel>();
		if (!midi || !model || !region->playlist()) {
			fprintf(stderr, "engine: midi refused %s\n", track);
			return false;
		}
		bool seen[16];
		memset(seen, 0, sizeof(seen));
		int channels = 0;
		for (auto const& note : model->notes()) {
			if (!note)
				continue;
			int channel = (int)note->channel();
			if (channel < 0 || channel > 15 || seen[channel])
				continue;
			seen[channel] = true;
			channels++;
		}
		if (channels <= 1) {
			fprintf(stderr, "engine: midi deinterlace %s channels 1\n", track);
			return true;
		}
		int keep = 0;
		for (int i = 0; i < 16; i++) {
			if (seen[i]) {
				keep = i;
				break;
			}
		}
		std::shared_ptr<ARDOUR::Playlist> playlist = region->playlist();
		Temporal::timepos_t position = region->position();
		int made = 0;
		for (int channel = 0; channel < 16; channel++) {
			if (!seen[channel] || channel == keep)
				continue;
			std::shared_ptr<ARDOUR::MidiSource> source
				= session->create_midi_source_by_stealing_name(midi);
			if (!source)
				continue;
			std::shared_ptr<ARDOUR::MidiRegion> copy = region->clone(source);
			if (!copy || !copy->model())
				continue;
			drop_other_channels(copy->model(), channel);
			copy->set_whole_file(false);
			// auto_partition records an undo command and would split the
			// region we are about to keep. Stack the channel copy instead.
			playlist->add_region(copy, position, 1.0f, false);
			made++;
		}
		drop_other_channels(model, keep);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: midi deinterlace %s channels %d\n",
			track, channels);
		(void)made;
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: midi failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: midi failed\n");
		return false;
	}
}

bool
engine_rename_region(const char* id, const char* name)
{
	if (!engine_ok() || name == NULL || name[0] == '\0') {
		fprintf(stderr, "engine: rename refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (session == NULL || !region) {
		fprintf(stderr, "engine: rename refused\n");
		return false;
	}
	ensure_pool();
	try {
		region->set_name(name);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: rename %s\n", region->name().c_str());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: rename failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: rename failed\n");
		return false;
	}
}

bool
engine_group_regions(const char* track, int on)
{
	if (!engine_ok() || track == NULL || track[0] == '\0') {
		fprintf(stderr, "engine: group refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Route> route = session ? route_named(session, track)
		: std::shared_ptr<ARDOUR::Route>();
	std::shared_ptr<ARDOUR::Track> held
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (session == NULL || !held || !held->playlist()) {
		fprintf(stderr, "engine: group refused\n");
		return false;
	}
	ensure_pool();
	try {
		std::shared_ptr<ARDOUR::RegionList> listed = held->playlist()->region_list();
		std::vector<std::shared_ptr<ARDOUR::Region> > regions;
		if (listed) {
			for (auto const& region : *listed) {
				if (!region || region->whole_file())
					continue;
				regions.push_back(region);
			}
		}
		if (regions.empty()) {
			fprintf(stderr, "engine: group refused\n");
			return false;
		}
		if (on) {
			static uint64_t nextGroup = 2;
			uint64_t id = nextGroup;
			nextGroup += 2;
			uint64_t stored = id;
			for (size_t i = 0; i < regions.size(); i++) {
				regions[i]->set_region_group(id, true);
				stored = regions[i]->region_group();
			}
			fprintf(stderr, "engine: group %llu %d\n",
				(unsigned long long)stored, (int)regions.size());
		} else {
			for (size_t i = 0; i < regions.size(); i++)
				regions[i]->unset_region_group(true);
			fprintf(stderr, "engine: ungroup %d\n", (int)regions.size());
		}
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: group failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: group failed\n");
		return false;
	}
}

bool
engine_align_sync(const char* id, double beat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: align refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (session == NULL || !region) {
		fprintf(stderr, "engine: align refused\n");
		return false;
	}
	ensure_pool();
	// Moving a region emits RangesMoved. Automation-follows-regions then
	// records an undo command, which asserts unless a transaction is open.
	session->begin_reversible_command("align");
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplepos_t head = beat_samples(map, beat);
		ARDOUR::samplepos_t anchor = region->position_sample();
		const char* how = "fallback";
		if (region->sync_marked()) {
			anchor = region->sync_position().samples();
			how = "sync";
		}
		int64_t next = (int64_t)region->position_sample()
			+ ((int64_t)head - (int64_t)anchor);
		if (next < 0)
			next = 0;
		region->clear_changes();
		region->set_position(Temporal::timepos_t((ARDOUR::samplepos_t)next));
		session->add_command(new PBD::StatefulDiffCommand(region));
		session->commit_reversible_command();
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: align %s %s\n", how, region->name().c_str());
		return true;
	} catch (const std::exception& error) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: align failed %s\n", error.what());
		return false;
	} catch (...) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: align failed\n");
		return false;
	}
}

bool
engine_set_fades(const char* id, double beats)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: fade refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (session == NULL || !audio) {
		fprintf(stderr, "engine: fade refused\n");
		return false;
	}
	if (beats < 0.05)
		beats = 0.25;
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplecnt_t length = beat_span(map, beats);
		if (length < 64)
			length = 64;
		ARDOUR::samplecnt_t room = audio->length_samples() / 4;
		if (room > 64 && length > room)
			length = room;
		audio->set_fade_in_length(length);
		audio->set_fade_out_length(length);
		audio->set_fade_in_active(true);
		audio->set_fade_out_active(true);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: fade %s %lld\n", audio->name().c_str(),
			(long long)length);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: fade failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: fade failed\n");
		return false;
	}
}

bool
engine_split_transients(const char* id)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: transients refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (session == NULL || !audio || !audio->playlist()) {
		fprintf(stderr, "engine: transients refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::AnalysisFeatureList features;
		audio->get_transients(features);
		ARDOUR::samplepos_t start = audio->position_sample();
		ARDOUR::samplepos_t end = start + audio->length_samples();
		ARDOUR::samplepos_t edge = 64;
		std::vector<ARDOUR::samplepos_t> cuts;
		for (auto sample : features) {
			if (sample <= start + edge || sample >= end - edge)
				continue;
			cuts.push_back(sample);
		}
		std::sort(cuts.begin(), cuts.end());
		if (cuts.size() > 8)
			cuts.resize(8);
		std::shared_ptr<ARDOUR::Playlist> playlist = audio->playlist();
		for (int i = (int)cuts.size() - 1; i >= 0; i--)
			playlist->split(Temporal::timepos_t(cuts[(size_t)i]));
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: transients %d split %d\n",
			(int)features.size(), (int)cuts.size());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: transients failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: transients failed\n");
		return false;
	}
}

bool
engine_make_mono(const char* id)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: mono refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (session == NULL || !audio || !audio->playlist()) {
		fprintf(stderr, "engine: mono refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		std::vector<std::shared_ptr<ARDOUR::Region> > pieces;
		audio->separate_by_channel(pieces);
		if (pieces.size() < 2) {
			fprintf(stderr, "engine: mono refused %s\n", audio->name().c_str());
			return false;
		}
		std::shared_ptr<ARDOUR::Playlist> playlist = audio->playlist();
		Temporal::timepos_t position = audio->position();
		std::string name = audio->name();
		playlist->remove_region(region);
		int added = 0;
		for (size_t i = 0; i < pieces.size(); i++) {
			if (!pieces[i])
				continue;
			pieces[i]->set_whole_file(false);
			playlist->add_region(pieces[i], position);
			added++;
		}
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: mono %s %d\n", name.c_str(), added);
		return added > 0;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: mono failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: mono failed\n");
		return false;
	}
}

bool
engine_tab_transient(const char* id, double fromBeat, int direction, double* outBeat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: transient refused\n");
		return false;
	}
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (!region || !region->playlist()) {
		fprintf(stderr, "engine: transient refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplepos_t from = beat_samples(map, fromBeat);
		int dir = direction < 0 ? -1 : 1;
		ARDOUR::samplepos_t next = region->playlist()->find_next_transient(
			Temporal::timepos_t(from), dir);
		if (next < 0) {
			fprintf(stderr, "engine: transient none\n");
			return false;
		}
		double beat = beats_at_sample(next);
		if (outBeat != NULL)
			*outBeat = beat;
		fprintf(stderr, "engine: transient %.2f\n", beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: transient failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: transient failed\n");
		return false;
	}
}

bool
engine_place_transient(const char* id, double beat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: transient refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (session == NULL || !audio) {
		fprintf(stderr, "engine: transient refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		audio->add_transient(beat_samples(map, beat));
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: transient placed %.2f\n", beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: transient failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: transient failed\n");
		return false;
	}
}

bool
engine_session_mark(int which, double beat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: session range refused\n");
		return false;
	}
	if (beat < 0)
		beat = 0;
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: session range refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplepos_t start = session->current_start_sample();
		ARDOUR::samplepos_t end = session->current_end_sample();
		ARDOUR::samplepos_t at = beat_samples(map, beat);
		if (which == 0)
			start = at;
		else
			end = at;
		if (end <= start) {
			fprintf(stderr, "engine: session range refused\n");
			return false;
		}
		session->set_session_extents(Temporal::timepos_t(start),
			Temporal::timepos_t(end));
		fprintf(stderr, "engine: session range %.2f %.2f\n",
			beats_at_sample(start), beats_at_sample(end));
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: session range failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: session range failed\n");
		return false;
	}
}

bool
engine_rebuild_peaks(const char* id)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: peaks refused\n");
		return false;
	}
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (!audio) {
		fprintf(stderr, "engine: peaks refused\n");
		return false;
	}
	try {
		std::shared_ptr<ARDOUR::AudioSource> source = audio->audio_source(0);
		std::shared_ptr<ARDOUR::AudioFileSource> file
			= std::dynamic_pointer_cast<ARDOUR::AudioFileSource>(source);
		if (!file) {
			fprintf(stderr, "engine: peaks refused\n");
			return false;
		}
		int built = file->setup_peakfile();
		fprintf(stderr, "engine: peaks %s %d\n", audio->name().c_str(), built);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: peaks failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: peaks failed\n");
		return false;
	}
}

bool
engine_auto_add(const char* track, int kind, float beat, float value,
	int slot, int param)
{
	if (!engine_ok() || track == NULL || kind < 0 || kind > 2)
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
	if (!route)
		return false;
	if (kind == 2) {
		PlugLane plug;
		if (slot < 0 || slot > 3)
			slot = 0;
		if (param < 0 || param > 2)
			param = 0;
		if (!plugin_lane(route, slot, param, &plug, true)) {
			fprintf(stderr, "engine: auto refused, plugin\n");
			return false;
		}
		float norm = value;
		if (norm < 0.f)
			norm = 0.f;
		if (norm > 1.f)
			norm = 1.f;
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		if (!map)
			return false;
		double stored = plug.desc.from_interface(norm);
		plug.control->alist()->add(Temporal::timepos_t(beat_samples(map, beat)),
			stored, false, false);
		if ((int)plug.control->alist()->size() >= 2)
			plug.control->set_automation_state(ARDOUR::Play);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: auto add %s %d %.2f\n", track, kind, value);
		return true;
	}
	std::shared_ptr<ARDOUR::AutomationControl> control = kind == 0
		? route->gain_control() : route->pan_azimuth_control();
	if (!control || !control->alist())
		return false;
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return false;
	double stored = value;
	if (kind == 0)
		stored = gain_from_fader(value);
	else
		stored = ((double)value + 1.0) / 2.0;
	control->alist()->add(Temporal::timepos_t(beat_samples(map, beat)), stored,
		false, false);
	if ((int)control->alist()->size() >= 2)
		control->set_automation_state(ARDOUR::Play);
	collect_arrangement(session, gRate);
	fprintf(stderr, "engine: auto add %s %d %.2f\n", track, kind, value);
	return true;
}

static std::string
export_leaf(const std::string& text)
{
	std::string out;
	for (size_t i = 0; i < text.size() && out.size() < 48; i++) {
		char c = text[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
			|| (c >= '0' && c <= '9') || c == '-' || c == '_')
			out.push_back(c);
		else if (c == ' ')
			out.push_back('_');
	}
	if (out.empty())
		out = "mix";
	return out;
}

// done is how much of the whole export came before this file, and share is
// this file's part of it. A cancelled or failed file is removed.
// Why the last export failed, in words for the user. Written by the export
// thread, read by the same thread once the export has returned.
static std::string gExportWhy;

static bool
export_failed(const std::string& why)
{
	if (gExportWhy.empty())
		gExportWhy = why;
	fprintf(stderr, "engine: export failed: %s\n", why.c_str());
	return false;
}

std::string
engine_export_error()
{
	return gExportWhy;
}

// Exports are rendered here first: the home folder is slow with many small
// writes, and a cancelled export must not touch a file that was there before.
struct ExportScratch {
	std::string dir;
	std::string file;

	ExportScratch()
	{
		char name[] = "/var/tmp/mediawerks-XXXXXX";
		if (mkdtemp(name) != NULL) {
			dir = name;
			file = dir + "/mix.wav";
		} else
			export_failed(std::string("No temporary folder could be made in "
				"/var/tmp (") + strerror(errno) + ").");
	}
	~ExportScratch()
	{
		if (dir.empty())
			return;
		unlink(file.c_str());
		rmdir(dir.c_str());
	}
};

static bool
place_export(const std::string& from, const std::string& to, float done,
	float share)
{
	std::string part = to + ".part";
	FILE* in = fopen(from.c_str(), "rb");
	if (in == NULL)
		return export_failed(std::string("The rendered audio could not be read "
			"back (") + strerror(errno) + ").");
	int out = open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out < 0) {
		export_failed(std::string("The file could not be created there (")
			+ strerror(errno) + ").");
		fclose(in);
		return false;
	}
	struct stat info;
	double total = fstat(fileno(in), &info) == 0 && info.st_size > 0
		? (double)info.st_size : 1.;
	double copied = 0.;
	std::vector<char> block(1024 * 1024);
	bool ok = true;
	while (ok) {
		size_t got = fread(block.data(), 1, block.size(), in);
		if (got == 0) {
			if (ferror(in) != 0) {
				ok = export_failed(std::string("The rendered audio could not "
					"be read back (") + strerror(errno) + ").");
			}
			break;
		}
		if (gImportStop.load())
			ok = false;
		for (size_t at = 0; ok && at < got;) {
			ssize_t wrote = write(out, block.data() + at, got - at);
			if (wrote > 0)
				at += (size_t)wrote;
			else if (wrote == 0 || errno != EINTR) {
				ok = export_failed(std::string("The file could not be written (")
					+ strerror(errno) + ").");
			}
		}
		copied += (double)got;
		gExportDone.store(done + share * (float)(copied / total));
	}
	fclose(in);
	if (close(out) != 0 && ok) {
		ok = export_failed(std::string("The file could not be written (")
			+ strerror(errno) + ").");
	}
	if (ok && rename(part.c_str(), to.c_str()) != 0) {
		ok = export_failed(std::string("The file could not be put in place (")
			+ strerror(errno) + ").");
	}
	if (!ok)
		unlink(part.c_str());
	return ok;
}

// What the track plays: clips on top cover the ones below, with their gain and
// fades. The track's own fader and effects come later and are not in it.
static bool
write_stem(const std::shared_ptr<ARDOUR::AudioPlaylist>& playlist,
	const std::string& path, int64_t frames, int rate, float done, float share)
{
	SF_INFO info;
	memset(&info, 0, sizeof(info));
	info.samplerate = rate > 0 ? rate : 48000;
	info.channels = 2;
	info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* out = sf_open(path.c_str(), SFM_WRITE, &info);
	if (out == NULL) {
		return export_failed(std::string("The temporary file could not be made (")
			+ sf_strerror(NULL) + ").");
	}
	const int chunk = 16384;
	std::vector<float> side((size_t)chunk);
	std::vector<float> mixdown((size_t)chunk);
	std::vector<float> gain((size_t)chunk);
	std::vector<float> interleaved((size_t)chunk * 2);
	bool whole = true;
	for (int64_t pos = 0; pos < frames; pos += chunk) {
		if (gImportStop.load()) {
			whole = false;
			break;
		}
		gExportDone.store(done + share * (float)pos / (float)frames);
		int n = (int)std::min<int64_t>(chunk, frames - pos);
		for (int c = 0; c < 2 && whole; c++) {
			if (playlist->read(side.data(), mixdown.data(), gain.data(),
					Temporal::timepos_t(pos), Temporal::timecnt_t(n),
					(uint32_t)c).samples() != n) {
				whole = export_failed("The clips could not be read.");
			}
			for (int i = 0; i < n; i++)
				interleaved[(size_t)i * 2 + (size_t)c] = side[(size_t)i];
		}
		if (whole && sf_writef_float(out, interleaved.data(), n) != n) {
			whole = export_failed(std::string("The temporary file could not be "
				"written (") + sf_strerror(out) + ").");
		}
		if (!whole)
			break;
	}
	if (sf_close(out) != 0)
		whole = false;
	if (!whole) {
		unlink(path.c_str());
		return false;
	}
	fprintf(stderr, "engine: export %s\n", path.c_str());
	return true;
}

static bool
mixing_down()
{
	ARDOUR::Session* session = borrow_session();
	return session != NULL && session->exporting();
}

// The end of the last region on any track, instruments included.
static ARDOUR::samplepos_t
session_length(ARDOUR::Session* session)
{
	ARDOUR::samplepos_t end = 0;
	std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
	for (auto const& route : *routes) {
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		std::shared_ptr<ARDOUR::Playlist> playlist
			= track ? track->playlist() : std::shared_ptr<ARDOUR::Playlist>();
		std::shared_ptr<ARDOUR::RegionList> listed
			= playlist ? playlist->region_list()
				: std::shared_ptr<ARDOUR::RegionList>();
		if (!listed)
			continue;
		for (auto const& region : *listed) {
			if (region && !region->whole_file())
				end = std::max(end, region->position().samples()
					+ region->length().samples());
		}
	}
	return end;
}

// Renders the session through the engine and writes what leaves the master:
// faders, pan, mute, solo, automation, effects and instruments are all in it.
// 24 bit WAV at the session's rate.
static bool
export_mixdown(ARDOUR::Session* session, const std::string& folder,
	const std::string& leaf)
{
	std::shared_ptr<ARDOUR::Route> master = session->master_out();
	ARDOUR::samplepos_t end = session_length(session);
	if (!master || !master->output() || end <= 0) {
		return export_failed(end <= 0 ? "There is nothing on the tracks."
			: "The project has no master output.");
	}
	// Two seconds more, so a reverb or delay can ring out.
	int rate = gRate > 0 ? gRate : 48000;
	end += (ARDOUR::samplepos_t)rate * 2;

	std::shared_ptr<ARDOUR::ExportHandler> handler
		= session->get_export_handler();
	ARDOUR::ExportTimespanPtr span = handler->add_timespan();
	std::shared_ptr<ARDOUR::ExportChannelConfiguration> channels
		= handler->add_channel_config();
	std::shared_ptr<ARDOUR::ExportFilename> filename = handler->add_filename();
	std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
		"<ExportFormatSpecification name=\"MediaWerks mixdown\" "
		"id=\"5d0d6e0a-3a6e-4d0c-9b61-6d9f3f0c8a11\">"
		"<Encoding id=\"F_WAV\" type=\"T_Sndfile\" extension=\"wav\" "
		"name=\"WAV\" has-sample-format=\"true\" channel-limit=\"256\"/>"
		"<SampleRate rate=\"" + std::to_string(rate) + "\"/>"
		"<SRCQuality quality=\"SRC_SincBest\"/>"
		"<EncodingOptions>"
		"<Option name=\"sample-format\" value=\"SF_24\"/>"
		"<Option name=\"dithering\" value=\"D_None\"/>"
		"<Option name=\"tag-metadata\" value=\"true\"/>"
		"<Option name=\"tag-support\" value=\"false\"/>"
		"<Option name=\"broadcast-info\" value=\"false\"/>"
		"</EncodingOptions>"
		"<Processing><Normalize enabled=\"false\" target=\"0\"/><Silence>"
		"<Start><Trim enabled=\"false\"/><Add enabled=\"false\">"
		"<Duration format=\"Timecode\" hours=\"0\" minutes=\"0\" "
		"seconds=\"0\" frames=\"0\"/></Add></Start>"
		"<End><Trim enabled=\"false\"/><Add enabled=\"false\">"
		"<Duration format=\"Timecode\" hours=\"0\" minutes=\"0\" "
		"seconds=\"0\" frames=\"0\"/></Add></End>"
		"</Silence></Processing></ExportFormatSpecification>";
	XMLTree tree;
	if (!tree.read_buffer(xml.c_str()))
		return false;
	std::shared_ptr<ARDOUR::ExportFormatSpecification> format
		= handler->add_format(*tree.root());
	format->set_soundcloud_upload(false);
	span->set_range(0, end);
	span->set_range_id("session");
	span->set_name(leaf);
	for (uint32_t n = 0; n < master->output()->n_ports().n_audio(); n++) {
		ARDOUR::PortExportChannel* channel = new ARDOUR::PortExportChannel();
		channel->add_port(master->output()->audio(n));
		channels->register_channel(ARDOUR::ExportChannelPtr(channel));
	}
	filename->set_folder(folder);
	filename->set_timespan(span);
	filename->include_label = false;
	handler->add_export_config(span, channels, format, filename,
		ARDOUR::BroadcastInfoPtr());
	std::shared_ptr<ARDOUR::ExportStatus> status = session->get_export_status();
	bool started = false;
	try {
		started = handler->do_export() == 0;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: mixdown start %s\n", error.what());
	}
	if (!started) {
		// The session drops this export, or the next one would begin with it.
		status->finish(ARDOUR::TRS_UI);
		return export_failed("The audio engine would not start the mixdown.");
	}

	ARDOUR::samplecnt_t last = -1;
	int still = 0;
	while (status->running()) {
		ARDOUR::samplecnt_t now = status->processed_samples_current_timespan;
		ARDOUR::samplecnt_t total = status->total_samples_current_timespan;
		if (total > 0)
			gExportDone.store(0.7f * (float)((double)now / (double)total));
		// An audio device that stops calling would leave this here forever.
		still = now == last ? still + 1 : 0;
		last = now;
		if (gImportStop.load() || still > 1200)
		{
			if (still > 1200)
				export_failed("The audio device stopped responding.");
			status->abort(still > 1200);
		}
		Glib::usleep(50000);
	}
	bool ok = !status->aborted();
	if (!ok && !gImportStop.load())
		export_failed("The audio engine stopped the mixdown.");
	// Gives the session back to normal playback.
	status->finish(ARDOUR::TRS_UI);
	return ok;
}

bool
engine_export(int mode, const char* target)
{
	ImportCount count;
	gExportDone.store(0.f);
	gExportWhy.clear();
	if (!engine_ok() || gImportStop.load() || target == NULL
		|| target[0] != '/')
		return false;
	// The session queues events from this thread when a mixdown ends, and
	// Ardour aborts the program if the thread has no pool for them.
	ARDOUR::SessionEvent::create_per_thread_pool("export", 512);
	// Region times need this thread's copy of the tempo map.
	Temporal::TempoMap::fetch();
	ARDOUR::Session* session = ready_session();
	ExportScratch scratch;
	if (session == NULL || scratch.dir.empty())
		return false;
	if (mode != 2) {
		bool ok = false;
		try {
			ok = export_mixdown(session, scratch.dir, "mix");
		} catch (const std::exception& error) {
			export_failed(std::string("The audio engine stopped the mixdown (")
				+ error.what() + ").");
		}
		ok = ok && place_export(scratch.file, target, 0.7f, 0.3f);
		fprintf(stderr, "engine: mixdown %s %s\n", ok ? "wrote" : "stopped",
			target);
		return ok;
	}
	struct Group {
		std::string name;
		std::shared_ptr<ARDOUR::AudioPlaylist> playlist;
		int64_t frames;
	};
	std::vector<Group> groups;
	try {
		std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
		if (!routes)
			return false;
		for (auto const& route : *routes) {
			if (!route || route->is_master() || route->is_monitor()
				|| route->is_auditioner())
				continue;
			std::shared_ptr<ARDOUR::Track> track
				= std::dynamic_pointer_cast<ARDOUR::Track>(route);
			if (!track || track->data_type() != ARDOUR::DataType::AUDIO)
				continue;
			Group group;
			group.playlist = std::dynamic_pointer_cast<ARDOUR::AudioPlaylist>(
				track->playlist());
			if (!group.playlist)
				continue;
			std::shared_ptr<ARDOUR::RegionList> listed
				= group.playlist->region_list();
			if (!listed)
				continue;
			group.name = route->name();
			group.frames = 0;
			for (auto const& region : *listed) {
				if (!region || region->whole_file() || region->muted())
					continue;
				group.frames = std::max<int64_t>(group.frames,
					region->position().samples() + region->length().samples());
			}
			if (group.frames > 0)
				groups.push_back(group);
		}
	} catch (const std::exception& error) {
		return export_failed(std::string("The tracks could not be read (")
			+ error.what() + ").");
	}
	if (groups.empty()) {
		return export_failed("There are no audio clips on the tracks.");
	}
	std::string dir = target;
	bool made = access(dir.c_str(), F_OK) != 0;
	bool wrote = g_mkdir_with_parents(dir.c_str(), 0755) == 0
		|| export_failed(std::string("The folder could not be made (")
			+ strerror(errno) + ").");
	std::vector<std::string> files;
	std::set<std::string> taken;
	for (size_t i = 0; i < groups.size() && wrote; i++) {
		float share = 1.f / (float)groups.size();
		std::string leaf = export_leaf(groups[i].name);
		// Two track names can come out the same once cleaned up.
		std::string name = leaf;
		for (int n = 2; !taken.insert(name).second; n++)
			name = leaf + "-" + std::to_string(n);
		std::string path = dir + "/" + name + ".wav";
		// One missing stem is a failed export.
		wrote = write_stem(groups[i].playlist, scratch.file, groups[i].frames,
				gRate, share * i, share * 0.5f)
			&& place_export(scratch.file, path, share * (i + 0.5f),
				share * 0.5f);
		if (wrote)
			files.push_back(path);
	}
	if (!wrote && made) {
		for (size_t i = 0; i < files.size(); i++)
			unlink(files[i].c_str());
		rmdir(dir.c_str());
	}
	fprintf(stderr, "engine: stems %s %s\n", wrote ? "wrote" : "stopped",
		dir.c_str());
	return wrote;
}

bool
engine_duplicate_route(const char* name)
{
	ARDOUR::Session* session = engine_ok() ? ready_session() : NULL;
	if (name == NULL || session == NULL)
		return false;
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
		if (!route || route->is_singleton())
			return false;
		std::unique_ptr<XMLNode> state(&route->get_state());
		state->set_property("version", PBD::Stateful::current_state_version);
		ARDOUR::RouteList made = session->new_route_from_template(1,
			route_order(session, 2, name), *state, std::string(),
			ARDOUR::CopyPlaylist);
		if (made.empty())
			return false;
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: route %s copied to %s\n", name,
			made.front()->name().c_str());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: route copy failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: route copy failed\n");
	}
	return false;
}

void
engine_refresh()
{
	gMidiSeen.clear();
	ARDOUR::Session* session = engine_ok() ? ready_session() : NULL;
	if (session == NULL)
		return;
	ensure_pool();
	Temporal::TempoMap::fetch();
	collect_arrangement(session, gRate);
}

bool
engine_click_on()
{
	return ARDOUR::Config != NULL && ARDOUR::Config->get_clicking();
}

bool
engine_click_toggle()
{
	if (ARDOUR::Config == NULL)
		return false;
	bool on = !ARDOUR::Config->get_clicking();
	ARDOUR::Config->set_clicking(on);
	fprintf(stderr, "engine: click %d\n", on ? 1 : 0);
	return on;
}

bool
engine_set_punch(double start_beat, double end_beat, int on)
{
	if (!engine_ok())
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		if (!on) {
			session->config.set_punch_in(false);
			session->config.set_punch_out(false);
			if (session->locations() != NULL) {
				ARDOUR::Location* punch
					= session->locations()->auto_punch_location();
				if (punch != NULL)
					session->locations()->remove(punch);
			}
			fprintf(stderr, "engine: punch off\n");
			return true;
		}
		if (end_beat < start_beat) {
			double swap = start_beat;
			start_beat = end_beat;
			end_beat = swap;
		}
		if (end_beat <= start_beat)
			end_beat = start_beat + 1.0;
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		if (!map)
			return false;
		Temporal::timepos_t start(beat_samples(map, start_beat));
		Temporal::timepos_t end(beat_samples(map, end_beat));
		ARDOUR::Location* punch = session->locations()
			? session->locations()->auto_punch_location() : NULL;
		if (punch != NULL)
			punch->set(start, end);
		else if (session->locations() != NULL) {
			punch = new ARDOUR::Location(*session, start, end, "punch",
				ARDOUR::Location::IsAutoPunch);
			session->locations()->add(punch, false);
			session->set_auto_punch_location(punch);
		}
		session->config.set_punch_in(true);
		session->config.set_punch_out(true);
		fprintf(stderr, "engine: punch %.2f %.2f\n", start_beat, end_beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: punch failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: punch failed\n");
		return false;
	}
}

// User marks only. The session range, punch, and loop are not marks.
static bool
location_is_user_mark(const ARDOUR::Location* loc)
{
	return loc != NULL && loc->is_mark() && !loc->is_hidden()
		&& !loc->is_session_range();
}

static void
sorted_marks(ARDOUR::Session* session, std::vector<ARDOUR::Location*>* out)
{
	out->clear();
	if (session == NULL || session->locations() == NULL)
		return;
	ARDOUR::Locations::LocationList list = session->locations()->list();
	for (ARDOUR::Locations::LocationList::const_iterator it = list.begin();
		it != list.end(); ++it) {
		if (location_is_user_mark(*it))
			out->push_back(*it);
	}
	std::sort(out->begin(), out->end(),
		[](ARDOUR::Location* a, ARDOUR::Location* b) {
			return a->start() < b->start();
		});
}

static void
fill_mark(const ARDOUR::Location* loc, EngineMark* out)
{
	memset(out, 0, sizeof(*out));
	copy_text(out->name, sizeof(out->name), loc->name());
	out->beat = (float)samples_to_beats((double)loc->start_sample());
}

int
engine_mark_count()
{
	if (!engine_ok())
		return 0;
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return 0;
	std::vector<ARDOUR::Location*> marks;
	sorted_marks(session, &marks);
	return (int)marks.size();
}

bool
engine_mark(int index, EngineMark* out)
{
	if (out != NULL)
		memset(out, 0, sizeof(*out));
	if (out == NULL || index < 0 || !engine_ok())
		return false;
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	std::vector<ARDOUR::Location*> marks;
	sorted_marks(session, &marks);
	if (index >= (int)marks.size())
		return false;
	fill_mark(marks[(size_t)index], out);
	return true;
}

bool
engine_add_mark(double beat)
{
	if (!engine_ok())
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL || session->locations() == NULL)
		return false;
	ARDOUR::Location* location = NULL;
	bool owned = false;
	try {
		Temporal::TempoMap::fetch();
		Temporal::timepos_t where(beat_samples(Temporal::TempoMap::read(),
			beat));
		if (session->locations()->mark_at(where,
			Temporal::timecnt_t((ARDOUR::samplepos_t)session->sample_rate()
				/ 100),
			ARDOUR::Location::IsMark) != NULL) {
			fprintf(stderr, "engine: mark exists\n");
			return true;
		}
		std::string name;
		if (session->locations()->next_available_name(name, "mark") == 0
			|| name.empty())
			name = "mark";
		location = new ARDOUR::Location(*session, where, where, name,
			ARDOUR::Location::IsMark);
		session->locations()->add(location, false);
		owned = true;
		fprintf(stderr, "engine: mark add %s %.2f\n",
			location->name().c_str(), beat);
		return true;
	} catch (const std::exception& error) {
		if (!owned)
			delete location;
		fprintf(stderr, "engine: mark add failed %s\n", error.what());
		return false;
	} catch (...) {
		if (!owned)
			delete location;
		fprintf(stderr, "engine: mark add failed\n");
		return false;
	}
}

int
engine_remove_mark(double beat)
{
	if (!engine_ok())
		return 0;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL || session->locations() == NULL)
		return 0;
	try {
		Temporal::TempoMap::fetch();
		// Beats and samples do not round trip exactly: look 10 ms around.
		ARDOUR::samplepos_t at = beat_samples(Temporal::TempoMap::read(), beat);
		ARDOUR::samplecnt_t slop = session->sample_rate() / 100;
		ARDOUR::Locations::LocationList found;
		session->locations()->find_all_between(
			Temporal::timepos_t(at > slop ? at - slop : 0),
			Temporal::timepos_t(at + slop), found,
			ARDOUR::Location::Flags(0));
		int removed = 0;
		for (ARDOUR::Locations::LocationList::iterator it = found.begin();
			it != found.end(); ++it) {
			ARDOUR::Location* loc = *it;
			if (!location_is_user_mark(loc))
				continue;
			std::string name = loc->name();
			session->locations()->remove(loc);
			fprintf(stderr, "engine: mark remove %s %.2f\n", name.c_str(), beat);
			removed++;
		}
		if (removed == 0)
			fprintf(stderr, "engine: mark none\n");
		return removed;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: mark remove failed %s\n", error.what());
		return 0;
	} catch (...) {
		fprintf(stderr, "engine: mark remove failed\n");
		return 0;
	}
}

bool
engine_goto_mark(int number, float* beat_out)
{
	if (beat_out != NULL)
		*beat_out = 0;
	if (number < 1 || !engine_ok())
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		Temporal::TempoMap::fetch();
		std::vector<ARDOUR::Location*> marks;
		sorted_marks(session, &marks);
		if (number > (int)marks.size()) {
			fprintf(stderr, "engine: mark goto refused\n");
			return false;
		}
		ARDOUR::Location* loc = marks[(size_t)(number - 1)];
		float beat = (float)samples_to_beats((double)loc->start_sample());
		session->request_locate(loc->start_sample());
		if (beat_out != NULL)
			*beat_out = beat;
		fprintf(stderr, "engine: mark goto %d %.2f\n", number, beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: mark goto failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: mark goto failed\n");
		return false;
	}
}

bool
engine_jump_mark(int direction, double from, float* beat_out)
{
	if (beat_out != NULL)
		*beat_out = 0;
	if (direction == 0 || !engine_ok())
		return false;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL || session->locations() == NULL)
		return false;
	try {
		Temporal::TempoMap::fetch();
		ARDOUR::samplepos_t here = beat_samples(Temporal::TempoMap::read(),
			from);
		ARDOUR::samplecnt_t slop = session->sample_rate() / 100;
		ARDOUR::Location::Flags none = ARDOUR::Location::Flags(0);
		Temporal::timepos_t pos = direction > 0
			? session->locations()->first_mark_after_flagged(
				Temporal::timepos_t(here + slop),
				true, none, none, none)
			: session->locations()->first_mark_before_flagged(
				Temporal::timepos_t(here > slop ? here - slop : 0), true, none, none, none);
		Temporal::timepos_t limit = Temporal::timepos_t::max(pos.time_domain());
		// While rolling, a mark just behind the playhead is skipped so the
		// jump reaches the one before it.
		if (direction < 0 && pos != limit && session->transport_rolling()) {
			ARDOUR::samplecnt_t rate = session->sample_rate();
			if (rate > 1 && (here - pos.samples()) < rate / 2)
				pos = session->locations()->first_mark_before(pos, true);
		}
		if (pos == Temporal::timepos_t::max(pos.time_domain())) {
			fprintf(stderr, "engine: mark jump none\n");
			return false;
		}
		float beat = (float)samples_to_beats((double)pos.samples());
		session->request_locate(pos.samples());
		if (beat_out != NULL)
			*beat_out = beat;
		fprintf(stderr, "engine: mark jump %s %.2f\n",
			direction > 0 ? "next" : "prev", beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: mark jump failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: mark jump failed\n");
		return false;
	}
}

bool
engine_play_range(double start_beat, double end_beat)
{
	if (!engine_ok() || mixing_down())
		return false;
	if (end_beat < start_beat) {
		double swap = start_beat;
		start_beat = end_beat;
		end_beat = swap;
	}
	if (end_beat <= start_beat)
		end_beat = start_beat + 1.0;
	ensure_pool();
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return false;
	session->request_bounded_roll(beat_samples(map, start_beat),
		beat_samples(map, end_beat));
	fprintf(stderr, "engine: play range %.2f %.2f\n", start_beat, end_beat);
	return true;
}

static void
lua_print(std::string text)
{
	fprintf(stderr, "engine: lua %s\n", text.c_str());
}

bool
engine_lua_routes()
{
	if (!engine_ok())
		return false;
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	try {
		LuaState state(true, true);
		state.Print.connect(sigc::ptr_fun(lua_print));
		state.do_command("function ardour () end");
		ARDOUR::LuaBindings::stddef(state.getState());
		ARDOUR::LuaBindings::common(state.getState());
		ARDOUR::LuaBindings::set_session(state.getState(), session);
		state.do_command("print(Session:name())");
		state.do_command("print(Session:nominal_sample_rate())");
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: lua failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: lua failed\n");
		return false;
	}
}

bool
engine_paint(const char* track, double beat, double beats, EnginePlacement* out)
{
	if (out != NULL)
		memset(out, 0, sizeof(*out));
	if (track == NULL || track[0] == '\0' || out == NULL || !engine_ok())
		return false;
	ARDOUR::Session* session = ready_session();
	if (session == NULL)
		return false;
	std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
	if (!route || route->data_type() != ARDOUR::DataType::AUDIO) {
		fprintf(stderr, "engine: paint refused %s\n", track);
		return false;
	}
	if (beats < 0.25)
		beats = 0.25;
	if (beats > 16)
		beats = 16;
	if (beat < 0)
		beat = 0;
	int rate = gRate > 0 ? gRate : 48000;
	double bpm = gBpm > 1 ? gBpm : 120;
	int frames = (int)(beats * 60.0 / bpm * (double)rate);
	if (frames < rate / 8)
		frames = rate / 8;
	std::vector<float> samples((size_t)frames);
	for (int i = 0; i < frames; i++) {
		float env = 1.f;
		if (i < 256)
			env = (float)i / 256.f;
		else if (i > frames - 256)
			env = (float)(frames - i) / 256.f;
		samples[(size_t)i] = env * 0.2f * sinf((float)(2.0 * kPi * 440.0 * i / rate));
	}
	static int serial = 0;
	serial++;
	char path[PATH_MAX];
	snprintf(path, sizeof(path), "%s/paint-%d.wav", paths().temp.c_str(), serial);
	SF_INFO info;
	memset(&info, 0, sizeof(info));
	info.samplerate = rate;
	info.channels = 1;
	info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* file = sf_open(path, SFM_WRITE, &info);
	if (file == NULL)
		return false;
	sf_writef_float(file, samples.data(), frames);
	sf_close(file);
	// A cancel was for the window's import, not for this.
	if (gImportReads.load() == 0)
		engine_import_allow();
	if (!engine_import_place(engine_import_read(path), track, beat, out))
		return false;
	fprintf(stderr, "engine: paint %s %.2f\n", track, beat);
	return true;
}

static std::shared_ptr<ARDOUR::Track>
audio_track_named(ARDOUR::Session* session, const std::string& name)
{
	std::shared_ptr<ARDOUR::Route> route = route_named(session, name);
	std::shared_ptr<ARDOUR::Track> track
		= std::dynamic_pointer_cast<ARDOUR::Track>(route);
	if (!track || track->data_type() != ARDOUR::DataType::AUDIO)
		return std::shared_ptr<ARDOUR::Track>();
	return track;
}

static std::shared_ptr<ARDOUR::Track>
track_holding(ARDOUR::Session* session, const std::shared_ptr<ARDOUR::Region>& region)
{
	if (session == NULL || !region)
		return std::shared_ptr<ARDOUR::Track>();
	std::shared_ptr<ARDOUR::Playlist> playlist = region->playlist();
	if (!playlist)
		return std::shared_ptr<ARDOUR::Track>();
	std::shared_ptr<ARDOUR::RouteList const> routes = session->get_routes();
	if (!routes)
		return std::shared_ptr<ARDOUR::Track>();
	for (auto const& route : *routes) {
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		if (track && track->playlist() == playlist)
			return track;
	}
	return std::shared_ptr<ARDOUR::Track>();
}

static std::shared_ptr<ARDOUR::Region>
region_id(const char* id)
{
	if (id == NULL || id[0] == '\0')
		return std::shared_ptr<ARDOUR::Region>();
	try {
		return ARDOUR::RegionFactory::region_by_id(PBD::ID(id));
	} catch (...) {
		return std::shared_ptr<ARDOUR::Region>();
	}
}

static bool
beat_span_samples(double start_beat, double end_beat, ARDOUR::samplepos_t* start,
	ARDOUR::samplepos_t* end)
{
	if (start == NULL || end == NULL)
		return false;
	if (end_beat < start_beat) {
		double swap = start_beat;
		start_beat = end_beat;
		end_beat = swap;
	}
	Temporal::TempoMap::fetch();
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map)
		return false;
	*start = beat_samples(map, start_beat);
	*end = beat_samples(map, end_beat);
	return *end > *start + 64;
}

static void
cut_span(const std::shared_ptr<ARDOUR::Playlist>& playlist, Temporal::timepos_t const& at,
	Temporal::timecnt_t const& span)
{
	std::list<ARDOUR::TimelineRange> ranges;
	ranges.push_back(ARDOUR::TimelineRange(at, at + span, 0));
	playlist->cut(ranges);
}

static std::shared_ptr<ARDOUR::Region>
bounce_span(const std::shared_ptr<ARDOUR::Track>& track, ARDOUR::samplepos_t start,
	ARDOUR::samplepos_t end, int processing, int replace, const char* name,
	bool prefix)
{
	if (!track || name == NULL)
		return std::shared_ptr<ARDOUR::Region>();
	std::shared_ptr<ARDOUR::Processor> endpoint;
	if (processing) {
		endpoint = track->main_outs();
		std::shared_ptr<ARDOUR::AudioTrack> audio
			= std::dynamic_pointer_cast<ARDOUR::AudioTrack>(track);
		if (replace && (!audio || !audio->bounceable(endpoint, false))) {
			fprintf(stderr, "engine: bounce refused, channels\n");
			return std::shared_ptr<ARDOUR::Region>();
		}
	}
	Temporal::TempoMap::fetch();
	ARDOUR::InterThreadInfo info;
	// Tells progress and cancel where to look.
	ImportWatch watch(&info);
	return track->bounce_range(start, end, info, endpoint, false, name, prefix);
}

bool
engine_export_region(const char* id, const char* target)
{
	ImportCount count;
	gExportDone.store(0.f);
	gExportWhy.clear();
	if (!engine_ok() || target == NULL || target[0] != '/') {
		fprintf(stderr, "engine: export region refused\n");
		return false;
	}
	Temporal::TempoMap::fetch();
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	ExportScratch scratch;
	if (session == NULL || !audio || scratch.dir.empty()) {
		fprintf(stderr, "engine: export region refused\n");
		return false;
	}
	std::string path = scratch.file;
	int channels = (int)audio->n_channels();
	if (channels < 1)
		channels = 1;
	if (channels > 2)
		channels = 2;
	SF_INFO info;
	memset(&info, 0, sizeof(info));
	info.samplerate = gRate > 0 ? gRate : 48000;
	info.channels = channels;
	info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* out = sf_open(path.c_str(), SFM_WRITE, &info);
	if (out == NULL) {
		fprintf(stderr, "engine: export region failed %s\n", path.c_str());
		return false;
	}
	const ARDOUR::samplecnt_t chunk = 4096;
	std::vector<float> block((size_t)chunk);
	std::vector<float> mixdown((size_t)chunk);
	std::vector<float> gain((size_t)chunk, 1.f);
	std::vector<float> interleaved((size_t)chunk * (size_t)channels);
	ARDOUR::samplepos_t pos = audio->position_sample();
	ARDOUR::samplecnt_t left = audio->length_samples();
	ARDOUR::samplecnt_t whole = left;
	bool ok = true;
	while (left > 0) {
		if (gImportStop.load()) {
			ok = false;
			break;
		}
		gExportDone.store(0.5f * (float)((double)(whole - left) / (double)whole));
		ARDOUR::samplecnt_t n = left > chunk ? chunk : left;
		for (int c = 0; c < channels; c++) {
			// The clip is laid over what is in block, so that must be silence.
			std::fill(block.begin(), block.begin() + n, 0.f);
			std::fill(gain.begin(), gain.begin() + n, 1.f);
			if (audio->read_at(block.data(), mixdown.data(), gain.data(), pos, n,
				(uint32_t)c) != n) {
				ok = false;
				break;
			}
			for (ARDOUR::samplecnt_t i = 0; i < n; i++)
				interleaved[(size_t)i * (size_t)channels + (size_t)c] = block[(size_t)i];
		}
		if (!ok)
			break;
		if (sf_writef_float(out, interleaved.data(), n) != n) {
			ok = false;
			break;
		}
		pos += n;
		left -= n;
	}
	sf_close(out);
	if (!ok) {
		unlink(path.c_str());
		return gImportStop.load() ? false
			: export_failed("The clip's audio could not be read or written.");
	}
	ok = place_export(path, target, 0.5f, 0.5f);
	fprintf(stderr, "engine: export region %s %s\n", ok ? "wrote" : "stopped",
		target);
	return ok;
}

// What the thread keeps for the window. The region may be moved while the
// thread reads it: the sources are read straight, from offset.
struct EngineWorkHeld {
	std::shared_ptr<ARDOUR::AudioRegion> region;
	std::vector<std::shared_ptr<ARDOUR::AudioSource> > sources;
	ARDOUR::samplepos_t offset;
	ARDOUR::samplecnt_t length;
	std::string track;
	EngineImport* made;
	ARDOUR::samplecnt_t lead;
	ARDOUR::samplecnt_t trail;
	double peak;
	std::shared_ptr<ARDOUR::Region> born;
	ARDOUR::samplepos_t from;
	ARDOUR::samplepos_t to;
	std::string before;

	EngineWorkHeld()
		: offset(0), length(0), made(NULL), lead(0), trail(0), peak(0),
			from(0), to(0) {}

	// Files nobody placed go, the way a cancelled import drops its own.
	~EngineWorkHeld()
	{
		if (made == NULL)
			return;
		for (auto const& source : made->sources) {
			std::shared_ptr<ARDOUR::FileSource> file
				= std::dynamic_pointer_cast<ARDOUR::FileSource>(source);
			if (!file)
				continue;
			std::string path = file->path();
			file->DropReferences();
			unlink(path.c_str());
		}
		delete made;
	}
};

static const int kWorkBlock = 65536;

// One block of the clip, both channels. A mono clip fills only the first.
struct WorkBlock {
	std::vector<float> data[2];
	float* ch[2];

	WorkBlock()
	{
		for (int c = 0; c < 2; c++) {
			data[c].resize((size_t)kWorkBlock);
			ch[c] = data[c].data();
		}
	}
};

static bool
work_hold(const char* id, EngineWorkHeld* held)
{
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	held->region = std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	std::shared_ptr<ARDOUR::Track> track
		= track_holding(borrow_session(), region);
	if (!held->region || !track)
		return false;
	held->track = track->name();
	held->offset = region->start().samples();
	held->length = region->length().samples();
	for (uint32_t c = 0; c < held->region->n_channels() && c < 2; c++) {
		std::shared_ptr<ARDOUR::AudioSource> source
			= held->region->audio_source(c);
		if (source)
			held->sources.push_back(source);
	}
	return !held->sources.empty() && held->length > 0;
}

static bool
work_read(const EngineWorkHeld& held, ARDOUR::samplecnt_t at, int count,
	WorkBlock& block)
{
	for (size_t c = 0; c < held.sources.size(); c++) {
		ARDOUR::samplecnt_t got = held.sources[c]->read(block.ch[c],
			held.offset + at, count);
		if (got < 0)
			return false;
		// The file may be a hair shorter than the clip says.
		std::fill(block.ch[c] + got, block.ch[c] + count, 0.f);
	}
	return true;
}

// A stage of the work, as its share of the bar.
static void
work_part(float from, float size)
{
	gPartFrom.store(from);
	gPartSize.store(size);
	gExportDone.store(from);
}

static bool
work_step(double done)
{
	gExportDone.store(gPartFrom.load() + gPartSize.load() * (float)done);
	return !gImportStop.load();
}

struct WorkFile {
	SNDFILE* file;
	int channels;
	std::vector<float> mixed;

	WorkFile(const std::string& path, int channels)
		: channels(channels), mixed((size_t)kWorkBlock * 2)
	{
		SF_INFO info;
		memset(&info, 0, sizeof(info));
		info.samplerate = gRate;
		info.channels = channels;
		info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
		file = sf_open(path.c_str(), SFM_WRITE, &info);
	}

	~WorkFile() { Close(); }

	bool Write(float* const* ch, int count)
	{
		for (int i = 0; i < count; i++) {
			for (int c = 0; c < channels; c++)
				mixed[(size_t)(i * channels + c)] = ch[c][i];
		}
		return sf_writef_float(file, mixed.data(), count) == count;
	}

	bool Close()
	{
		bool ok = file == NULL || sf_close(file) == 0;
		file = NULL;
		return ok;
	}
};

static bool
work_reverse(const EngineWorkHeld& held, WorkFile& out)
{
	WorkBlock block;
	ARDOUR::samplecnt_t left = held.length;
	while (left > 0) {
		int n = (int)std::min(left, (ARDOUR::samplecnt_t)kWorkBlock);
		left -= n;
		if (!work_read(held, left, n, block))
			return false;
		for (size_t c = 0; c < held.sources.size(); c++)
			std::reverse(block.ch[c], block.ch[c] + n);
		if (!out.Write(block.ch, n)
			|| !work_step(1.0 - (double)left / (double)held.length))
			return false;
	}
	return true;
}

static bool
work_pitch(const EngineWorkHeld& held, float semitones, WorkFile& out)
{
	struct Band {
		RubberBandState state;
		~Band() { if (state != NULL) rubberband_delete(state); }
	} band;
	band.state = rubberband_new((unsigned)gRate, (unsigned)out.channels,
		RubberBandOptionProcessOffline | RubberBandOptionPitchHighConsistency
			| RubberBandOptionThreadingNever,
		1.0, pow(2.0, (double)semitones / 12.0));
	if (band.state == NULL)
		return false;
	WorkBlock block;
	WorkBlock shifted;
	const ARDOUR::samplecnt_t step = 4096;
	// It listens to all of it once, then does it.
	for (int pass = 0; pass < 2; pass++) {
		for (ARDOUR::samplecnt_t at = 0; at < held.length; at += step) {
			int n = (int)std::min(step, held.length - at);
			int last = at + n >= held.length ? 1 : 0;
			if (!work_read(held, at, n, block)
				|| !work_step((pass == 0 ? 0.0 : 0.25)
					+ (pass == 0 ? 0.25 : 0.75) * (double)at
						/ (double)held.length))
				return false;
			if (pass == 0) {
				rubberband_study(band.state, block.ch, (unsigned)n, last);
				continue;
			}
			rubberband_process(band.state, block.ch, (unsigned)n, last);
			int ready = 0;
			while ((ready = rubberband_available(band.state)) > 0) {
				unsigned got = rubberband_retrieve(band.state, shifted.ch,
					(unsigned)std::min(ready, kWorkBlock));
				if (got == 0 || !out.Write(shifted.ch, (int)got))
					return got == 0;
			}
		}
	}
	return true;
}

// Writes the new sound to a file in /var/tmp and brings that into the
// session. The home folder is slow for the many small writes of the first.
static bool
work_render(const EngineWork& work, EngineWorkItem& item, float from,
	float size)
{
	EngineWorkHeld& held = *item.held;
	std::string name = held.region->name();
	std::replace(name.begin(), name.end(), '/', '-');
	name.resize(std::min(name.size(), (size_t)80));
	char dir[] = "/var/tmp/mediawerks-XXXXXX";
	if (mkdtemp(dir) == NULL) {
		item.why = "There is no room for temporary files.";
		return false;
	}
	std::string path = std::string(dir) + "/" + name
		+ (work.kind == kWorkReverse ? " reversed.wav" : " shifted.wav");
	bool ok = false;
	{
		WorkFile out(path, (int)held.sources.size());
		work_part(from, size * 0.8f);
		if (out.file != NULL) {
			ok = work.kind == kWorkReverse ? work_reverse(held, out)
				: work_pitch(held, work.semitones, out);
			ok = out.Close() && ok;
		}
	}
	if (ok) {
		work_part(from + size * 0.8f, size * 0.2f);
		held.made = engine_import_read(path.c_str());
		ok = held.made != NULL;
		engine_import_paths(held.made, &item.path[0], &item.path[1]);
	}
	unlink(path.c_str());
	rmdir(dir);
	if (!ok)
		item.why = "The new sound could not be written. The disk may be full.";
	return ok;
}

static bool
work_silence(EngineWorkItem& item)
{
	EngineWorkHeld& held = *item.held;
	const float gate = 0.001f;
	WorkBlock block;
	ARDOUR::samplecnt_t first = -1;
	ARDOUR::samplecnt_t last = -1;
	for (ARDOUR::samplecnt_t at = 0; at < held.length; at += kWorkBlock) {
		int n = (int)std::min((ARDOUR::samplecnt_t)kWorkBlock,
			held.length - at);
		if (!work_read(held, at, n, block)
			|| !work_step((double)at / (double)held.length))
			return false;
		for (int i = 0; i < n; i++) {
			bool heard = false;
			for (size_t c = 0; c < held.sources.size(); c++)
				heard = heard || fabsf(block.ch[c][i]) >= gate;
			if (!heard)
				continue;
			if (first < 0)
				first = at + i;
			last = at + i;
		}
	}
	if (first < 0) {
		item.why = "It is silent from start to end.";
		return false;
	}
	held.lead = first;
	held.trail = held.length - 1 - last;
	return true;
}

static bool
work_loudness(EngineWorkItem& item)
{
	EngineWorkHeld& held = *item.held;
	WorkBlock block;
	uint32_t channels = (uint32_t)held.sources.size();
	ARDOUR::LUFSMeter meter((double)gRate, channels);
	meter.integrate(true);
	const ARDOUR::samplecnt_t step = 4096;
	for (ARDOUR::samplecnt_t at = 0; at < held.length; at += step) {
		int n = (int)std::min(step, held.length - at);
		if (!work_read(held, at, n, block)
			|| !work_step((double)at / (double)held.length))
			return false;
		const float* in[2] = { block.ch[0], block.ch[channels > 1 ? 1 : 0] };
		meter.run(in, (uint32_t)n);
	}
	item.lufs = meter.integrated_loudness();
	if (std::isfinite(item.lufs))
		return true;
	item.why = "It is silent, or too short to measure.";
	return false;
}

static bool
work_peak(EngineWorkItem& item)
{
	EngineWorkHeld& held = *item.held;
	WorkBlock block;
	float peak = 0;
	for (ARDOUR::samplecnt_t at = 0; at < held.length; at += kWorkBlock) {
		int n = (int)std::min((ARDOUR::samplecnt_t)kWorkBlock,
			held.length - at);
		if (!work_read(held, at, n, block)
			|| !work_step((double)at / (double)held.length))
			return false;
		for (size_t c = 0; c < held.sources.size(); c++) {
			for (int i = 0; i < n; i++)
				peak = std::max(peak, fabsf(block.ch[c][i]));
		}
	}
	held.peak = peak;
	if (peak >= 0.0000001f)
		return true;
	item.why = "It is silent.";
	return false;
}

// Everything on the playlist that a consolidate would replace, as text.
static std::string
work_state(const std::shared_ptr<ARDOUR::Playlist>& playlist)
{
	std::string state;
	std::shared_ptr<ARDOUR::RegionList> listed = playlist
		? playlist->region_list() : std::shared_ptr<ARDOUR::RegionList>();
	if (!listed)
		return state;
	for (auto const& region : *listed) {
		if (!region)
			continue;
		state += region->id().to_s() + " "
			+ std::to_string(region->position().samples()) + " "
			+ std::to_string(region->start().samples()) + " "
			+ std::to_string(region->length().samples()) + "\n";
	}
	return state;
}

static bool
work_bounce(const EngineWork& work, EngineWorkItem& item)
{
	EngineWorkHeld& held = *item.held;
	bool replace = work.kind == kWorkConsolidate;
	std::shared_ptr<ARDOUR::Track> track
		= audio_track_named(borrow_session(), held.track.c_str());
	if (!track) {
		item.why = "It is not on an audio track.";
		return false;
	}
	std::string name = "Consolidated";
	if (replace) {
		if (!beat_span_samples(work.start, work.end, &held.from, &held.to))
			return false;
	} else {
		held.from = held.region->position().samples();
		held.to = held.from + held.length;
		name = held.region->name().empty() ? "Bounced" : held.region->name();
	}
	held.before = work_state(track->playlist());
	held.born = bounce_span(track, held.from, held.to, work.processing,
		replace, name.c_str(), replace);
	if (!held.born)
		item.why = "The track could not be bounced.";
	return held.born != NULL;
}

bool
engine_work_run(EngineWork* work)
{
	ImportCount count;
	if (work == NULL || !engine_ok() || borrow_session() == NULL)
		return false;
	ensure_pool();
	Temporal::TempoMap::fetch();
	size_t items = work->items.size();
	bool any = false;
	for (size_t i = 0; i < items && !gImportStop.load(); i++) {
		EngineWorkItem& item = work->items[i];
		item.held = std::make_shared<EngineWorkHeld>();
		float from = (float)i / (float)items;
		float size = 1.f / (float)items;
		work_part(from, size);
		try {
			if (work->kind == kWorkConsolidate)
				item.held->track = item.id;
			else if (!work_hold(item.id.c_str(), item.held.get())) {
				item.why = "It is not an audio clip.";
				continue;
			}
			switch (work->kind) {
				case kWorkReverse:
				case kWorkPitch:
					item.ok = work_render(*work, item, from, size);
					break;
				case kWorkStrip:
					item.ok = work_silence(item);
					break;
				case kWorkNormalize:
					item.ok = work_peak(item);
					break;
				case kWorkLoudness:
					item.ok = work_loudness(item);
					break;
				default:
					item.ok = work_bounce(*work, item);
			}
		} catch (const std::exception& error) {
			item.why = error.what();
		} catch (...) {
			item.why = "The engine stopped it.";
		}
		any = any || item.ok;
	}
	fprintf(stderr, "engine: work %d %s\n", work->kind,
		gImportStop.load() ? "cancelled" : any ? "ready" : "failed");
	return any && !gImportStop.load();
}

static bool
work_place(const EngineWork& work, EngineWorkItem& item)
{
	EngineWorkHeld& held = *item.held;
	if (work.kind == kWorkLoudness)
		return true;
	if (work.kind == kWorkBounce) {
		fill_placement(held.born, &item.placed);
		return true;
	}
	if (work.kind == kWorkConsolidate) {
		std::shared_ptr<ARDOUR::Track> track
			= audio_track_named(borrow_session(), held.track.c_str());
		std::shared_ptr<ARDOUR::Playlist> playlist = track
			? track->playlist() : std::shared_ptr<ARDOUR::Playlist>();
		if (!playlist || work_state(playlist) != held.before) {
			item.why = "The track was changed in the meantime.";
			return false;
		}
		Temporal::timepos_t at(held.from);
		PBD::PropertyList plist;
		plist.add(ARDOUR::Properties::whole_file, false);
		std::shared_ptr<ARDOUR::Region> placed
			= ARDOUR::RegionFactory::create(held.born, plist);
		if (!placed)
			return false;
		cut_span(playlist, at, Temporal::timecnt_t(held.to - held.from));
		playlist->add_region(placed, at);
		fill_placement(placed, &item.placed);
		return true;
	}
	std::shared_ptr<ARDOUR::Playlist> playlist = held.region->playlist();
	std::shared_ptr<ARDOUR::Track> track
		= track_holding(borrow_session(), held.region);
	if (!playlist || !track || held.region->start().samples() != held.offset
		|| held.region->length().samples() != held.length) {
		item.why = "The clip was changed in the meantime.";
		return false;
	}
	ARDOUR::samplepos_t position = held.region->position().samples();
	if (work.kind == kWorkNormalize) {
		held.region->normalize((float)held.peak, 0.f);
		item.scale = held.region->scale_amplitude();
		return true;
	}
	if (work.kind == kWorkStrip) {
		item.start_beats = samples_to_beats((double)(position + held.lead));
		item.offset_beats = samples_to_beats((double)(held.offset + held.lead));
		item.length_beats = samples_to_beats(
			(double)(held.length - held.lead - held.trail));
		return true;
	}
	double beat = Temporal::DoubleableBeats(Temporal::TempoMap::read()
		->quarters_at_sample(position)).to_double();
	EngineImport* made = held.made;
	held.made = NULL;
	if (!engine_import_place(made, track->name().c_str(), beat, &item.placed)) {
		item.why = "The new clip could not be placed.";
		return false;
	}
	playlist->remove_region(held.region);
	return true;
}

int
engine_work_place(EngineWork* work)
{
	if (work == NULL || !engine_ok() || borrow_session() == NULL)
		return 0;
	ensure_pool();
	Temporal::TempoMap::fetch();
	int placed = 0;
	for (size_t i = 0; i < work->items.size(); i++) {
		EngineWorkItem& item = work->items[i];
		if (!item.ok)
			continue;
		try {
			item.ok = work_place(*work, item);
		} catch (const std::exception& error) {
			item.ok = false;
			item.why = error.what();
		} catch (...) {
			item.ok = false;
		}
		if (item.ok)
			placed++;
	}
	collect_arrangement(borrow_session(), gRate);
	fprintf(stderr, "engine: work %d placed %d of %d\n", work->kind, placed,
		(int)work->items.size());
	return placed;
}

bool
engine_uncombine_region(const char* id)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: uncombine refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (session == NULL || !region || !region->playlist()
		|| region->playlist()->data_type() != ARDOUR::DataType::AUDIO) {
		fprintf(stderr, "engine: uncombine refused\n");
		return false;
	}
	const ARDOUR::SourceList& sources = region->sources();
	std::shared_ptr<ARDOUR::PlaylistSource> compound;
	if (!sources.empty())
		compound = std::dynamic_pointer_cast<ARDOUR::PlaylistSource>(sources[0]);
	if (!compound) {
		fprintf(stderr, "engine: uncombine refused\n");
		return false;
	}
	ensure_pool();
	// uncombine records a diff on the restored regions. That asserts
	// unless a reversible command is already open.
	session->begin_reversible_command("uncombine");
	try {
		Temporal::TempoMap::fetch();
		std::string name = region->name();
		region->playlist()->uncombine(region);
		session->commit_reversible_command();
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: uncombine %s\n", name.c_str());
		return true;
	} catch (const std::exception& error) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: uncombine failed %s\n", error.what());
		return false;
	} catch (...) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: uncombine failed\n");
		return false;
	}
}

static bool
shift_track(const char* track, double beat, double length, int remove)
{
	if (track == NULL || track[0] == '\0' || length < 0.05 || !engine_ok()) {
		fprintf(stderr, "engine: %s refused\n", remove ? "remove time" : "insert time");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Track> held = audio_track_named(session, track);
	std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
	ARDOUR::samplepos_t start = 0;
	ARDOUR::samplepos_t end = 0;
	if (session == NULL || !held || !held->playlist() || !route
		|| !beat_span_samples(beat, beat + length, &start, &end)) {
		fprintf(stderr, "engine: %s refused\n", remove ? "remove time" : "insert time");
		return false;
	}
	ensure_pool();
	// Route::shift records an automation memento and asserts without a command.
	session->begin_reversible_command(remove ? "remove time" : "insert time");
	try {
		Temporal::TempoMap::fetch();
		Temporal::timepos_t at(start);
		Temporal::timecnt_t span(end - start);
		std::shared_ptr<ARDOUR::Playlist> playlist = held->playlist();
		if (remove) {
			cut_span(playlist, at, span);
			playlist->shift(at, -span, true);
			route->shift(at, -span);
		} else {
			playlist->shift(at, span, true);
			route->shift(at, span);
		}
		session->commit_reversible_command();
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: %s %s %.2f %.2f\n",
			remove ? "remove time" : "insert time", track, beat, length);
		return true;
	} catch (const std::exception& error) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: %s failed %s\n",
			remove ? "remove time" : "insert time", error.what());
		return false;
	} catch (...) {
		session->abort_reversible_command();
		fprintf(stderr, "engine: %s failed\n", remove ? "remove time" : "insert time");
		return false;
	}
}

bool
engine_insert_time(const char* track, double beat, double length)
{
	return shift_track(track, beat, length, 0);
}

bool
engine_remove_time(const char* track, double beat, double length)
{
	return shift_track(track, beat, length, 1);
}

static std::shared_ptr<ARDOUR::Track>
playlist_track(const char* track)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL || track == NULL)
		return std::shared_ptr<ARDOUR::Track>();
	ensure_pool();
	Temporal::TempoMap::fetch();
	return std::dynamic_pointer_cast<ARDOUR::Track>(
		route_named(session, track));
}

std::vector<EnginePlaylist>
engine_playlists(const char* track)
{
	std::vector<EnginePlaylist> found;
	std::shared_ptr<ARDOUR::Track> held = playlist_track(track);
	if (!held)
		return found;
	std::vector<std::shared_ptr<ARDOUR::Playlist> > lists
		= borrow_session()->playlists()->playlists_for_track(held);
	for (auto const& list : lists) {
		if (!list || list->hidden())
			continue;
		EnginePlaylist item;
		item.id = list->id().to_s();
		item.name = list->name();
		item.current = list == held->playlist();
		found.push_back(item);
	}
	std::sort(found.begin(), found.end(),
		[](const EnginePlaylist& a, const EnginePlaylist& b) {
			return PBD::naturally_less(a.name.c_str(), b.name.c_str());
		});
	return found;
}

bool
engine_new_playlist(const char* track, int copy)
{
	std::shared_ptr<ARDOUR::Track> held = playlist_track(track);
	if (!held || borrow_session()->actively_recording()) {
		fprintf(stderr, "engine: playlist refused\n");
		return false;
	}
	try {
		if ((copy ? held->use_copy_playlist()
				: held->use_new_playlist(held->data_type())) != 0)
			return false;
	} catch (...) {
		return false;
	}
	fprintf(stderr, "engine: playlist %s %s\n", copy ? "copy" : "new",
		held->playlist()->name().c_str());
	return true;
}

bool
engine_use_playlist(const char* track, const char* id)
{
	std::shared_ptr<ARDOUR::Track> held = playlist_track(track);
	if (!held || id == NULL || borrow_session()->actively_recording())
		return false;
	std::shared_ptr<ARDOUR::Playlist> list
		= borrow_session()->playlists()->by_id(PBD::ID(id));
	if (!list || list->data_type() != held->data_type())
		return false;
	if (list == held->playlist())
		return true;
	if (held->use_playlist(held->data_type(), list) != 0)
		return false;
	fprintf(stderr, "engine: playlist use %s\n", list->name().c_str());
	return true;
}

bool
engine_rename_playlist(const char* track, const char* name)
{
	std::shared_ptr<ARDOUR::Track> held = playlist_track(track);
	if (!held || !held->playlist() || name == NULL || name[0] == '\0'
		|| borrow_session()->playlists()->by_name(name))
		return false;
	held->playlist()->set_name(name);
	borrow_session()->set_dirty();
	return true;
}

bool
engine_tempo_from_bar(double start_beat, double end_beat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: tempo from refused\n");
		return false;
	}
	ARDOUR::samplepos_t start = 0;
	ARDOUR::samplepos_t end = 0;
	if (!beat_span_samples(start_beat, end_beat, &start, &end)) {
		fprintf(stderr, "engine: tempo from refused\n");
		return false;
	}
	Temporal::TempoMap::SharedPtr current = Temporal::TempoMap::read();
	if (!current) {
		fprintf(stderr, "engine: tempo from refused\n");
		return false;
	}
	double bars = current->meter_at(Temporal::timepos_t(start)).divisions_per_bar();
	if (bars < 1)
		bars = 4;
	int rate = gRate > 0 ? gRate : 48000;
	double bpm = (60.0 * (double)rate * bars) / (double)(end - start);
	if (bpm < 20.0)
		bpm = 20.0;
	if (bpm > 320.0)
		bpm = 320.0;
	ensure_pool();
	try {
		Temporal::TempoMap::WritableSharedPtr map = Temporal::TempoMap::write_copy();
		if (!map) {
			fprintf(stderr, "engine: tempo from failed\n");
			return false;
		}
		Temporal::TempoMap::set(map);
		Temporal::Tempo const& have = map->tempo_at(Temporal::timepos_t());
		map->set_tempo(Temporal::Tempo(bpm, have.end_note_types_per_minute(), have.note_type()),
			Temporal::timepos_t());
		Temporal::TempoMap::update(map);
	} catch (const std::exception& error) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: tempo from failed %s\n", error.what());
		return false;
	} catch (...) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: tempo from failed\n");
		return false;
	}
	refresh_bpm();
	fprintf(stderr, "engine: tempo from %.2f\n", gBpm);
	return true;
}

// ---- what undo needs besides the song ----

struct EngineHeld {
	struct Note {
		double	at;
		double	length;
		int		pitch;
		int		velocity;
		int		off;
		int		channel;

		bool Same(const Note& other) const
		{
			return pitch == other.pitch && velocity == other.velocity
				&& off == other.off && channel == other.channel
				&& fabs(at - other.at) < 0.0006
				&& fabs(length - other.length) < 0.0006;
		}

		bool operator<(const Note& other) const
		{
			if (at != other.at)
				return at < other.at;
			if (pitch != other.pitch)
				return pitch < other.pitch;
			if (channel != other.channel)
				return channel < other.channel;
			if (velocity != other.velocity)
				return velocity < other.velocity;
			return length < other.length;
		}
	};
	struct Patch {
		double	at;
		int		channel;
		int		program;
		int		bank;

		bool Same(const Patch& other) const
		{
			return channel == other.channel && program == other.program
				&& bank == other.bank && fabs(at - other.at) < 0.0006;
		}
	};
	struct Region {
		std::string				name;
		bool					locked;
		bool					opaque;
		bool					sync;
		double					syncAt;
		uint64_t				group;
		int						layer;
		int64_t					fadeIn;
		int64_t					fadeOut;
		std::shared_ptr<ARDOUR::AutomationList>	envelope;
		std::vector<Note>		notes;
		std::vector<Patch>		patches;
	};
	// A clip that did not change is shared by all the steps that have it.
	std::map<std::string, std::shared_ptr<const Region> >	regions;
};

static double
to_beats(const Temporal::Beats& beats)
{
	return Temporal::DoubleableBeats(beats).to_double();
}

static EngineHeld::Note
held_note(const Evoral::Sequence<Temporal::Beats>::NotePtr& note)
{
	EngineHeld::Note held;
	held.at = to_beats(note->time());
	held.length = to_beats(note->length());
	held.pitch = note->note();
	held.velocity = note->velocity();
	held.off = note->off_velocity();
	held.channel = note->channel();
	return held;
}

static EngineHeld::Patch
held_patch(const Evoral::Sequence<Temporal::Beats>::PatchChangePtr& patch)
{
	EngineHeld::Patch held;
	held.at = to_beats(patch->time());
	held.channel = patch->channel();
	held.program = patch->program();
	held.bank = patch->bank();
	return held;
}

// Lowest first, the way they are stacked.
static std::vector<std::shared_ptr<ARDOUR::Region> >
stacked_regions(const std::shared_ptr<ARDOUR::Playlist>& playlist)
{
	std::vector<std::shared_ptr<ARDOUR::Region> > found;
	std::shared_ptr<ARDOUR::RegionList> listed = playlist->region_list();
	if (listed) {
		for (auto const& region : *listed) {
			if (region)
				found.push_back(region);
		}
	}
	std::stable_sort(found.begin(), found.end(),
		[](const std::shared_ptr<ARDOUR::Region>& a,
			const std::shared_ptr<ARDOUR::Region>& b) {
			return a->layering_index() < b->layering_index();
		});
	return found;
}

static EngineHeld::Region
held_region(const std::shared_ptr<ARDOUR::Region>& region, int layer)
{
	EngineHeld::Region held;
	held.name = region->name();
	held.locked = region->locked();
	held.opaque = region->opaque();
	held.sync = region->sync_marked();
	held.syncAt = 0;
	if (held.sync) {
		int way = 0;
		Temporal::timecnt_t offset = region->sync_offset(way);
		held.syncAt = (double)offset.samples() * way;
	}
	held.group = region->region_group();
	held.layer = layer;
	held.fadeIn = 0;
	held.fadeOut = 0;
	std::shared_ptr<ARDOUR::AudioRegion> audio
		= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
	if (audio) {
		held.fadeIn = audio->fade_in_length().samples();
		held.fadeOut = audio->fade_out_length().samples();
		if (audio->envelope())
			held.envelope.reset(
				new ARDOUR::AutomationList(*audio->envelope()));
	}
	std::shared_ptr<ARDOUR::MidiRegion> midi
		= std::dynamic_pointer_cast<ARDOUR::MidiRegion>(region);
	if (midi && midi->model()) {
		for (auto const& note : midi->model()->notes()) {
			if (note)
				held.notes.push_back(held_note(note));
		}
		// Notes that start together come in any order.
		std::sort(held.notes.begin(), held.notes.end());
		for (auto const& patch : midi->model()->patch_changes()) {
			if (patch)
				held.patches.push_back(held_patch(patch));
		}
	}
	return held;
}

template<typename Item>
static bool
all_same(const std::vector<Item>& a, const std::vector<Item>& b)
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); i++) {
		if (!a[i].Same(b[i]))
			return false;
	}
	return true;
}

static bool
envelope_same(const std::shared_ptr<ARDOUR::AutomationList>& a,
	const std::shared_ptr<ARDOUR::AutomationList>& b)
{
	if (!a || !b)
		return !a && !b;
	return !(static_cast<const Evoral::ControlList&>(*a)
		!= static_cast<const Evoral::ControlList&>(*b));
}

static bool
region_same(const EngineHeld::Region& one, const EngineHeld::Region& two)
{
	return &one == &two || (one.name == two.name
		&& one.locked == two.locked && one.opaque == two.opaque
		&& one.sync == two.sync && fabs(one.syncAt - two.syncAt) <= 1
		&& one.group == two.group && one.layer == two.layer
		&& one.fadeIn == two.fadeIn && one.fadeOut == two.fadeOut
		&& envelope_same(one.envelope, two.envelope)
		&& all_same(one.notes, two.notes)
		&& all_same(one.patches, two.patches));
}

std::shared_ptr<const EngineHeld>
engine_hold()
{
	static std::weak_ptr<const EngineHeld> sLast;
	std::shared_ptr<const EngineHeld> last = sLast.lock();
	std::shared_ptr<EngineHeld> held(new EngineHeld);
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL)
		return held;
	ensure_pool();
	Temporal::TempoMap::fetch();
	std::shared_ptr<ARDOUR::RouteList const> tracks = session->get_tracks();
	for (auto const& route : *tracks) {
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		if (!track || !track->playlist())
			continue;
		std::vector<std::shared_ptr<ARDOUR::Region> > regions
			= stacked_regions(track->playlist());
		for (size_t i = 0; i < regions.size(); i++) {
			std::string id = regions[i]->id().to_s();
			std::shared_ptr<const EngineHeld::Region> now(
				new EngineHeld::Region(held_region(regions[i], (int)i)));
			if (last) {
				auto was = last->regions.find(id);
				if (was != last->regions.end()
					&& region_same(*was->second, *now))
					now = was->second;
			}
			held->regions[id] = now;
		}
	}
	sLast = held;
	return held;
}

bool
engine_held_same(const std::shared_ptr<const EngineHeld>& a,
	const std::shared_ptr<const EngineHeld>& b)
{
	if (a == b)
		return true;
	if (!a || !b || a->regions.size() != b->regions.size())
		return false;
	for (auto i = a->regions.begin(), j = b->regions.begin();
		i != a->regions.end(); ++i, ++j) {
		if (i->first != j->first || !region_same(*i->second, *j->second))
			return false;
	}
	return true;
}

// Makes the model hold these notes and program changes. Those that are
// right already are left alone.
static bool
put_back_notes(const std::shared_ptr<ARDOUR::MidiModel>& model,
	const EngineHeld::Region& held)
{
	typedef Evoral::Sequence<Temporal::Beats>::NotePtr NotePtr;
	typedef Evoral::Sequence<Temporal::Beats>::PatchChangePtr PatchPtr;
	bool changed = false;
	std::vector<EngineHeld::Note> notes = held.notes;
	std::vector<NotePtr> extra;
	for (auto const& note : model->notes()) {
		if (!note)
			continue;
		EngineHeld::Note now = held_note(note);
		size_t i = 0;
		while (i < notes.size() && !notes[i].Same(now))
			i++;
		if (i < notes.size())
			notes.erase(notes.begin() + i);
		else
			extra.push_back(note);
	}
	if (!extra.empty() || !notes.empty()) {
		ARDOUR::MidiModel::NoteDiffCommand* cmd
			= model->new_note_diff_command("undo");
		for (size_t i = 0; i < extra.size(); i++)
			cmd->remove(extra[i]);
		for (size_t i = 0; i < notes.size(); i++) {
			NotePtr note(new Evoral::Note<Temporal::Beats>(
				(uint8_t)notes[i].channel,
				Temporal::Beats::from_double(notes[i].at),
				Temporal::Beats::from_double(notes[i].length),
				(uint8_t)notes[i].pitch, (uint8_t)notes[i].velocity));
			note->set_off_velocity((uint8_t)notes[i].off);
			cmd->add(note);
		}
		model->apply_diff_command_only(cmd);
		delete cmd;
		changed = true;
	}
	std::vector<EngineHeld::Patch> patches = held.patches;
	std::vector<PatchPtr> spare;
	for (auto const& patch : model->patch_changes()) {
		if (!patch)
			continue;
		EngineHeld::Patch now = held_patch(patch);
		size_t i = 0;
		while (i < patches.size() && !patches[i].Same(now))
			i++;
		if (i < patches.size())
			patches.erase(patches.begin() + i);
		else
			spare.push_back(patch);
	}
	if (!spare.empty() || !patches.empty()) {
		ARDOUR::MidiModel::PatchChangeDiffCommand* cmd
			= model->new_patch_change_diff_command("undo");
		for (size_t i = 0; i < spare.size(); i++)
			cmd->remove(spare[i]);
		for (size_t i = 0; i < patches.size(); i++) {
			cmd->add(PatchPtr(new Evoral::PatchChange<Temporal::Beats>(
				Temporal::Beats::from_double(patches[i].at),
				(uint8_t)patches[i].channel, (uint8_t)patches[i].program,
				patches[i].bank)));
		}
		model->apply_diff_command_only(cmd);
		delete cmd;
		changed = true;
	}
	return changed;
}

static void
put_back_layers(ARDOUR::Session* session, const EngineHeld& held)
{
	std::shared_ptr<ARDOUR::RouteList const> tracks = session->get_tracks();
	for (auto const& route : *tracks) {
		std::shared_ptr<ARDOUR::Track> track
			= std::dynamic_pointer_cast<ARDOUR::Track>(route);
		if (!track || !track->playlist())
			continue;
		std::vector<std::shared_ptr<ARDOUR::Region> > regions
			= stacked_regions(track->playlist());
		auto layer = [&held](const std::shared_ptr<ARDOUR::Region>& region) {
			auto found = held.regions.find(region->id().to_s());
			return found == held.regions.end() ? INT_MAX
				: found->second->layer;
		};
		auto below = [&layer](const std::shared_ptr<ARDOUR::Region>& a,
			const std::shared_ptr<ARDOUR::Region>& b) {
			return layer(a) < layer(b);
		};
		if (std::is_sorted(regions.begin(), regions.end(), below))
			continue;
		std::stable_sort(regions.begin(), regions.end(), below);
		for (size_t i = 0; i < regions.size(); i++)
			track->playlist()->raise_region_to_top(regions[i]);
	}
}

// The engine does nothing when a cleared sync point is set to the place it
// had before, so it goes by way of another.
static void
put_sync(const std::shared_ptr<ARDOUR::Region>& region, ARDOUR::samplepos_t at)
{
	if (!region->sync_marked())
		region->set_sync_position(Temporal::timepos_t(at + 1));
	region->set_sync_position(Temporal::timepos_t(at));
}

void
engine_put_back(const std::shared_ptr<const EngineHeld>& held, bool after)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL || !held)
		return;
	ensure_pool();
	Temporal::TempoMap::fetch();
	try {
		for (auto const& item : held->regions) {
			const EngineHeld::Region& want = *item.second;
			std::shared_ptr<ARDOUR::Region> region
				= ARDOUR::RegionFactory::region_by_id(PBD::ID(item.first));
			if (!region)
				continue;
			if (!after) {
				// A lock would keep the clip from going back.
				if (region->locked() && !want.locked)
					region->set_locked(false);
				if (region->name() != want.name)
					region->set_name(want.name);
				std::shared_ptr<ARDOUR::MidiRegion> midi
					= std::dynamic_pointer_cast<ARDOUR::MidiRegion>(region);
				if (midi && midi->model()
					&& put_back_notes(midi->model(), want))
					fprintf(stderr, "engine: midi notes back %s\n",
						want.name.c_str());
				continue;
			}
			EngineHeld::Region now = held_region(region, 0);
			if (now.opaque != want.opaque)
				region->set_opaque(want.opaque);
			if (now.sync && !want.sync)
				region->clear_sync_position();
			else if (want.sync
				&& (!now.sync || fabs(now.syncAt - want.syncAt) > 1)) {
				put_sync(region, (ARDOUR::samplepos_t)(
					region->position().samples() + want.syncAt));
			}
			// The low bit is Region::Explicit, set by hand.
			const uint64_t explicitly = 1;
			if (now.group != want.group) {
				bool byHand = (want.group & explicitly) != 0;
				if ((want.group & ~explicitly) != 0)
					region->set_region_group(want.group, byHand);
				else
					region->unset_region_group(byHand);
			}
			std::shared_ptr<ARDOUR::AudioRegion> audio
				= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
			if (audio) {
				if (want.fadeIn > 0 && now.fadeIn != want.fadeIn)
					audio->set_fade_in_length(want.fadeIn);
				if (want.fadeOut > 0 && now.fadeOut != want.fadeOut)
					audio->set_fade_out_length(want.fadeOut);
				if (want.envelope && now.envelope
					&& !envelope_same(now.envelope, want.envelope))
					*audio->envelope() = *want.envelope;
			}
			if (now.locked != want.locked)
				region->set_locked(want.locked);
		}
		if (after)
			put_back_layers(session, *held);
		collect_arrangement(session, gRate);
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: put back failed %s\n", error.what());
	} catch (...) {
		fprintf(stderr, "engine: put back failed\n");
	}
}

struct EngineTimeline {
	struct Shape {
		std::string			id;
		Temporal::timepos_t	position;
		Temporal::timepos_t	start;
		Temporal::timecnt_t	length;
	};
	std::unique_ptr<XMLNode>	marks;
	std::unique_ptr<XMLNode>	tempo;
	// By playlist. Only those no track is using.
	std::map<std::string, std::vector<Shape> >	lists;
};

std::shared_ptr<const EngineTimeline>
engine_hold_timeline()
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL)
		return std::shared_ptr<const EngineTimeline>();
	ensure_pool();
	Temporal::TempoMap::fetch();
	std::shared_ptr<EngineTimeline> held(new EngineTimeline);
	held->marks.reset(&session->locations()->get_state());
	held->tempo.reset(&Temporal::TempoMap::read()->get_state());
	std::vector<std::shared_ptr<ARDOUR::Playlist> > lists
		= session->playlists()->get_unused();
	for (auto const& list : lists) {
		std::vector<EngineTimeline::Shape>& shapes
			= held->lists[list->id().to_s()];
		std::vector<std::shared_ptr<ARDOUR::Region> > regions
			= stacked_regions(list);
		for (size_t i = 0; i < regions.size(); i++) {
			EngineTimeline::Shape shape;
			shape.id = regions[i]->id().to_s();
			shape.position = regions[i]->position();
			shape.start = regions[i]->start();
			shape.length = regions[i]->length();
			shapes.push_back(shape);
		}
	}
	return held;
}

static void
put_back_list(const std::shared_ptr<ARDOUR::Playlist>& list,
	const std::vector<EngineTimeline::Shape>& shapes)
{
	std::set<std::string> wanted;
	for (size_t i = 0; i < shapes.size(); i++)
		wanted.insert(shapes[i].id);
	std::vector<std::shared_ptr<ARDOUR::Region> > regions
		= stacked_regions(list);
	for (size_t i = 0; i < regions.size(); i++) {
		if (wanted.count(regions[i]->id().to_s()) == 0)
			list->remove_region(regions[i]);
	}
	for (size_t i = 0; i < shapes.size(); i++) {
		const EngineTimeline::Shape& shape = shapes[i];
		std::shared_ptr<ARDOUR::Region> region
			= ARDOUR::RegionFactory::region_by_id(PBD::ID(shape.id));
		if (!region)
			continue;
		if (region->playlist() != list)
			list->add_region(region, shape.position, 1, false);
		// Shorter first, or the start may not fit in the file.
		if (shape.length < region->length())
			region->set_length(shape.length);
		if (region->start() != shape.start)
			region->set_start(shape.start);
		if (region->length() != shape.length)
			region->set_length(shape.length);
		if (region->position() != shape.position)
			region->set_position(shape.position);
	}
}

void
engine_put_back_timeline(const std::shared_ptr<const EngineTimeline>& held)
{
	ARDOUR::Session* session = engine_ok() ? borrow_session() : NULL;
	if (session == NULL || !held)
		return;
	ensure_pool();
	try {
		Temporal::TempoMap::WritableSharedPtr map
			= Temporal::TempoMap::write_copy();
		map->set_state(*held->tempo, PBD::Stateful::current_state_version);
		Temporal::TempoMap::update(map);
		Temporal::TempoMap::fetch();
		session->locations()->set_state(*held->marks,
			PBD::Stateful::current_state_version);
		for (auto const& item : held->lists) {
			std::shared_ptr<ARDOUR::Playlist> list
				= session->playlists()->by_id(PBD::ID(item.first));
			if (list)
				put_back_list(list, item.second);
		}
		session->set_dirty();
		refresh_bpm();
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: timeline back\n");
	} catch (const std::exception& error) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: timeline back failed %s\n", error.what());
	} catch (...) {
		Temporal::TempoMap::abort_update();
		fprintf(stderr, "engine: timeline back failed\n");
	}
}

int
engine_region_flag(const char* id, int op)
{
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (!region || op > 1)
		return -1;
	return op == 0 ? region->locked() : region->opaque();
}

bool
engine_region_op(const char* id, int op, double beat)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: region op refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (session == NULL || !region || !region->playlist()) {
		fprintf(stderr, "engine: region op refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::Playlist> playlist = region->playlist();
		const char* what = "op";
		if (op == 0) {
			region->set_locked(!region->locked());
			what = region->locked() ? "lock on" : "lock off";
		} else if (op == 1) {
			region->set_opaque(!region->opaque());
			what = region->opaque() ? "opaque on" : "opaque off";
		} else if (op == 2) {
			Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
			put_sync(region, beat_samples(map, beat));
			what = "sync";
		} else if (op == 3) {
			region->clear_sync_position();
			what = "sync clear";
		} else if (op == 4) {
			playlist->raise_region(region);
			what = "raise";
		} else if (op == 5) {
			playlist->lower_region(region);
			what = "lower";
		} else if (op == 6) {
			playlist->raise_region_to_top(region);
			what = "raise top";
		} else if (op == 7) {
			playlist->lower_region_to_bottom(region);
			what = "lower bottom";
		} else if (op == 8) {
			region->move_to_natural_position();
			what = "natural";
		} else if (op == 9) {
			std::shared_ptr<ARDOUR::AudioRegion> audio
				= std::dynamic_pointer_cast<ARDOUR::AudioRegion>(region);
			if (!audio) {
				fprintf(stderr, "engine: region op refused\n");
				return false;
			}
			audio->set_default_envelope();
			what = "envelope";
		} else {
			fprintf(stderr, "engine: region op refused\n");
			return false;
		}
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: region %s %s\n", what, region->name().c_str());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: region op failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: region op failed\n");
		return false;
	}
}

bool
engine_repeat_region(const char* id, int times, int fill)
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: duplicate refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Region> region = region_id(id);
	if (session == NULL || !region || !region->playlist()) {
		fprintf(stderr, "engine: duplicate refused\n");
		return false;
	}
	if (!fill) {
		if (times < 1)
			times = 1;
		if (times > 32)
			times = 32;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::timepos_t position = region->position() + region->length();
		if (fill) {
			// Up to the end of the session, or of the longest track when
			// that is later or no session end is set.
			ARDOUR::samplepos_t last = session->current_end_sample();
			std::shared_ptr<ARDOUR::RouteList const> routes
				= session->get_tracks();
			for (auto const& route : *routes) {
				std::shared_ptr<ARDOUR::Track> track
					= std::dynamic_pointer_cast<ARDOUR::Track>(route);
				if (!track || !track->playlist())
					continue;
				last = std::max(last,
					track->playlist()->get_extent().second.samples());
			}
			Temporal::timepos_t end(last);
			if (end <= position) {
				fprintf(stderr, "engine: fill refused, no room\n");
				return false;
			}
			Temporal::timecnt_t cap(region->length().samples() * 31);
			Temporal::timepos_t limit = position + cap;
			if (end > limit)
				end = limit;
			region->playlist()->duplicate_until(region, position, region->length(), end);
			fprintf(stderr, "engine: fill %s\n", region->name().c_str());
		} else {
			region->playlist()->duplicate(region, position, (float)times);
			fprintf(stderr, "engine: duplicate %s %d\n", region->name().c_str(), times);
		}
		collect_arrangement(session, gRate);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: duplicate failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: duplicate failed\n");
		return false;
	}
}

bool
engine_sequence_track(const char* track)
{
	if (track == NULL || track[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: sequence refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Track> held = audio_track_named(session, track);
	if (session == NULL || !held || !held->playlist()) {
		fprintf(stderr, "engine: sequence refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		std::shared_ptr<ARDOUR::RegionList> listed = held->playlist()->region_list();
		std::vector<std::shared_ptr<ARDOUR::Region> > regions;
		if (listed) {
			for (auto const& region : *listed) {
				if (!region || region->whole_file() || region->locked()
					|| region->position_locked())
					continue;
				regions.push_back(region);
			}
		}
		std::sort(regions.begin(), regions.end(),
			[](const std::shared_ptr<ARDOUR::Region>& a,
				const std::shared_ptr<ARDOUR::Region>& b) {
				return a->position() < b->position();
			});
		if (regions.empty()) {
			fprintf(stderr, "engine: sequence refused\n");
			return false;
		}
		Temporal::timepos_t at = regions[0]->position();
		for (size_t i = 0; i < regions.size(); i++) {
			if (i > 0)
				regions[i]->set_position(at);
			at = regions[i]->position() + regions[i]->length();
		}
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: sequence %s %d\n", track, (int)regions.size());
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: sequence failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: sequence failed\n");
		return false;
	}
}

bool
engine_separate_range(const char* track, double start_beat, double end_beat)
{
	if (track == NULL || track[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: separate refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Track> held = audio_track_named(session, track);
	ARDOUR::samplepos_t start = 0;
	ARDOUR::samplepos_t end = 0;
	if (session == NULL || !held || !held->playlist()
		|| !beat_span_samples(start_beat, end_beat, &start, &end)) {
		fprintf(stderr, "engine: separate refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		held->playlist()->partition(Temporal::timepos_t(start), Temporal::timepos_t(end), false);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: separate %s %.2f %.2f\n", track, start_beat, end_beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: separate failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: separate failed\n");
		return false;
	}
}

bool
engine_section(double start_beat, double end_beat, double to_beat, int op)
{
	if (!engine_ok() || op < 0 || op > 2) {
		fprintf(stderr, "engine: section refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	ARDOUR::samplepos_t start = 0;
	ARDOUR::samplepos_t end = 0;
	if (session == NULL || !beat_span_samples(start_beat, end_beat, &start, &end)) {
		fprintf(stderr, "engine: section refused\n");
		return false;
	}
	ensure_pool();
	try {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplepos_t to = beat_samples(map, to_beat);
		ARDOUR::SectionOperation kind = ARDOUR::CopyPasteSection;
		const char* label = "copy";
		if (op == 1) {
			kind = ARDOUR::CutPasteSection;
			label = "move";
		} else if (op == 2) {
			kind = ARDOUR::DeleteSection;
			label = "delete";
		}
		session->cut_copy_section(Temporal::timepos_t(start), Temporal::timepos_t(end),
			Temporal::timepos_t(to), kind);
		collect_arrangement(session, gRate);
		fprintf(stderr, "engine: section %s %.2f %.2f to %.2f\n",
			label, start_beat, end_beat, to_beat);
		return true;
	} catch (const std::exception& error) {
		fprintf(stderr, "engine: section failed %s\n", error.what());
		return false;
	} catch (...) {
		fprintf(stderr, "engine: section failed\n");
		return false;
	}
}

bool
engine_play_preroll(double beat)
{
	if (!engine_ok() || mixing_down()) {
		fprintf(stderr, "engine: preroll refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: preroll refused\n");
		return false;
	}
	Temporal::TempoMap::fetch();
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (!map) {
		fprintf(stderr, "engine: preroll refused\n");
		return false;
	}
	ensure_pool();
	ARDOUR::samplepos_t at = beat_samples(map, beat);
	ARDOUR::samplecnt_t preroll = session->preroll_samples(at);
	ARDOUR::samplepos_t from = at > preroll ? at - preroll : 0;
	session->request_locate(from, false, ARDOUR::MustRoll);
	session->set_requested_return_sample(at);
	fprintf(stderr, "engine: preroll %.2f from %lld\n", beat, (long long)from);
	return true;
}

bool
engine_roll_return(double start_beat, double return_beat)
{
	if (!engine_ok() || mixing_down()) {
		fprintf(stderr, "engine: return refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
	if (session == NULL || !map) {
		fprintf(stderr, "engine: return refused\n");
		return false;
	}
	ensure_pool();
	Temporal::TempoMap::fetch();
	map = Temporal::TempoMap::read();
	ARDOUR::samplepos_t start = beat_samples(map, start_beat);
	ARDOUR::samplepos_t back = beat_samples(map, return_beat);
	session->request_roll_at_and_return(start, back);
	fprintf(stderr, "engine: return %.2f to %.2f\n", start_beat, return_beat);
	return true;
}

bool
engine_solo_selection(const char* track, int roll, double start_beat, double end_beat)
{
	if (track == NULL || track[0] == '\0' || !engine_ok()) {
		fprintf(stderr, "engine: solo refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	std::shared_ptr<ARDOUR::Route> route = route_named(session, track);
	if (session == NULL || !route) {
		fprintf(stderr, "engine: solo refused\n");
		return false;
	}
	ensure_pool();
	ARDOUR::StripableList list;
	list.push_back(route);
	session->solo_selection(list, true);
	if (roll) {
		Temporal::TempoMap::fetch();
		Temporal::TempoMap::SharedPtr map = Temporal::TempoMap::read();
		ARDOUR::samplepos_t start = beat_samples(map, start_beat);
		ARDOUR::samplepos_t end = beat_samples(map, end_beat);
		if (end > start + 64)
			session->request_bounded_roll(start, end);
		else
			session->request_roll(ARDOUR::TRS_UI);
	}
	fprintf(stderr, "engine: solo %s\n", track);
	return true;
}

bool
engine_midi_panic()
{
	if (!engine_ok()) {
		fprintf(stderr, "engine: panic refused\n");
		return false;
	}
	ARDOUR::Session* session = ready_session();
	if (session == NULL) {
		fprintf(stderr, "engine: panic refused\n");
		return false;
	}
	ensure_pool();
	session->midi_panic();
	fprintf(stderr, "engine: panic\n");
	return true;
}

void
engine_apply_options()
{
	if (ARDOUR::Config == NULL)
		return;
	Options chosen = options();
	ARDOUR::Config->set_periodic_safety_backups(chosen.backup);
	ARDOUR::Config->set_use_click_emphasis(chosen.clickAccent);
	ARDOUR::Config->set_click_record_only(chosen.clickOnlyRecording);
	// MIDI tracks play what comes in either way.
	ARDOUR::Config->set_monitoring_model(chosen.hearArmed
		? ARDOUR::SoftwareMonitoring : ARDOUR::ExternalMonitoring);
}

// Ardour has no key signature and no length in bars.
static const char* kSongNode = "MediaWerks";

static std::string
song_key(ARDOUR::Session* session, int* bars)
{
	std::string key;
	*bars = 0;
	XMLNode* node = session->extra_xml(kSongNode);
	if (node != NULL) {
		node->get_property("key", key);
		node->get_property("bars", *bars);
	}
	return key.empty() ? "C" : key;
}

void
engine_song_info(Song* song)
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return;
	ARDOUR::SessionMetadata* info = ARDOUR::SessionMetadata::Metadata();
	song->title = info->title().c_str();
	song->artist = info->artist().c_str();
	song->album = info->album().c_str();
	song->genre = info->genre().c_str();
	song->copyright = info->copyright().c_str();
	song->year = "";
	if (info->year() > 0)
		song->year << (int32)info->year();
	int bars = 0;
	song->keySignature = song_key(session, &bars).c_str();
	song->lengthBars = bars > 0 && bars <= 1024 ? bars : 0;
}

void
engine_set_song_info(const Song& song, int bars)
{
	ARDOUR::Session* session = borrow_session();
	if (session == NULL)
		return;
	ARDOUR::SessionMetadata* info = ARDOUR::SessionMetadata::Metadata();
	int year = atoi(song.year.String());
	if (year < 0)
		year = 0;
	int stored = 0;
	std::string key = song_key(session, &stored);
	if (bars <= 0)
		bars = stored;
	if (info->title() == song.title.String()
		&& info->artist() == song.artist.String()
		&& info->album() == song.album.String()
		&& info->genre() == song.genre.String()
		&& info->copyright() == song.copyright.String()
		&& info->year() == (uint32_t)year
		&& key == song.keySignature.String() && stored == bars)
		return;
	info->set_title(song.title.String());
	info->set_artist(song.artist.String());
	info->set_album(song.album.String());
	info->set_genre(song.genre.String());
	info->set_copyright(song.copyright.String());
	info->set_year((uint32_t)year);
	XMLNode* node = session->extra_xml(kSongNode, true);
	node->set_property("key", std::string(song.keySignature.String()));
	node->set_property("bars", bars);
	session->set_dirty();
}
