/*
 * PipeWire backend for MediaWerks.
 *
 * A native pw_stream, not the ALSA plugin. Playback is the ALSA 5.1 order
 * (FL FR RL RR FC LFE) so a surround mix stays discrete. A stereo mix, with
 * those extra ports unconnected, is copied onto the surround pair when the
 * Kanso output has those speakers. A stereo output folds the six channels
 * in PipeWire (channelmix.downmix, and the audio policy's port links).
 */

#ifndef __libbackend_pipewire_audiobackend_h__
#define __libbackend_pipewire_audiobackend_h__

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <pthread.h>

#include "ardour/audio_backend.h"
#include "ardour/dsp_load_calculator.h"
#include "ardour/port_engine_shared.h"

#include <pipewire/pipewire.h>

#define MaxPipeWireMidiEventSize (256)

namespace ARDOUR {

class PipeWireBackend;

class PipeWireMidiEvent : public BackendMIDIEvent
{
public:
	PipeWireMidiEvent (const pframes_t timestamp, const uint8_t* data, size_t size);
	PipeWireMidiEvent (const PipeWireMidiEvent& other);

	size_t size () const { return _size; }
	pframes_t timestamp () const { return _timestamp; }
	const uint8_t* data () const { return _data; }
	const uint8_t* const_data () const { return _data; }

private:
	size_t _size;
	pframes_t _timestamp;
	uint8_t _data[MaxPipeWireMidiEventSize];
};

typedef std::vector<std::shared_ptr<PipeWireMidiEvent> > PipeWireMidiBuffer;

class PipeWireAudioPort : public BackendPort
{
public:
	PipeWireAudioPort (PipeWireBackend& b, const std::string&, PortFlags);
	~PipeWireAudioPort ();

	DataType type () const { return DataType::AUDIO; }

	Sample* buffer () { return _buffer; }
	const Sample* const_buffer () const { return _buffer; }
	void* get_buffer (pframes_t nframes);

private:
	Sample _buffer[8192];
};

class PipeWireMidiPort : public BackendPort
{
public:
	PipeWireMidiPort (PipeWireBackend& b, const std::string&, PortFlags);
	~PipeWireMidiPort ();

	DataType type () const { return DataType::MIDI; }

	void* get_buffer (pframes_t nframes);
	const PipeWireMidiBuffer* const_buffer () const { return &_buffer; }

private:
	PipeWireMidiBuffer _buffer;
};

class PipeWireBackend : public AudioBackend, public PortEngineSharedImpl
{
public:
	PipeWireBackend (AudioEngine& e, AudioBackendInfo& info);
	~PipeWireBackend ();

	std::string name () const;
	bool is_realtime () const;

	std::vector<DeviceStatus> enumerate_devices () const;
	std::vector<float> available_sample_rates (const std::string& device) const;
	std::vector<uint32_t> available_buffer_sizes (const std::string& device) const;
	bool can_change_sample_rate_when_running () const;
	bool can_change_buffer_size_when_running () const;
	bool can_measure_systemic_latency () const { return false; }

	int set_device_name (const std::string&);
	int set_sample_rate (float);
	int set_buffer_size (uint32_t);
	int set_interleaved (bool yn);
	int set_systemic_input_latency (uint32_t);
	int set_systemic_output_latency (uint32_t);
	int set_systemic_midi_input_latency (std::string const, uint32_t) { return 0; }
	int set_systemic_midi_output_latency (std::string const, uint32_t) { return 0; }
	int reset_device () { return 0; }

	std::string device_name () const;
	float sample_rate () const;
	uint32_t buffer_size () const;
	bool interleaved () const;
	uint32_t systemic_input_latency () const;
	uint32_t systemic_output_latency () const;
	uint32_t systemic_midi_input_latency (std::string const) const { return 0; }
	uint32_t systemic_midi_output_latency (std::string const) const { return 0; }

	std::string control_app_name () const { return std::string (); }
	void launch_control_app () {}

	std::vector<std::string> enumerate_midi_options () const;
	std::vector<DeviceStatus> enumerate_midi_devices () const { return std::vector<DeviceStatus> (); }
	int set_midi_option (const std::string&);
	std::string midi_option () const;
	int set_midi_device_enabled (std::string const, bool) { return 0; }
	bool midi_device_enabled (std::string const) const { return true; }
	bool can_set_systemic_midi_latencies () const { return false; }

protected:
	int _start (bool for_latency_measurement);

public:
	int stop ();
	int freewheel (bool);
	float dsp_load () const;
	size_t raw_buffer_size (DataType t);

	samplepos_t sample_time ();
	samplepos_t sample_time_at_cycle_start ();
	pframes_t samples_since_cycle_start ();

	int create_process_thread (std::function<void()> func);
	int join_process_threads ();
	bool in_process_thread ();
	uint32_t process_thread_count ();
	void update_latencies ();

	void* private_handle () const { return NULL; }
	const std::string& my_name () const { return _instance_name; }

	bool port_is_physical (PortEngine::PortHandle ph) const { return PortEngineSharedImpl::port_is_physical (ph); }
	void get_physical_outputs (DataType type, std::vector<std::string>& results) { PortEngineSharedImpl::get_physical_outputs (type, results); }
	void get_physical_inputs (DataType type, std::vector<std::string>& results) { PortEngineSharedImpl::get_physical_inputs (type, results); }
	ChanCount n_physical_outputs () const { return PortEngineSharedImpl::n_physical_outputs (); }
	ChanCount n_physical_inputs () const { return PortEngineSharedImpl::n_physical_inputs (); }
	uint32_t port_name_size () const { return PortEngineSharedImpl::port_name_size (); }
	int set_port_name (PortEngine::PortHandle ph, const std::string& name) { return PortEngineSharedImpl::set_port_name (ph, name); }
	std::string get_port_name (PortEngine::PortHandle ph) const { return PortEngineSharedImpl::get_port_name (ph); }
	PortFlags get_port_flags (PortEngine::PortHandle ph) const { return PortEngineSharedImpl::get_port_flags (ph); }
	PortEngine::PortPtr get_port_by_name (std::string const& name) const { return PortEngineSharedImpl::get_port_by_name (name); }
	int get_port_property (PortEngine::PortHandle ph, const std::string& key, std::string& value, std::string& type) const { return PortEngineSharedImpl::get_port_property (ph, key, value, type); }
	int set_port_property (PortEngine::PortHandle ph, const std::string& key, const std::string& value, const std::string& type) { return PortEngineSharedImpl::set_port_property (ph, key, value, type); }
	int get_ports (const std::string& port_name_pattern, DataType type, PortFlags flags, std::vector<std::string>& results) const { return PortEngineSharedImpl::get_ports (port_name_pattern, type, flags, results); }
	DataType port_data_type (PortEngine::PortHandle ph) const { return PortEngineSharedImpl::port_data_type (ph); }
	PortEngine::PortPtr register_port (const std::string& shortname, ARDOUR::DataType type, ARDOUR::PortFlags flags) { return PortEngineSharedImpl::register_port (shortname, type, flags); }
	void unregister_port (PortHandle ph) { if (!_run) return; PortEngineSharedImpl::unregister_port (ph); }
	int connect (const std::string& src, const std::string& dst) { return PortEngineSharedImpl::connect (src, dst); }
	int disconnect (const std::string& src, const std::string& dst) { return PortEngineSharedImpl::disconnect (src, dst); }
	int connect (PortEngine::PortHandle ph, const std::string& other) { return PortEngineSharedImpl::connect (ph, other); }
	int disconnect (PortEngine::PortHandle ph, const std::string& other) { return PortEngineSharedImpl::disconnect (ph, other); }
	int disconnect_all (PortEngine::PortHandle ph) { return PortEngineSharedImpl::disconnect_all (ph); }
	bool connected (PortEngine::PortHandle ph, bool process_callback_safe) { return PortEngineSharedImpl::connected (ph, process_callback_safe); }
	bool connected_to (PortEngine::PortHandle ph, const std::string& other, bool process_callback_safe) { return PortEngineSharedImpl::connected_to (ph, other, process_callback_safe); }
	bool physically_connected (PortEngine::PortHandle ph, bool process_callback_safe) { return PortEngineSharedImpl::physically_connected (ph, process_callback_safe); }
	int get_connections (PortEngine::PortHandle ph, std::vector<std::string>& results, bool process_callback_safe) { return PortEngineSharedImpl::get_connections (ph, results, process_callback_safe); }

	int midi_event_get (pframes_t& timestamp, size_t& size, uint8_t const** buf, void* port_buffer, uint32_t event_index);
	int midi_event_put (void* port_buffer, pframes_t timestamp, const uint8_t* buffer, size_t size);
	uint32_t get_midi_event_count (void* port_buffer);
	void midi_clear (void* port_buffer);

	bool can_monitor_input () const { return false; }
	int request_input_monitoring (PortHandle, bool) { return -1; }
	int ensure_input_monitoring (PortHandle, bool) { return -1; }
	bool monitoring_input (PortHandle) { return false; }

	void set_latency_range (PortHandle, bool for_playback, LatencyRange);
	LatencyRange get_latency_range (PortHandle, bool for_playback);
	void* get_buffer (PortHandle, pframes_t);

	void playback_process ();
	void capture_process ();

private:
	static const int kPlaybackChannels = 6;
	static const int kCaptureChannels = 2;
	static const size_t kMaxFrames = 8192;

	// ALSA 5.1, then the side pair so a later 7.1 set can use the same table.
	static const uint32_t kPosition[8];
	static const char* kPositionName[8];

	std::string _instance_name;
	struct pw_thread_loop* _loop;
	struct pw_context* _context;
	struct pw_core* _core;
	struct pw_stream* _play;
	struct pw_stream* _capture;
	struct spa_hook _core_listener;
	struct pw_stream_events _play_events;
	struct pw_stream_events _capture_events;

	std::atomic<int> _play_state;
	std::atomic<int> _lost;
	bool _spread;
	bool _run;
	std::atomic<bool> _freewheeling;
	pthread_t _freewheel_thread;
	bool _freewheel_started;
	pthread_mutex_t _proc_mu;
	pthread_t _pw_thread;
	std::atomic<bool> _pw_thread_known;
	bool _loop_started;
	bool _pw_inited;

	float _samplerate;
	uint32_t _samples_per_period;
	uint32_t _output_latency;
	float _dsp_load;
	DSPLoadCalculator _dsp_load_calc;
	samplepos_t _processed_samples;
	int64_t _last_process_start;
	bool _period_warned;

	float _capture_hold[kCaptureChannels][kMaxFrames];
	uint32_t _capture_frames;
	std::atomic<uint32_t> _capture_seq;

	std::vector<pthread_t> _threads;
	struct ThreadData {
		std::function<void()> f;
		ThreadData (std::function<void()> fp) : f (fp) {}
	};

	static void on_core_error (void* userdata, uint32_t id, int seq, int res, const char* message);
	static void on_play_state (void* userdata, pw_stream_state old, pw_stream_state state, const char* error);
	static void on_play_process (void* userdata);
	static void on_capture_process (void* userdata);

	int open_pipewire ();
	void close_pipewire ();
	int register_system_ports ();
	BackendPort* port_factory (std::string const& name, ARDOUR::DataType dt, ARDOUR::PortFlags flags);
	void run_cycle (pframes_t nframes);
	void take_capture_for_cycle (pframes_t nframes);
	void drain_port_events ();
	bool sink_has_surround () const;
	uint32_t graph_quantum () const;
	static void* freewheel_thread (void* arg);
	static void* worker_thread (void* arg);
};

} // namespace ARDOUR

#endif
