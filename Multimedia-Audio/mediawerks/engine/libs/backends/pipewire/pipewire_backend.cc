/*
 * Native PipeWire client for MediaWerks.
 *
 * Six playback channels in ALSA order (FL FR RL RR FC LFE). A stereo
 * session leaves the last four ports unconnected; those are copied onto
 * the surround pair only when the Kanso sink actually has them. A real
 * 5.1 mix is passed through, and a stereo sink folds it.
 */

#include "pipewire_backend.h"

#include <spa/param/audio/format-utils.h>
#include <spa/param/audio/raw.h>
#include <spa/pod/builder.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include <unistd.h>
#include <sys/mman.h>

#include <glib.h>

#include "pbd/pthread_utils.h"

using namespace ARDOUR;

static std::string s_instance_name;

const uint32_t PipeWireBackend::kPosition[8] = {
	SPA_AUDIO_CHANNEL_FL,
	SPA_AUDIO_CHANNEL_FR,
	SPA_AUDIO_CHANNEL_RL,
	SPA_AUDIO_CHANNEL_RR,
	SPA_AUDIO_CHANNEL_FC,
	SPA_AUDIO_CHANNEL_LFE,
	SPA_AUDIO_CHANNEL_SL,
	SPA_AUDIO_CHANNEL_SR,
};

const char* PipeWireBackend::kPositionName[8] = {
	"FL", "FR", "RL", "RR", "FC", "LFE", "SL", "SR",
};

namespace {

void
write_silence (spa_data* data, uint32_t frames, uint32_t stride)
{
	if (data->data != NULL && frames > 0 && stride > 0)
		memset (data->data, 0, (size_t)frames * stride);
	if (data->chunk != NULL) {
		data->chunk->offset = 0;
		data->chunk->stride = (int32_t)stride;
		data->chunk->size = frames * stride;
	}
}

uint32_t
buffer_frames (const pw_buffer* buffer, const spa_data* data, uint32_t stride)
{
	uint32_t frames = 0;
	if (stride > 0 && data->maxsize >= stride)
		frames = data->maxsize / stride;
	if (buffer->requested > 0 && (frames == 0 || buffer->requested < frames))
		frames = (uint32_t)buffer->requested;
	return frames;
}

} // namespace

PipeWireBackend::PipeWireBackend (AudioEngine& e, AudioBackendInfo& info)
	: AudioBackend (e, info)
	, PortEngineSharedImpl (e, s_instance_name)
	, _loop (NULL)
	, _context (NULL)
	, _core (NULL)
	, _play (NULL)
	, _capture (NULL)
	, _play_state (PW_STREAM_STATE_UNCONNECTED)
	, _lost (0)
	, _spread (false)
	, _run (false)
	, _freewheeling (false)
	, _freewheel_started (false)
	, _pw_thread_known (false)
	, _loop_started (false)
	, _pw_inited (false)
	, _samplerate (48000)
	, _samples_per_period (256)
	, _output_latency (0)
	, _dsp_load (0)
	, _processed_samples (0)
	, _last_process_start (0)
	, _period_warned (false)
	, _capture_frames (0)
	, _capture_seq (0)
{
	_instance_name = s_instance_name;
	memset (&_core_listener, 0, sizeof (_core_listener));
	memset (&_play_events, 0, sizeof (_play_events));
	memset (&_capture_events, 0, sizeof (_capture_events));
	memset (_capture_hold, 0, sizeof (_capture_hold));
	pthread_mutexattr_t attr;
	pthread_mutexattr_init (&attr);
	pthread_mutexattr_setprotocol (&attr, PTHREAD_PRIO_INHERIT);
	pthread_mutex_init (&_proc_mu, &attr);
	pthread_mutexattr_destroy (&attr);
}

PipeWireBackend::~PipeWireBackend ()
{
	stop ();
	pthread_mutex_destroy (&_proc_mu);
}

void
PipeWireBackend::on_core_error (void* userdata, uint32_t id, int, int, const char* message)
{
	PipeWireBackend* self = static_cast<PipeWireBackend*> (userdata);
	if (id != PW_ID_CORE)
		return;
	if (self->_lost.exchange (1) == 0)
		fprintf (stderr, "engine: pipewire core: %s\n", message != NULL ? message : "error");
}

void
PipeWireBackend::on_play_state (void* userdata, pw_stream_state, pw_stream_state state, const char* error)
{
	PipeWireBackend* self = static_cast<PipeWireBackend*> (userdata);
	self->_play_state.store ((int)state);
	if (state != PW_STREAM_STATE_ERROR)
		return;
	if (self->_lost.exchange (1) != 0)
		return;
	fprintf (stderr, "engine: pipewire stream: %s\n", error != NULL ? error : "error");
	self->engine.halted_callback (error != NULL ? error : "PipeWire stream error.");
}

void
PipeWireBackend::on_play_process (void* userdata)
{
	static_cast<PipeWireBackend*> (userdata)->playback_process ();
}

void
PipeWireBackend::on_capture_process (void* userdata)
{
	static_cast<PipeWireBackend*> (userdata)->capture_process ();
}

static uint32_t
positive_rate (float rate)
{
	if (rate < 1.f)
		return 48000;
	return (uint32_t)(rate + 0.5f);
}

int
PipeWireBackend::open_pipewire ()
{
	pw_init (NULL, NULL);
	_pw_inited = true;

	_loop = pw_thread_loop_new ("mediawerks", NULL);
	if (_loop == NULL)
		return -1;
	_context = pw_context_new (pw_thread_loop_get_loop (_loop), NULL, 0);
	if (_context == NULL)
		return -1;
	_core = pw_context_connect (_context, NULL, 0);
	if (_core == NULL)
		return -1;
	static pw_core_events events;
	static bool events_ready = false;
	if (!events_ready) {
		memset (&events, 0, sizeof (events));
		events.version = PW_VERSION_CORE_EVENTS;
		events.error = on_core_error;
		events_ready = true;
	}
	pw_core_add_listener (_core, &_core_listener, &events, this);

	const uint32_t rate = positive_rate (_samplerate);
	char latency[64];
	snprintf (latency, sizeof (latency), "%u/%u", _samples_per_period, rate);

	_play_events.version = PW_VERSION_STREAM_EVENTS;
	_play_events.state_changed = on_play_state;
	_play_events.process = on_play_process;
	_capture_events.version = PW_VERSION_STREAM_EVENTS;
	_capture_events.process = on_capture_process;

	pw_properties* play_props = pw_properties_new (
		PW_KEY_MEDIA_TYPE, "Audio",
		PW_KEY_MEDIA_CATEGORY, "Playback",
		PW_KEY_MEDIA_ROLE, "Music",
		PW_KEY_APP_NAME, "MediaWerks",
		PW_KEY_NODE_NAME, "mediawerks",
		PW_KEY_NODE_DESCRIPTION, "MediaWerks",
		"adapter.auto-port-config",
		"{ mode = dsp monitor = false control = false position = preserve }",
		PW_KEY_NODE_LATENCY, latency,
		"channelmix.upmix", "true",
		"channelmix.downmix", "true",
		"channelmix.mix-lfe", "true",
		"channelmix.lfe-cutoff", "150",
		"channelmix.fc-cutoff", "12000",
		"channelmix.rear-delay", "12",
		NULL);
	_play = pw_stream_new_simple (pw_thread_loop_get_loop (_loop), "mediawerks",
		play_props, &_play_events, this);
	if (_play == NULL)
		return -1;

	uint8_t pod[1024];
	spa_pod_builder builder = SPA_POD_BUILDER_INIT (pod, sizeof (pod));
	spa_audio_info_raw info;
	memset (&info, 0, sizeof (info));
	info.format = SPA_AUDIO_FORMAT_F32_LE;
	info.rate = rate;
	info.channels = kPlaybackChannels;
	for (uint32_t i = 0; i < info.channels; i++)
		info.position[i] = kPosition[i];
	const spa_pod* params[1];
	params[0] = spa_format_audio_raw_build (&builder, SPA_PARAM_EnumFormat, &info);
	int flags = PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS
		| PW_STREAM_FLAG_RT_PROCESS;
	if (pw_stream_connect (_play, PW_DIRECTION_OUTPUT, PW_ID_ANY,
			(pw_stream_flags)flags, params, 1) < 0)
		return -1;

	pw_properties* cap_props = pw_properties_new (
		PW_KEY_MEDIA_TYPE, "Audio",
		PW_KEY_MEDIA_CATEGORY, "Capture",
		PW_KEY_MEDIA_ROLE, "Music",
		PW_KEY_APP_NAME, "MediaWerks",
		PW_KEY_NODE_NAME, "mediawerks-capture",
		PW_KEY_NODE_DESCRIPTION, "MediaWerks capture",
		"adapter.auto-port-config",
		"{ mode = dsp monitor = false control = false position = preserve }",
		PW_KEY_NODE_LATENCY, latency,
		NULL);
	_capture = pw_stream_new_simple (pw_thread_loop_get_loop (_loop),
		"mediawerks-capture", cap_props, &_capture_events, this);
	if (_capture == NULL) {
		fprintf (stderr, "engine: pipewire capture stream was not created\n");
		return 0;
	}
	uint8_t cap_pod[1024];
	spa_pod_builder cap_builder = SPA_POD_BUILDER_INIT (cap_pod, sizeof (cap_pod));
	memset (&info, 0, sizeof (info));
	info.format = SPA_AUDIO_FORMAT_F32_LE;
	info.rate = rate;
	info.channels = kCaptureChannels;
	info.position[0] = kPosition[0];
	info.position[1] = kPosition[1];
	params[0] = spa_format_audio_raw_build (&cap_builder, SPA_PARAM_EnumFormat, &info);
	if (pw_stream_connect (_capture, PW_DIRECTION_INPUT, PW_ID_ANY,
			(pw_stream_flags)flags, params, 1) < 0) {
		fprintf (stderr, "engine: pipewire capture is not available\n");
		pw_stream_destroy (_capture);
		_capture = NULL;
	}
	return 0;
}

void
PipeWireBackend::close_pipewire ()
{
	if (_play != NULL) {
		pw_stream_destroy (_play);
		_play = NULL;
	}
	if (_capture != NULL) {
		pw_stream_destroy (_capture);
		_capture = NULL;
	}
	if (_core != NULL) {
		pw_core_disconnect (_core);
		_core = NULL;
	}
	if (_context != NULL) {
		pw_context_destroy (_context);
		_context = NULL;
	}
	if (_loop != NULL) {
		pw_thread_loop_destroy (_loop);
		_loop = NULL;
	}
	if (_pw_inited) {
		pw_deinit ();
		_pw_inited = false;
	}
	_loop_started = false;
	_play_state.store (PW_STREAM_STATE_UNCONNECTED);
}

uint32_t
PipeWireBackend::graph_quantum () const
{
	uint32_t quantum = 256;
	const char* runtime = getenv ("XDG_RUNTIME_DIR");
	if (runtime == NULL || runtime[0] == '\0')
		return quantum;
	char path[512];
	snprintf (path, sizeof (path), "%s/kanso-pipewire.conf", runtime);
	FILE* file = fopen (path, "r");
	if (file == NULL)
		return quantum;
	char line[256];
	while (fgets (line, sizeof (line), file) != NULL) {
		unsigned value = 0;
		if (sscanf (line, " default.clock.quantum = %u", &value) == 1
			|| sscanf (line, "default.clock.quantum = %u", &value) == 1) {
			if (value >= 32 && value <= kMaxFrames)
				quantum = value;
			break;
		}
	}
	fclose (file);
	return quantum;
}

bool
PipeWireBackend::sink_has_surround () const
{
	const char* runtime = getenv ("XDG_RUNTIME_DIR");
	if (runtime == NULL || runtime[0] == '\0')
		return false;
	char path[512];
	snprintf (path, sizeof (path), "%s/kanso-default.sink", runtime);
	FILE* file = fopen (path, "r");
	if (file == NULL)
		return false;
	char sink[128];
	if (fgets (sink, sizeof (sink), file) == NULL) {
		fclose (file);
		return false;
	}
	fclose (file);
	size_t length = strlen (sink);
	while (length > 0 && (sink[length - 1] == '\n' || sink[length - 1] == '\r'
			|| sink[length - 1] == ' '))
		sink[--length] = '\0';
	if (sink[0] == '\0')
		return false;

	snprintf (path, sizeof (path), "%s/kanso-pipewire.conf", runtime);
	file = fopen (path, "r");
	if (file == NULL)
		return false;
	char quoted[160];
	snprintf (quoted, sizeof (quoted), "\"%s\"", sink);
	bool in_node = false;
	bool surround = false;
	char line[512];
	while (fgets (line, sizeof (line), file) != NULL) {
		if (strstr (line, "node.name") != NULL) {
			in_node = strstr (line, quoted) != NULL;
			continue;
		}
		if (!in_node || strstr (line, "audio.position") == NULL)
			continue;
		surround = strstr (line, "RL") != NULL || strstr (line, "FC") != NULL;
		break;
	}
	fclose (file);
	return surround;
}

std::string
PipeWireBackend::name () const
{
	return "PipeWire";
}

bool
PipeWireBackend::is_realtime () const
{
	return true;
}

std::vector<AudioBackend::DeviceStatus>
PipeWireBackend::enumerate_devices () const
{
	std::vector<DeviceStatus> devices;
	devices.push_back (DeviceStatus ("Kanso", true));
	return devices;
}

std::vector<float>
PipeWireBackend::available_sample_rates (const std::string&) const
{
	std::vector<float> rates;
	rates.push_back (44100.f);
	rates.push_back (48000.f);
	rates.push_back (88200.f);
	rates.push_back (96000.f);
	return rates;
}

std::vector<uint32_t>
PipeWireBackend::available_buffer_sizes (const std::string&) const
{
	std::vector<uint32_t> sizes;
	sizes.push_back (64);
	sizes.push_back (128);
	sizes.push_back (256);
	sizes.push_back (512);
	sizes.push_back (1024);
	sizes.push_back (2048);
	sizes.push_back (4096);
	return sizes;
}

bool
PipeWireBackend::can_change_sample_rate_when_running () const
{
	return false;
}

bool
PipeWireBackend::can_change_buffer_size_when_running () const
{
	return false;
}

int
PipeWireBackend::set_device_name (const std::string&)
{
	return 0;
}

int
PipeWireBackend::set_sample_rate (float rate)
{
	if (rate <= 0)
		return -1;
	_samplerate = rate;
	engine.sample_rate_change (rate);
	return 0;
}

int
PipeWireBackend::set_buffer_size (uint32_t frames)
{
	if (frames == 0 || frames > kMaxFrames)
		return -1;
	_samples_per_period = frames;
	engine.buffer_size_change (frames);
	return 0;
}

int
PipeWireBackend::set_interleaved (bool yn)
{
	return yn ? -1 : 0;
}

int
PipeWireBackend::set_systemic_input_latency (uint32_t)
{
	return 0;
}

int
PipeWireBackend::set_systemic_output_latency (uint32_t frames)
{
	_output_latency = frames;
	return 0;
}

std::string
PipeWireBackend::device_name () const
{
	return "Kanso";
}

float
PipeWireBackend::sample_rate () const
{
	return _samplerate;
}

uint32_t
PipeWireBackend::buffer_size () const
{
	return _samples_per_period;
}

bool
PipeWireBackend::interleaved () const
{
	return false;
}

uint32_t
PipeWireBackend::systemic_input_latency () const
{
	return 0;
}

uint32_t
PipeWireBackend::systemic_output_latency () const
{
	return _output_latency;
}

std::vector<std::string>
PipeWireBackend::enumerate_midi_options () const
{
	std::vector<std::string> options;
	options.push_back (get_standard_device_name (DeviceNone));
	return options;
}

int
PipeWireBackend::set_midi_option (const std::string&)
{
	return 0;
}

std::string
PipeWireBackend::midi_option () const
{
	return get_standard_device_name (DeviceNone);
}

int
PipeWireBackend::_start (bool)
{
	if (_run) {
		fprintf (stderr, "engine: pipewire already running\n");
		return BackendReinitializationError;
	}

	clear_ports ();
	_system_inputs.clear ();
	_system_outputs.clear ();

	_dsp_load = 0;
	_processed_samples = 0;
	_last_process_start = 0;
	_period_warned = false;
	_lost.store (0);
	_freewheeling.store (false);
	_pw_thread_known.store (false);
	_capture_frames = 0;
	_capture_seq.store (0);
	memset (_capture_hold, 0, sizeof (_capture_hold));

	uint32_t quantum = graph_quantum ();
	if (_samples_per_period != quantum) {
		fprintf (stderr, "engine: pipewire clock is %u frames (asked %u)\n",
			quantum, _samples_per_period);
		_samples_per_period = quantum;
	}
	if (_samplerate < 1.f)
		_samplerate = 48000.f;
	engine.sample_rate_change (_samplerate);
	engine.buffer_size_change (_samples_per_period);
	_spread = sink_has_surround ();

	if (open_pipewire () != 0) {
		fprintf (stderr, "engine: pipewire did not open\n");
		close_pipewire ();
		return -1;
	}
	if (register_system_ports () != 0) {
		fprintf (stderr, "engine: pipewire ports were not registered\n");
		close_pipewire ();
		return PortRegistrationError;
	}
	if (engine.reestablish_ports ()) {
		fprintf (stderr, "engine: pipewire could not re-establish ports\n");
		close_pipewire ();
		return PortReconnectError;
	}
	engine.reconnect_ports ();

	_run = true;
	_port_change_flag.store (0);
	if (pw_thread_loop_start (_loop) != 0) {
		fprintf (stderr, "engine: pipewire thread did not start\n");
		_run = false;
		close_pipewire ();
		return ProcessThreadStartError;
	}
	_loop_started = true;

	bool ready = false;
	for (int i = 0; i < 200; i++) {
		int state = _play_state.load ();
		if (state == PW_STREAM_STATE_PAUSED || state == PW_STREAM_STATE_STREAMING) {
			ready = true;
			break;
		}
		if (state == PW_STREAM_STATE_ERROR || _lost.load () != 0)
			break;
		usleep (10000);
	}
	if (!ready) {
		fprintf (stderr, "engine: pipewire stream state %d\n", _play_state.load ());
		stop ();
		return ProcessThreadStartError;
	}

	fprintf (stderr, "engine: pipewire %.0f Hz period %u %s %s %s %s %s %s\n",
		_samplerate, _samples_per_period,
		kPositionName[0], kPositionName[1], kPositionName[2],
		kPositionName[3], kPositionName[4], kPositionName[5]);
	fprintf (stderr, "engine: pipewire spread %d\n", _spread ? 1 : 0);
	fprintf (stderr, "engine: pipewire hardware MIDI is not connected\n");
	return NoError;
}

int
PipeWireBackend::stop ()
{
	_run = false;
	_freewheeling.store (false);
	if (_freewheel_started) {
		pthread_join (_freewheel_thread, NULL);
		_freewheel_started = false;
	}
	if (_loop_started && _loop != NULL) {
		pw_thread_loop_stop (_loop);
		_loop_started = false;
	}
	join_process_threads ();
	if (_loop != NULL || _pw_inited)
		close_pipewire ();
	unregister_ports ();
	_system_inputs.clear ();
	_system_outputs.clear ();
	_pw_thread_known.store (false);
	return 0;
}

int
PipeWireBackend::freewheel (bool on)
{
	if (on == _freewheeling.load ())
		return 0;
	if (on) {
		_freewheeling.store (true);
		engine.freewheel_callback (true);
		if (pbd_pthread_create (PBD_RT_STACKSIZE_PROC, &_freewheel_thread,
				freewheel_thread, this) != 0) {
			_freewheeling.store (false);
			engine.freewheel_callback (false);
			fprintf (stderr, "engine: pipewire freewheel thread failed\n");
			return -1;
		}
		_freewheel_started = true;
		return 0;
	}
	_freewheeling.store (false);
	if (_freewheel_started) {
		pthread_join (_freewheel_thread, NULL);
		_freewheel_started = false;
	}
	engine.freewheel_callback (false);
	return 0;
}

float
PipeWireBackend::dsp_load () const
{
	return 100.f * _dsp_load;
}

size_t
PipeWireBackend::raw_buffer_size (DataType type)
{
	switch (type) {
	case DataType::AUDIO:
		return _samples_per_period * sizeof (Sample);
	case DataType::MIDI:
		return kMaxFrames;
	}
	return 0;
}

samplepos_t
PipeWireBackend::sample_time ()
{
	return _processed_samples;
}

samplepos_t
PipeWireBackend::sample_time_at_cycle_start ()
{
	return _processed_samples;
}

pframes_t
PipeWireBackend::samples_since_cycle_start ()
{
	if (!_run || _freewheeling.load () || _last_process_start == 0)
		return 0;
	const int64_t elapsed = g_get_monotonic_time () - _last_process_start;
	if (elapsed <= 0)
		return 0;
	return (pframes_t)rint (1e-6 * (double)elapsed * (double)_samplerate);
}

void*
PipeWireBackend::worker_thread (void* arg)
{
	ThreadData* data = static_cast<ThreadData*> (arg);
	std::function<void()> func = data->f;
	delete data;
	func ();
	return NULL;
}

int
PipeWireBackend::create_process_thread (std::function<void()> func)
{
	pthread_t thread;
	ThreadData* data = new ThreadData (func);
	if (pbd_realtime_pthread_create ("PipeWire Proc", PBD_SCHED_FIFO, PBD_RT_PRI_PROC,
			PBD_RT_STACKSIZE_PROC, &thread, worker_thread, data) != 0) {
		if (pbd_pthread_create (PBD_RT_STACKSIZE_PROC, &thread, worker_thread, data) != 0) {
			delete data;
			fprintf (stderr, "engine: pipewire process thread failed\n");
			return -1;
		}
	}
	_threads.push_back (thread);
	return 0;
}

int
PipeWireBackend::join_process_threads ()
{
	int result = 0;
	for (std::vector<pthread_t>::const_iterator i = _threads.begin (); i != _threads.end (); ++i) {
		void* status;
		if (pthread_join (*i, &status) != 0)
			result -= 1;
	}
	_threads.clear ();
	return result;
}

bool
PipeWireBackend::in_process_thread ()
{
	if (_pw_thread_known.load () && pthread_equal (_pw_thread, pthread_self ()) != 0)
		return true;
	if (_freewheel_started && pthread_equal (_freewheel_thread, pthread_self ()) != 0)
		return true;
	for (std::vector<pthread_t>::const_iterator i = _threads.begin (); i != _threads.end (); ++i) {
		if (pthread_equal (*i, pthread_self ()) != 0)
			return true;
	}
	return false;
}

uint32_t
PipeWireBackend::process_thread_count ()
{
	return (uint32_t)_threads.size ();
}

void
PipeWireBackend::update_latencies ()
{
	port_connect_add_remove_callback ();
}

int
PipeWireBackend::register_system_ports ()
{
	LatencyRange range;
	range.min = range.max = _samples_per_period + _output_latency;
	for (int i = 1; i <= kCaptureChannels; i++) {
		char name[64];
		snprintf (name, sizeof (name), "system:capture_%d", i);
		BackendPortPtr port = add_port (name, DataType::AUDIO,
			static_cast<PortFlags> (IsOutput | IsPhysical | IsTerminal));
		if (!port)
			return -1;
		set_latency_range (port, false, range);
		_system_inputs.push_back (port);
	}
	for (int i = 1; i <= kPlaybackChannels; i++) {
		char name[64];
		snprintf (name, sizeof (name), "system:playback_%d", i);
		BackendPortPtr port = add_port (name, DataType::AUDIO,
			static_cast<PortFlags> (IsInput | IsPhysical | IsTerminal));
		if (!port)
			return -1;
		set_latency_range (port, true, range);
		_system_outputs.push_back (port);
	}
	return 0;
}

BackendPort*
PipeWireBackend::port_factory (std::string const& name, DataType type, PortFlags flags)
{
	switch (type) {
	case DataType::AUDIO:
		return new PipeWireAudioPort (*this, name, flags);
	case DataType::MIDI:
		return new PipeWireMidiPort (*this, name, flags);
	default:
		fprintf (stderr, "engine: pipewire port type is not audio or MIDI\n");
		return NULL;
	}
}

void
PipeWireBackend::take_capture_for_cycle (pframes_t nframes)
{
	if (_system_inputs.size () < (size_t)kCaptureChannels || nframes > kMaxFrames)
		return;
	float* dst[kCaptureChannels];
	for (int channel = 0; channel < kCaptureChannels; channel++) {
		PipeWireAudioPort* port = static_cast<PipeWireAudioPort*> (_system_inputs[channel].get ());
		dst[channel] = port->buffer ();
		memset (dst[channel], 0, nframes * sizeof (float));
	}
	for (int attempt = 0; attempt < 3; attempt++) {
		uint32_t before = _capture_seq.load (std::memory_order_acquire);
		if (before & 1)
			continue;
		uint32_t have = _capture_frames;
		uint32_t use = have < nframes ? have : nframes;
		if (use > kMaxFrames)
			use = (uint32_t)kMaxFrames;
		memcpy (dst[0], _capture_hold[0], use * sizeof (float));
		memcpy (dst[1], _capture_hold[1], use * sizeof (float));
		uint32_t after = _capture_seq.load (std::memory_order_acquire);
		if (before == after)
			return;
	}
}

void
PipeWireBackend::run_cycle (pframes_t nframes)
{
	take_capture_for_cycle (nframes);
	_last_process_start = g_get_monotonic_time ();
	if (engine.process_callback (nframes) != 0) {
		_run = false;
		fprintf (stderr, "engine: pipewire process failed\n");
		engine.halted_callback ("PipeWire process failed.");
		return;
	}
	_processed_samples += nframes;
}

void
PipeWireBackend::drain_port_events ()
{
	bool connections_changed = false;
	bool ports_changed = false;
	if (pthread_mutex_trylock (&_port_callback_mutex) == 0) {
		int pending = 1;
		if (_port_change_flag.compare_exchange_strong (pending, 0))
			ports_changed = true;
		if (!_port_connection_queue.empty ())
			connections_changed = true;
		process_connection_queue_locked (manager);
		pthread_mutex_unlock (&_port_callback_mutex);
	}
	if (ports_changed)
		manager.registration_callback ();
	if (connections_changed)
		manager.graph_order_callback ();
	if (connections_changed || ports_changed) {
		update_system_port_latencies ();
		engine.latency_callback (false);
		engine.latency_callback (true);
	}
}

void*
PipeWireBackend::freewheel_thread (void* arg)
{
	PipeWireBackend* self = static_cast<PipeWireBackend*> (arg);
	AudioEngine::thread_init_callback (self);
	while (self->_freewheeling.load () && self->_run) {
		pthread_mutex_lock (&self->_proc_mu);
		if (!self->_freewheeling.load () || !self->_run) {
			pthread_mutex_unlock (&self->_proc_mu);
			break;
		}
		self->run_cycle (self->_samples_per_period);
		pthread_mutex_unlock (&self->_proc_mu);
		self->drain_port_events ();
	}
	return NULL;
}

void
PipeWireBackend::playback_process ()
{
	if (_play == NULL)
		return;
	pw_buffer* buffer = pw_stream_dequeue_buffer (_play);
	if (buffer == NULL || buffer->buffer == NULL || buffer->buffer->n_datas < 1) {
		if (buffer != NULL)
			pw_stream_queue_buffer (_play, buffer);
		return;
	}
	spa_data* data = &buffer->buffer->datas[0];
	const uint32_t stride = (uint32_t)kPlaybackChannels * sizeof (float);
	uint32_t frames = buffer_frames (buffer, data, stride);
	const bool wrong_period = frames != _samples_per_period || frames > kMaxFrames;
	bool skip = _freewheeling.load () || !_run || wrong_period || data->data == NULL;

	if (!skip) {
		if (!_pw_thread_known.load ()) {
			_pw_thread = pthread_self ();
			_pw_thread_known.store (true);
			AudioEngine::thread_init_callback (this);
			manager.registration_callback ();
			manager.graph_order_callback ();
			_dsp_load_calc.reset ();
		}
		pthread_mutex_lock (&_proc_mu);
		if (_freewheeling.load () || !_run) {
			pthread_mutex_unlock (&_proc_mu);
			skip = true;
		} else {
			const int64_t started = g_get_monotonic_time ();
			run_cycle (frames);
			float* dst = static_cast<float*> (data->data);
			if (_system_outputs.size () < (size_t)kPlaybackChannels) {
				memset (dst, 0, (size_t)frames * stride);
			} else {
				const float* src[kPlaybackChannels];
				bool surround_open = true;
				for (int channel = 0; channel < kPlaybackChannels; channel++) {
					PipeWireAudioPort* port = static_cast<PipeWireAudioPort*> (
						_system_outputs[channel].get ());
					src[channel] = static_cast<const float*> (port->get_buffer (frames));
					if (channel >= 2 && port->is_connected ())
						surround_open = false;
				}
				const bool spread = surround_open && _spread;
				for (uint32_t n = 0; n < frames; n++) {
					const uint32_t at = kPlaybackChannels * n;
					dst[at + 0] = src[0][n];
					dst[at + 1] = src[1][n];
					if (spread) {
						dst[at + 2] = src[0][n];
						dst[at + 3] = src[1][n];
						dst[at + 4] = 0;
						dst[at + 5] = 0;
					} else {
						dst[at + 2] = src[2][n];
						dst[at + 3] = src[3][n];
						dst[at + 4] = src[4][n];
						dst[at + 5] = src[5][n];
					}
				}
			}
			_dsp_load_calc.set_max_time (_samplerate, frames);
			_dsp_load_calc.set_start_timestamp_us (started);
			_dsp_load_calc.set_stop_timestamp_us (g_get_monotonic_time ());
			_dsp_load = _dsp_load_calc.get_dsp_load ();
			pthread_mutex_unlock (&_proc_mu);
			if (data->chunk != NULL) {
				data->chunk->offset = 0;
				data->chunk->stride = (int32_t)stride;
				data->chunk->size = frames * stride;
			}
			pw_stream_queue_buffer (_play, buffer);
			drain_port_events ();
			return;
		}
	}

	if (wrong_period && _run && !_freewheeling.load () && !_period_warned) {
		fprintf (stderr, "engine: pipewire delivered %u frames, engine period is %u\n",
			frames, _samples_per_period);
		_period_warned = true;
	}
	write_silence (data, frames, stride);
	pw_stream_queue_buffer (_play, buffer);
}

void
PipeWireBackend::capture_process ()
{
	if (_capture == NULL)
		return;
	pw_buffer* buffer = pw_stream_dequeue_buffer (_capture);
	if (buffer == NULL || buffer->buffer == NULL || buffer->buffer->n_datas < 1) {
		if (buffer != NULL)
			pw_stream_queue_buffer (_capture, buffer);
		return;
	}
	spa_data* data = &buffer->buffer->datas[0];
	const uint32_t stride = (uint32_t)kCaptureChannels * sizeof (float);
	uint32_t frames = 0;
	if (data->chunk != NULL && data->chunk->stride > 0)
		frames = data->chunk->size / (uint32_t)data->chunk->stride;
	if (frames == 0)
		frames = buffer_frames (buffer, data, stride);
	if (frames > kMaxFrames)
		frames = (uint32_t)kMaxFrames;
	const float* src = static_cast<const float*> (data->data);
	if (src != NULL && frames > 0) {
		_capture_seq.fetch_add (1, std::memory_order_release);
		for (uint32_t n = 0; n < frames; n++) {
			_capture_hold[0][n] = src[kCaptureChannels * n];
			_capture_hold[1][n] = src[kCaptureChannels * n + 1];
		}
		_capture_frames = frames;
		_capture_seq.fetch_add (1, std::memory_order_release);
	}
	pw_stream_queue_buffer (_capture, buffer);
}

int
PipeWireBackend::midi_event_get (pframes_t& timestamp, size_t& size, uint8_t const** buf,
	void* port_buffer, uint32_t event_index)
{
	if (buf == NULL || port_buffer == NULL)
		return -1;
	PipeWireMidiBuffer& source = *static_cast<PipeWireMidiBuffer*> (port_buffer);
	if (event_index >= source.size ())
		return -1;
	PipeWireMidiEvent* event = source[event_index].get ();
	timestamp = event->timestamp ();
	size = event->size ();
	*buf = event->data ();
	return 0;
}

int
PipeWireBackend::midi_event_put (void* port_buffer, pframes_t timestamp,
	const uint8_t* buffer, size_t size)
{
	if (buffer == NULL || port_buffer == NULL)
		return -1;
	PipeWireMidiBuffer& dest = *static_cast<PipeWireMidiBuffer*> (port_buffer);
	dest.push_back (std::shared_ptr<PipeWireMidiEvent> (new PipeWireMidiEvent (timestamp, buffer, size)));
	return 0;
}

uint32_t
PipeWireBackend::get_midi_event_count (void* port_buffer)
{
	if (port_buffer == NULL)
		return 0;
	return (uint32_t)static_cast<PipeWireMidiBuffer*> (port_buffer)->size ();
}

void
PipeWireBackend::midi_clear (void* port_buffer)
{
	if (port_buffer == NULL)
		return;
	static_cast<PipeWireMidiBuffer*> (port_buffer)->clear ();
}

void
PipeWireBackend::set_latency_range (PortEngine::PortHandle handle, bool playback, LatencyRange range)
{
	BackendPortPtr port = std::dynamic_pointer_cast<BackendPort> (handle);
	if (!valid_port (port)) {
		fprintf (stderr, "engine: pipewire latency on an unknown port\n");
		return;
	}
	port->set_latency_range (range, playback);
}

LatencyRange
PipeWireBackend::get_latency_range (PortEngine::PortHandle handle, bool playback)
{
	BackendPortPtr port = std::dynamic_pointer_cast<BackendPort> (handle);
	LatencyRange range;
	range.min = 0;
	range.max = 0;
	if (!valid_port (port))
		return range;
	range = port->latency_range (playback);
	if (port->is_physical () && port->is_terminal ()) {
		if (port->is_input () && playback) {
			range.min += _samples_per_period + _output_latency;
			range.max += _samples_per_period + _output_latency;
		}
		if (port->is_output () && !playback) {
			range.min += _samples_per_period;
			range.max += _samples_per_period;
		}
	}
	return range;
}

void*
PipeWireBackend::get_buffer (PortEngine::PortHandle handle, pframes_t nframes)
{
	BackendPortPtr port = std::dynamic_pointer_cast<BackendPort> (handle);
	if (!port)
		return NULL;
	return port->get_buffer (nframes);
}

static std::shared_ptr<PipeWireBackend> _instance;

static std::shared_ptr<AudioBackend> backend_factory (AudioEngine& engine);
static int instantiate (const std::string& arg1, const std::string&);
static int deinstantiate ();
static bool already_configured ();
static bool available ();

static ARDOUR::AudioBackendInfo _descriptor = {
	"PipeWire",
	instantiate,
	deinstantiate,
	backend_factory,
	already_configured,
	available
};

static std::shared_ptr<AudioBackend>
backend_factory (AudioEngine& engine)
{
	if (!_instance)
		_instance.reset (new PipeWireBackend (engine, _descriptor));
	return _instance;
}

static int
instantiate (const std::string& arg1, const std::string&)
{
	s_instance_name = arg1;
	return 0;
}

static int
deinstantiate ()
{
	_instance.reset ();
	return 0;
}

static bool
already_configured ()
{
	return false;
}

static bool
available ()
{
	return true;
}

extern "C" ARDOURBACKEND_API ARDOUR::AudioBackendInfo*
descriptor ()
{
	return &_descriptor;
}

PipeWireAudioPort::PipeWireAudioPort (PipeWireBackend& backend, const std::string& name, PortFlags flags)
	: BackendPort (backend, name, flags)
{
	memset (_buffer, 0, sizeof (_buffer));
	mlock (_buffer, sizeof (_buffer));
}

PipeWireAudioPort::~PipeWireAudioPort ()
{
}

void*
PipeWireAudioPort::get_buffer (pframes_t nframes)
{
	if (nframes > 8192)
		nframes = 8192;
	if (is_input ()) {
		const std::set<BackendPortPtr>& connections = get_connections ();
		std::set<BackendPortPtr>::const_iterator it = connections.begin ();
		if (it == connections.end ()) {
			memset (_buffer, 0, nframes * sizeof (Sample));
		} else {
			std::shared_ptr<PipeWireAudioPort> source = std::dynamic_pointer_cast<PipeWireAudioPort> (*it);
			if (source)
				memcpy (_buffer, source->const_buffer (), nframes * sizeof (Sample));
			else
				memset (_buffer, 0, nframes * sizeof (Sample));
			while (++it != connections.end ()) {
				source = std::dynamic_pointer_cast<PipeWireAudioPort> (*it);
				if (!source)
					continue;
				Sample* dest = _buffer;
				const Sample* from = source->const_buffer ();
				for (uint32_t n = 0; n < nframes; n++)
					dest[n] += from[n];
			}
		}
	}
	return _buffer;
}

PipeWireMidiPort::PipeWireMidiPort (PipeWireBackend& backend, const std::string& name, PortFlags flags)
	: BackendPort (backend, name, flags)
{
	_buffer.reserve (256);
}

PipeWireMidiPort::~PipeWireMidiPort ()
{
}

struct PipeWireMidiSorter {
	bool operator() (const std::shared_ptr<PipeWireMidiEvent>& a,
		const std::shared_ptr<PipeWireMidiEvent>& b) const
	{
		return *a < *b;
	}
};

void*
PipeWireMidiPort::get_buffer (pframes_t)
{
	if (is_input ()) {
		_buffer.clear ();
		const std::set<BackendPortPtr>& connections = get_connections ();
		for (std::set<BackendPortPtr>::const_iterator it = connections.begin ();
				it != connections.end (); ++it) {
			std::shared_ptr<PipeWireMidiPort> source = std::dynamic_pointer_cast<PipeWireMidiPort> (*it);
			if (!source)
				continue;
			const PipeWireMidiBuffer* from = source->const_buffer ();
			for (PipeWireMidiBuffer::const_iterator event = from->begin (); event != from->end (); ++event)
				_buffer.push_back (*event);
		}
		std::stable_sort (_buffer.begin (), _buffer.end (), PipeWireMidiSorter ());
	}
	return &_buffer;
}

PipeWireMidiEvent::PipeWireMidiEvent (const pframes_t timestamp, const uint8_t* data, size_t size)
	: _size (size)
	, _timestamp (timestamp)
{
	memset (_data, 0, sizeof (_data));
	if (size > 0 && size < MaxPipeWireMidiEventSize)
		memcpy (_data, data, size);
	else
		_size = 0;
}

PipeWireMidiEvent::PipeWireMidiEvent (const PipeWireMidiEvent& other)
	: _size (other._size)
	, _timestamp (other._timestamp)
{
	memcpy (_data, other._data, sizeof (_data));
}
