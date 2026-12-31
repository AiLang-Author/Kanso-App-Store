/* mediakit_backend.cpp — BSoundPlayer + BMediaRecorder implementation of
 * audio_backend.h.
 *
 * Replaces the BMediaRoster/BMediaNode backend with BSoundPlayer (playback)
 * and BMediaRecorder (capture).  BSoundPlayer runs through PipeWire via the
 * Kanso media kit; BMediaRecorder does the same for capture.  Neither creates
 * media nodes: "Could not reach the media services" cannot happen.
 *
 * Design: float stereo 48 kHz player.  BSoundPlayer's callback runs fixed
 * 512-frame engine cycles through a staging buffer that bridges any
 * difference between PipeWire's buffer size and the engine's period.
 * 2 playback and 2 capture ports; output ports (out_N, metronome) mix into
 * the stereo output by connection.  BMediaRecorder starts only when an input
 * is connected; captured audio goes through a lock-free ring to the engine
 * cycle.  Capture latency is constant during a take (hold_latency).
 *
 * Threading:
 *  - BSoundPlayer's PipeWire callback (RT) fills input ports from the
 *    capture ring, runs the engine cycle, and mixes output ports into
 *    interleaved stereo.
 *  - BMediaRecorder's PipeWire callback (another RT thread) writes captured
 *    audio into the lock-free capture ring (SPSC: recorder writes, engine
 *    cycle reads).
 *  - The MIDI writer thread sprays output MIDI, unchanged from before.
 *  - The engine's non-RT caller (the main window) registers ports and calls
 *    connect/disconnect. */
#include <Autolock.h>
#include <Locker.h>
#include <MediaDefs.h>
#include <MediaRecorder.h>
#include <MidiConsumer.h>
#include <MidiProducer.h>
#include <MidiRoster.h>
#include <OS.h>
#include <SoundPlayer.h>

#include <algorithm>
#include <atomic>
#include <math.h>
#include <new>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "engine/audio_backend.h"
#include "engine/rt_ringbuffer.h"

namespace
{

const int32 kMaxPorts = 256;
const int32 kEnginePeriod = 512;
const float kEngineRate = 48000.0f;
const int32 kOutChannels = 2;
const int32 kMidiMaxEvents = 256;
const size_t kMidiRingBytes = 64 * 1024;

const int32 kCapturePrimeHalvesFirst = 3;
const int32 kCapturePrimeHalvesMax = 4;
const int32 kCaptureRingPeriods = 16;
const bigtime_t kLatencyWindowUs = 250000;

char gNodeName[64] = "Kasen";
char gClientPrefix[64] = "kasen:";
const char *kCapturePrefix = "media:";
const char *kMidiPrefix = "midi:";
const char *kPlaybackNames[2] = {"media:playback 1", "media:playback 2"};
const char *kCaptureNames[2] = {"media:capture 1", "media:capture 2"};

/* ---- MIDI types (kept from the old backend) ---- */

struct MidiBuffer {
    uint32 count;
    JdMidiEvent events[kMidiMaxEvents];
    uint8 data[kMidiMaxEvents][4];
};

struct MidiTimedEvent {
    bigtime_t time;
    uint8 size;
    uint8 data[3];
    uint8 pad[4];
};

class JdMidiIn : public BMidiLocalConsumer
{
public:
    JdMidiIn(const char *name, rt_ringbuffer_t *ring) : BMidiLocalConsumer(name), fRing(ring)
    {
    }
    void Data(uchar *data, size_t length, bool atomic_msg, bigtime_t time) override
    {
        if (!atomic_msg || length < 1 || length > 3 || !(data[0] & 0x80) || data[0] == 0xF0)
            return;
        MidiTimedEvent ev = {};
        ev.time = time;
        ev.size = (uint8)length;
        memcpy(ev.data, data, length);
        if (rt_ringbuffer_write_space(fRing) >= sizeof ev)
            rt_ringbuffer_write(fRing, (const char *)&ev, sizeof ev);
    }

private:
    rt_ringbuffer_t *fRing;
};

/* ---- Port ---- */

struct Port {
    std::atomic<int32> used{0};
    int type = JD_PORT_AUDIO;
    int direction = JD_PORT_INPUT;
    char shortName[64] = "";
    char fullName[80] = "";
    float *audio = NULL;
    MidiBuffer *midi = NULL;
    JdMidiIn *midiIn = NULL;
    BMidiLocalProducer *midiOut = NULL;
    rt_ringbuffer_t *midiRing = NULL;
    uint32 playbackMask = 0;
    std::atomic<int32> captureChannel{-1};
};

/* ---- backend state ---- */

Port gPorts[kMaxPorts];
BSoundPlayer *gPlayer = NULL;
BMediaRecorder *gRecorder = NULL;
JdBackendCallbacks gCb;
void *gArg = NULL;
bool gThreadInitDone = false;
std::atomic<int32> gCycles{0};

float gStaging[JD_MAX_PERIOD * kOutChannels];
int32 gStagingAvail = 0;
int32 gStagingPos = 0;

rt_ringbuffer_t *gCaptureRing = NULL;
bool gCapturePrimed = false;
int32 gCapturePrimeHalves = kCapturePrimeHalvesFirst;

std::atomic<int32> gHoldLatency{0};
std::atomic<int32> gCaptureLatencyFrames{0};
int32 gLatCur = -1, gLatPrev = -1;
int32 gLatCycles = 0;

sem_id gMidiSem = -1;
thread_id gMidiThread = -1;
std::atomic<int32> gMidiQuit{0};
std::atomic<int32> gMidiDelayFrames{0};

/* ---- helpers ---- */

Port *port_by_full_name(const char *name)
{
    if (!name)
        return NULL;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.used.load(std::memory_order_acquire) && strcmp(port.fullName, name) == 0)
            return &port;
    }
    return NULL;
}

bool is_midi_port(const char *name)
{
    Port *port = port_by_full_name(name);
    return port && port->type == JD_PORT_MIDI;
}

int32 count_capture_connections()
{
    int32 n = 0;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.used.load(std::memory_order_acquire) && port.type == JD_PORT_AUDIO &&
            port.direction == JD_PORT_INPUT &&
            port.captureChannel.load(std::memory_order_relaxed) >= 0)
            n++;
    }
    return n;
}

/* ---- recorder management ---- */

static void recorder_process(void *cookie, bigtime_t timestamp, void *data, size_t size,
                             const media_format &format)
{
    (void)cookie;
    (void)timestamp;
    (void)format;
    if (gCaptureRing && size > 0 && rt_ringbuffer_write_space(gCaptureRing) >= size)
        rt_ringbuffer_write(gCaptureRing, (const char *)data, size);
}

void ensure_recorder()
{
    if (gRecorder && gRecorder->IsConnected()) {
        if (!gRecorder->IsRunning()) {
            gCapturePrimed = false;
            gCapturePrimeHalves = kCapturePrimeHalvesFirst;
            gRecorder->Start();
        }
        return;
    }
    if (!gRecorder) {
        gRecorder = new (std::nothrow) BMediaRecorder(gNodeName);
        if (!gRecorder || gRecorder->InitCheck() != B_OK) {
            fprintf(stderr, "%s: could not create recorder\n", gNodeName);
            delete gRecorder;
            gRecorder = NULL;
            return;
        }
        gRecorder->SetHooks(recorder_process, NULL, NULL);
    }
    media_format fmt;
    memset(&fmt, 0, sizeof fmt);
    fmt.type = B_MEDIA_RAW_AUDIO;
    fmt.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
    fmt.u.raw_audio.channel_count = kOutChannels;
    fmt.u.raw_audio.frame_rate = kEngineRate;
    fmt.u.raw_audio.byte_order = B_MEDIA_HOST_ENDIAN;
    fmt.u.raw_audio.buffer_size = kEnginePeriod * kOutChannels * sizeof(float);
    if (gRecorder->Connect(fmt) != B_OK) {
        fprintf(stderr, "%s: could not connect recorder\n", gNodeName);
        return;
    }
    gCapturePrimed = false;
    gCapturePrimeHalves = kCapturePrimeHalvesFirst;
    gRecorder->Start();
}

void stop_recorder()
{
    if (!gRecorder)
        return;
    if (gRecorder->IsRunning())
        gRecorder->Stop();
    if (gRecorder->IsConnected())
        gRecorder->Disconnect();
}

/* ---- fill capture ports from the ring ---- */

void fill_capture_ports()
{
    bool anyConnected = false;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.used.load(std::memory_order_acquire) && port.type == JD_PORT_AUDIO &&
            port.direction == JD_PORT_INPUT &&
            port.captureChannel.load(std::memory_order_relaxed) >= 0)
            anyConnected = true;
    }

    if (!gCaptureRing || !anyConnected) {
        for (int32 p = 0; p < kMaxPorts; p++) {
            Port &port = gPorts[p];
            if (port.used.load(std::memory_order_acquire) && port.type == JD_PORT_AUDIO &&
                port.direction == JD_PORT_INPUT && port.audio)
                memset(port.audio, 0, kEnginePeriod * sizeof(float));
        }
        return;
    }

    size_t frameBytes = kOutChannels * sizeof(float);
    size_t needBytes = (size_t)kEnginePeriod * frameBytes;
    size_t availBytes = rt_ringbuffer_read_space(gCaptureRing);
    uint32 availFrames = (uint32)(availBytes / frameBytes);
    uint32 primeFrames = ((uint32)kEnginePeriod * gCapturePrimeHalves + 1) / 2;

    if (!gCapturePrimed) {
        if (availFrames < primeFrames) {
            for (int32 p = 0; p < kMaxPorts; p++) {
                Port &port = gPorts[p];
                if (port.used.load(std::memory_order_acquire) && port.type == JD_PORT_AUDIO &&
                    port.direction == JD_PORT_INPUT && port.audio)
                    memset(port.audio, 0, kEnginePeriod * sizeof(float));
            }
            return;
        }
        if (availFrames > primeFrames) {
            rt_ringbuffer_read_advance(gCaptureRing, (availFrames - primeFrames) * frameBytes);
            availFrames = primeFrames;
            availBytes = availFrames * frameBytes;
        }
        gCapturePrimed = true;
    }

    float capBuf[JD_MAX_PERIOD * kOutChannels];
    bool dry = availBytes < needBytes;
    size_t readBytes = dry ? availBytes : needBytes;
    if (readBytes > 0)
        rt_ringbuffer_read(gCaptureRing, (char *)capBuf, readBytes);
    if (dry) {
        memset((char *)capBuf + readBytes, 0, needBytes - readBytes);
        if (gCapturePrimed) {
            if (gHoldLatency.load(std::memory_order_relaxed) == 0) {
                gCapturePrimed = false;
                if (gCapturePrimeHalves < kCapturePrimeHalvesMax)
                    gCapturePrimeHalves++;
            }
            if (gCb.xrun)
                gCb.xrun(gArg);
        }
    }

    int32 latFrames = (int32)availFrames + kEnginePeriod;
    if (latFrames > gLatCur)
        gLatCur = latFrames;
    bigtime_t periodUs = (bigtime_t)(1e6 * kEnginePeriod / kEngineRate);
    if (++gLatCycles * periodUs >= kLatencyWindowUs) {
        gLatPrev = gLatCur;
        gLatCur = latFrames;
        gLatCycles = 0;
    }
    int32 reported = gLatCur > gLatPrev ? gLatCur : gLatPrev;
    if (reported > 0 &&
        (!gHoldLatency.load(std::memory_order_relaxed) ||
         gCaptureLatencyFrames.load(std::memory_order_relaxed) == 0))
        gCaptureLatencyFrames.store(reported, std::memory_order_relaxed);

    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (!port.used.load(std::memory_order_acquire) || port.type != JD_PORT_AUDIO ||
            port.direction != JD_PORT_INPUT || !port.audio)
            continue;
        int32 ch = port.captureChannel.load(std::memory_order_relaxed);
        if (ch >= 0 && ch < kOutChannels) {
            for (int32 f = 0; f < kEnginePeriod; f++)
                port.audio[f] = capBuf[f * kOutChannels + ch];
        } else {
            memset(port.audio, 0, kEnginePeriod * sizeof(float));
        }
    }
}

/* ---- mix output ports into the staging buffer ---- */

void mix_outputs_to_staging()
{
    memset(gStaging, 0, (size_t)kEnginePeriod * kOutChannels * sizeof(float));
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (!port.used.load(std::memory_order_acquire) || port.type != JD_PORT_AUDIO ||
            port.direction != JD_PORT_OUTPUT || port.playbackMask == 0 || !port.audio)
            continue;
        for (int32 ch = 0; ch < kOutChannels; ch++) {
            if (!(port.playbackMask & (1u << ch)))
                continue;
            for (int32 f = 0; f < kEnginePeriod; f++)
                gStaging[f * kOutChannels + ch] += port.audio[f];
        }
    }
}

/* ---- MIDI fill/send ---- */

void fill_midi(Port &port, bigtime_t cycleTime)
{
    MidiBuffer *m = port.midi;
    m->count = 0;
    if (!port.midiRing)
        return;
    bigtime_t periodUs = (bigtime_t)(1e6 * kEnginePeriod / kEngineRate);
    bigtime_t playerLat = gPlayer ? gPlayer->Latency() : 5333;
    bigtime_t delay = periodUs + playerLat;
    gMidiDelayFrames.store((int32)(delay * kEngineRate / 1e6), std::memory_order_relaxed);
    bigtime_t windowStart = cycleTime - delay;
    bigtime_t windowEnd = windowStart + periodUs;
    uint32 last = 0;
    MidiTimedEvent ev;
    while (rt_ringbuffer_peek(port.midiRing, (char *)&ev, sizeof ev) == sizeof ev) {
        if (ev.time >= windowEnd)
            break;
        rt_ringbuffer_read_advance(port.midiRing, sizeof ev);
        if (m->count >= (uint32)kMidiMaxEvents)
            continue;
        uint32 offset = 0;
        if (ev.time > windowStart)
            offset = (uint32)((ev.time - windowStart) * kEngineRate / 1e6);
        if (offset >= (uint32)kEnginePeriod)
            offset = (uint32)kEnginePeriod - 1;
        if (offset < last)
            offset = last;
        last = offset;
        uint32 i = m->count++;
        memcpy(m->data[i], ev.data, ev.size);
        m->events[i].time = offset;
        m->events[i].size = ev.size;
        m->events[i].buffer = m->data[i];
    }
}

void send_midi(bigtime_t cycleTime)
{
    bool any = false;
    bigtime_t playerLat = gPlayer ? gPlayer->Latency() : 5333;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.type != JD_PORT_MIDI || port.direction != JD_PORT_OUTPUT ||
            !port.used.load(std::memory_order_acquire))
            continue;
        MidiBuffer *m = port.midi;
        for (uint32 i = 0; i < m->count && port.midiRing; i++) {
            MidiTimedEvent ev = {};
            ev.time =
                cycleTime + playerLat + (bigtime_t)(m->events[i].time * 1e6 / kEngineRate);
            ev.size = (uint8)m->events[i].size;
            memcpy(ev.data, m->data[i], ev.size);
            if (rt_ringbuffer_write_space(port.midiRing) >= sizeof ev) {
                rt_ringbuffer_write(port.midiRing, (const char *)&ev, sizeof ev);
                any = true;
            }
        }
        m->count = 0;
    }
    if (any && gMidiSem >= 0)
        release_sem_etc(gMidiSem, 1, B_DO_NOT_RESCHEDULE);
}

/* ---- MIDI writer thread ---- */

int32 midi_writer_thread(void *)
{
    while (!gMidiQuit.load(std::memory_order_acquire)) {
        acquire_sem_etc(gMidiSem, 1, B_RELATIVE_TIMEOUT, 100000);
        for (int32 p = 0; p < kMaxPorts; p++) {
            Port &port = gPorts[p];
            if (port.type != JD_PORT_MIDI || port.direction != JD_PORT_OUTPUT || !port.midiRing ||
                !port.midiOut)
                continue;
            MidiTimedEvent ev;
            while (rt_ringbuffer_read(port.midiRing, (char *)&ev, sizeof ev) == sizeof ev)
                port.midiOut->SprayData(ev.data, ev.size, true, ev.time);
        }
    }
    return 0;
}

/* ---- MIDI utilities ---- */

void midi_endpoint_name(const char *shortName, char *name, size_t len)
{
    unsigned n;
    if (sscanf(shortName, "midi_in_%u", &n) == 1)
        snprintf(name, len, "%s MIDI in %u", gNodeName, n);
    else if (sscanf(shortName, "midi_out_%u", &n) == 1)
        snprintf(name, len, "%s MIDI out %u", gNodeName, n);
    else if (strcmp(shortName, "control_in") == 0)
        snprintf(name, len, "%s control in", gNodeName);
    else
        snprintf(name, len, "%s %s", gNodeName, shortName);
}

BMidiEndpoint *find_remote_endpoint(const char *name, bool producer)
{
    if (!name)
        return NULL;
    if (strncmp(name, kMidiPrefix, strlen(kMidiPrefix)) == 0)
        name += strlen(kMidiPrefix);
    int32 id = 0;
    while (BMidiEndpoint *e = producer ? (BMidiEndpoint *)BMidiRoster::NextProducer(&id)
                                       : (BMidiEndpoint *)BMidiRoster::NextConsumer(&id)) {
        if (e->IsRemote() && strcmp(e->Name(), name) == 0)
            return e;
        e->Release();
    }
    return NULL;
}

void midi_disconnect_all(Port &port)
{
    int32 id = 0;
    if (port.midiIn) {
        while (BMidiProducer *p = BMidiRoster::NextProducer(&id)) {
            if (p->IsConnected(port.midiIn))
                p->Disconnect(port.midiIn);
            p->Release();
        }
    }
    if (port.midiOut) {
        BList *conns = port.midiOut->Connections();
        for (int32 i = 0; conns && i < conns->CountItems(); i++) {
            BMidiConsumer *c = (BMidiConsumer *)conns->ItemAt(i);
            port.midiOut->Disconnect(c);
            c->Release();
        }
        delete conns;
    }
}

int midi_connect(const char *source, const char *destination, bool connect)
{
    Port *in = port_by_full_name(destination);
    Port *out = port_by_full_name(source);
    BMidiProducer *producer = NULL;
    BMidiConsumer *consumer = NULL;
    BMidiEndpoint *other = NULL;
    if (in && in->type == JD_PORT_MIDI && in->direction == JD_PORT_INPUT && in->midiIn) {
        other = find_remote_endpoint(source, true);
        producer = (BMidiProducer *)other;
        consumer = in->midiIn;
    } else if (out && out->type == JD_PORT_MIDI && out->direction == JD_PORT_OUTPUT &&
               out->midiOut) {
        other = find_remote_endpoint(destination, false);
        producer = out->midiOut;
        consumer = (BMidiConsumer *)other;
    }
    if (!other)
        return -1;
    int result = 0;
    bool connected = producer->IsConnected(consumer);
    if (connect && connected)
        result = EEXIST;
    else if (connect != connected &&
             (connect ? producer->Connect(consumer) : producer->Disconnect(consumer)) != B_OK)
        result = -1;
    other->Release();
    return result;
}

const char **midi_get_ports(int flags)
{
    struct Name {
        char name[192];
    };
    int32 count = 0;
    Name names[256];
    bool producers = (flags & JD_PORT_OUTPUT) != 0;
    int32 id = 0;
    while (BMidiEndpoint *e = producers ? (BMidiEndpoint *)BMidiRoster::NextProducer(&id)
                                        : (BMidiEndpoint *)BMidiRoster::NextConsumer(&id)) {
        if (e->IsRemote() && count < 256) {
            snprintf(names[count].name, sizeof names[0].name, "%s%s", kMidiPrefix, e->Name());
            count++;
        }
        e->Release();
    }
    if (count == 0)
        return NULL;
    size_t bytes = ((size_t)count + 1) * sizeof(char *);
    for (int32 i = 0; i < count; i++)
        bytes += strlen(names[i].name) + 1;
    char **list = (char **)malloc(bytes);
    if (!list)
        return NULL;
    char *text = (char *)(list + count + 1);
    for (int32 i = 0; i < count; i++) {
        size_t len = strlen(names[i].name) + 1;
        memcpy(text, names[i].name, len);
        list[i] = text;
        text += len;
    }
    list[count] = NULL;
    return (const char **)list;
}

/* ---- BSoundPlayer callback ---- */

void player_callback(void *cookie, void *buffer, size_t size,
                     const media_raw_audio_format &format)
{
    (void)cookie;
    (void)format;
    if (!gThreadInitDone) {
        gThreadInitDone = true;
        if (gCb.thread_init)
            gCb.thread_init(gArg);
    }
    float *out = (float *)buffer;
    uint32 frameSize = kOutChannels * sizeof(float);
    uint32 frames = (uint32)(size / frameSize);
    uint32 written = 0;
    while (written < frames) {
        if (gStagingAvail <= 0) {
            bigtime_t cycleTime = system_time();
            fill_capture_ports();
            for (int32 p = 0; p < kMaxPorts; p++) {
                Port &port = gPorts[p];
                if (port.used.load(std::memory_order_acquire) && port.type == JD_PORT_MIDI &&
                    port.direction == JD_PORT_INPUT)
                    fill_midi(port, cycleTime);
            }
            if (gCb.process)
                gCb.process((jd_nframes_t)kEnginePeriod, gArg);
            mix_outputs_to_staging();
            send_midi(cycleTime);
            gStagingAvail = kEnginePeriod;
            gStagingPos = 0;
            gCycles.fetch_add(1, std::memory_order_release);
        }
        int32 n = std::min((int32)(frames - written), gStagingAvail);
        memcpy(out + written * kOutChannels, gStaging + gStagingPos * kOutChannels,
               (size_t)n * kOutChannels * sizeof(float));
        written += (uint32)n;
        gStagingPos += n;
        gStagingAvail -= n;
    }
}

/* ---- backend table functions ---- */

const char **mk_get_ports(int type, int flags);
void mk_free_ports(const char **ports);

int mk_open(const char *clientName, const JdBackendCallbacks *cb, void *arg, char *err,
            size_t errLen)
{
    if (gPlayer)
        return 0;
    if (clientName && *clientName)
        snprintf(gClientPrefix, sizeof gClientPrefix, "%s:", clientName);
    if (cb)
        gCb = *cb;
    else
        memset(&gCb, 0, sizeof gCb);
    gArg = arg;
    gThreadInitDone = false;
    gStagingAvail = 0;
    gStagingPos = 0;
    gCapturePrimed = false;
    gCapturePrimeHalves = kCapturePrimeHalvesFirst;
    gLatCur = gLatPrev = -1;
    gLatCycles = 0;
    gCaptureLatencyFrames.store(0);

    size_t ringBytes = (size_t)kEnginePeriod * kOutChannels * sizeof(float) * kCaptureRingPeriods;
    gCaptureRing = rt_ringbuffer_create(ringBytes);
    if (!gCaptureRing) {
        snprintf(err, errLen, "Out of memory (capture ring).");
        return -1;
    }

    media_raw_audio_format fmt;
    memset(&fmt, 0, sizeof fmt);
    fmt.format = media_raw_audio_format::B_AUDIO_FLOAT;
    fmt.channel_count = kOutChannels;
    fmt.frame_rate = kEngineRate;
    fmt.byte_order = B_MEDIA_HOST_ENDIAN;
    fmt.buffer_size = kEnginePeriod * kOutChannels * sizeof(float);
    gPlayer = new (std::nothrow)
        BSoundPlayer(&fmt, gNodeName, player_callback, NULL, NULL);
    if (!gPlayer || gPlayer->InitCheck() != B_OK) {
        snprintf(err, errLen, "Could not open audio playback%s%s.",
                 gPlayer ? ": " : "", gPlayer ? strerror(gPlayer->InitCheck()) : "");
        delete gPlayer;
        gPlayer = NULL;
        rt_ringbuffer_free(gCaptureRing);
        gCaptureRing = NULL;
        return -1;
    }
    gPlayer->SetVolume(1.0f);

    gMidiQuit.store(0);
    gMidiSem = create_sem(0, "kasen MIDI out");
    if (gMidiSem >= 0) {
        gMidiThread =
            spawn_thread(midi_writer_thread, "kasen MIDI writer", B_URGENT_PRIORITY, NULL);
        if (gMidiThread >= 0)
            resume_thread(gMidiThread);
    }
    return 0;
}

int mk_activate(void)
{
    if (!gPlayer)
        return -1;
    const char **playback = mk_get_ports(JD_PORT_AUDIO, JD_PORT_INPUT | JD_PORT_PHYSICAL);
    if (playback) {
        for (int32 p = 0; p < kMaxPorts; p++) {
            Port &port = gPorts[p];
            if (!port.used.load(std::memory_order_acquire) || port.type != JD_PORT_AUDIO ||
                port.direction != JD_PORT_OUTPUT)
                continue;
            if (strcmp(port.shortName, "out_1") == 0 && playback[0])
                port.playbackMask |= 1u << 0;
            else if (strcmp(port.shortName, "out_2") == 0 && playback[1])
                port.playbackMask |= 1u << 1;
            else if (strcmp(port.shortName, "metronome") == 0) {
                if (playback[0])
                    port.playbackMask |= 1u << 0;
                if (playback[1])
                    port.playbackMask |= 1u << 1;
            }
        }
        mk_free_ports(playback);
    }
    gPlayer->Start();
    gPlayer->SetHasData(true);
    return 0;
}

void mk_close(void)
{
    if (!gPlayer)
        return;
    gPlayer->SetHasData(false);
    gPlayer->Stop(true, false);
    stop_recorder();
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.type == JD_PORT_MIDI && port.used.load(std::memory_order_acquire)) {
            midi_disconnect_all(port);
            if (port.direction == JD_PORT_INPUT && port.midiIn)
                port.midiIn->Unregister();
            else if (port.direction == JD_PORT_OUTPUT && port.midiOut)
                port.midiOut->Unregister();
        }
    }
    if (gMidiThread >= 0) {
        gMidiQuit.store(1, std::memory_order_release);
        release_sem(gMidiSem);
        status_t result;
        wait_for_thread(gMidiThread, &result);
        gMidiThread = -1;
    }
    if (gMidiSem >= 0) {
        delete_sem(gMidiSem);
        gMidiSem = -1;
    }
    delete gPlayer;
    gPlayer = NULL;
    delete gRecorder;
    gRecorder = NULL;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        free(port.audio);
        port.audio = NULL;
        free(port.midi);
        port.midi = NULL;
        if (port.midiIn) {
            port.midiIn->Release();
            port.midiIn = NULL;
        }
        if (port.midiOut) {
            port.midiOut->Release();
            port.midiOut = NULL;
        }
        if (port.midiRing) {
            rt_ringbuffer_free(port.midiRing);
            port.midiRing = NULL;
        }
        port.playbackMask = 0;
        port.captureChannel.store(-1);
        port.used.store(0);
    }
    if (gCaptureRing) {
        rt_ringbuffer_free(gCaptureRing);
        gCaptureRing = NULL;
    }
    memset(&gCb, 0, sizeof gCb);
    gArg = NULL;
    gThreadInitDone = false;
    gStagingAvail = 0;
}

jd_nframes_t mk_sample_rate(void)
{
    return (jd_nframes_t)lrintf(kEngineRate);
}

jd_nframes_t mk_buffer_size(void)
{
    return (jd_nframes_t)kEnginePeriod;
}

static int32 max_period()
{
    return kEnginePeriod > JD_MAX_PERIOD ? kEnginePeriod : JD_MAX_PERIOD;
}

JdPort *mk_port_register(const char *shortName, int type, int direction)
{
    if (!shortName)
        return NULL;
    for (int32 p = 0; p < kMaxPorts; p++) {
        Port &port = gPorts[p];
        if (port.used.load(std::memory_order_acquire))
            continue;
        if (type == JD_PORT_MIDI) {
            if (!port.midi)
                port.midi = (MidiBuffer *)calloc(1, sizeof(MidiBuffer));
            if (!port.midiRing)
                port.midiRing = rt_ringbuffer_create(kMidiRingBytes);
            if (!port.midi || !port.midiRing)
                return NULL;
            port.midi->count = 0;
            rt_ringbuffer_read_advance(port.midiRing, rt_ringbuffer_read_space(port.midiRing));
            char name[96];
            midi_endpoint_name(shortName, name, sizeof name);
            if (direction & JD_PORT_INPUT) {
                if (!port.midiIn)
                    port.midiIn = new (std::nothrow) JdMidiIn(name, port.midiRing);
                if (!port.midiIn)
                    return NULL;
                port.midiIn->SetName(name);
                if (port.midiIn->Register() != B_OK)
                    fprintf(stderr, "%s: %s is not on the MIDI roster\n", gNodeName, name);
            } else {
                if (!port.midiOut)
                    port.midiOut = new (std::nothrow) BMidiLocalProducer(name);
                if (!port.midiOut)
                    return NULL;
                port.midiOut->SetName(name);
                if (port.midiOut->Register() != B_OK)
                    fprintf(stderr, "%s: %s is not on the MIDI roster\n", gNodeName, name);
            }
        } else {
            if (!port.audio)
                port.audio = (float *)calloc((size_t)max_period(), sizeof(float));
            if (!port.audio)
                return NULL;
        }
        port.type = type;
        port.direction = (direction & JD_PORT_INPUT) ? JD_PORT_INPUT : JD_PORT_OUTPUT;
        snprintf(port.shortName, sizeof port.shortName, "%s", shortName);
        snprintf(port.fullName, sizeof port.fullName, "%s%s", gClientPrefix, shortName);
        port.playbackMask = 0;
        port.captureChannel.store(-1);
        port.used.store(1, std::memory_order_release);
        return (JdPort *)&port;
    }
    return NULL;
}

void mk_port_unregister(JdPort *jp)
{
    Port *port = (Port *)jp;
    if (!port)
        return;
    if (port->type == JD_PORT_AUDIO && port->direction == JD_PORT_INPUT) {
        port->captureChannel.store(-1, std::memory_order_relaxed);
        if (count_capture_connections() == 0)
            stop_recorder();
    }
    if (port->type == JD_PORT_MIDI) {
        midi_disconnect_all(*port);
        if (port->direction == JD_PORT_INPUT && port->midiIn)
            port->midiIn->Unregister();
        else if (port->direction == JD_PORT_OUTPUT && port->midiOut)
            port->midiOut->Unregister();
    }
    port->playbackMask = 0;
    port->used.store(0, std::memory_order_release);
}

const char *mk_port_name(JdPort *jp)
{
    return jp ? ((Port *)jp)->fullName : NULL;
}

jd_nframes_t mk_port_capture_latency(JdPort *jp)
{
    Port *port = (Port *)jp;
    if (!port)
        return 0;
    if (port->type == JD_PORT_MIDI) {
        int32 frames = gMidiDelayFrames.load(std::memory_order_relaxed);
        return port->direction == JD_PORT_INPUT && frames > 0 ? (jd_nframes_t)frames : 0;
    }
    if (port->type == JD_PORT_AUDIO && port->direction == JD_PORT_INPUT &&
        port->captureChannel.load(std::memory_order_relaxed) >= 0) {
        int32 lat = gCaptureLatencyFrames.load(std::memory_order_relaxed);
        return lat > 0 ? (jd_nframes_t)lat : 0;
    }
    return 0;
}

void *mk_port_buffer(JdPort *jp, jd_nframes_t nframes)
{
    (void)nframes;
    Port *port = (Port *)jp;
    return port->type == JD_PORT_MIDI ? (void *)port->midi : (void *)port->audio;
}

uint32_t mk_midi_event_count(void *buf)
{
    return buf ? ((MidiBuffer *)buf)->count : 0;
}

int mk_midi_event_get(JdMidiEvent *event, void *buf, uint32_t index)
{
    MidiBuffer *m = (MidiBuffer *)buf;
    if (!m || index >= m->count)
        return -1;
    *event = m->events[index];
    return 0;
}

void mk_midi_clear(void *buf)
{
    if (buf)
        ((MidiBuffer *)buf)->count = 0;
}

int mk_midi_event_write(void *buf, jd_nframes_t time, const uint8_t *data, size_t size)
{
    MidiBuffer *m = (MidiBuffer *)buf;
    if (!m || !data || size < 1 || size > 3 || m->count >= (uint32)kMidiMaxEvents)
        return -1;
    uint32 i = m->count++;
    memcpy(m->data[i], data, size);
    m->events[i].time = time;
    m->events[i].size = size;
    m->events[i].buffer = m->data[i];
    return 0;
}

const char **mk_get_ports(int type, int flags)
{
    if (type == JD_PORT_MIDI)
        return midi_get_ports(flags);
    if (type != JD_PORT_AUDIO)
        return NULL;

    int32 count = 0;
    const char *names[4];
    if (flags & JD_PORT_OUTPUT) {
        names[count++] = kCaptureNames[0];
        names[count++] = kCaptureNames[1];
    } else {
        names[count++] = kPlaybackNames[0];
        names[count++] = kPlaybackNames[1];
    }
    if (count == 0)
        return NULL;
    size_t bytes = ((size_t)count + 1) * sizeof(char *);
    for (int32 i = 0; i < count; i++)
        bytes += strlen(names[i]) + 1;
    char **list = (char **)malloc(bytes);
    if (!list)
        return NULL;
    char *text = (char *)(list + count + 1);
    for (int32 i = 0; i < count; i++) {
        size_t len = strlen(names[i]) + 1;
        memcpy(text, names[i], len);
        list[i] = text;
        text += len;
    }
    list[count] = NULL;
    return (const char **)list;
}

void mk_free_ports(const char **ports)
{
    free((void *)ports);
}

int mk_connect(const char *source, const char *destination)
{
    if (is_midi_port(source) || is_midi_port(destination))
        return midi_connect(source, destination, true);

    Port *output = port_by_full_name(source);
    if (output && output->type == JD_PORT_AUDIO && output->direction == JD_PORT_OUTPUT) {
        for (int32 ch = 0; ch < kOutChannels; ch++) {
            if (strcmp(destination, kPlaybackNames[ch]) == 0) {
                output->playbackMask |= (1u << ch);
                return 0;
            }
        }
        fprintf(stderr, "%s: connect %s to %s: unknown playback port\n", gNodeName,
                source, destination ? destination : "(null)");
        return -1;
    }

    Port *input = port_by_full_name(destination);
    if (!input || input->type != JD_PORT_AUDIO || input->direction != JD_PORT_INPUT) {
        fprintf(stderr, "%s: connect to %s: not an input port\n", gNodeName,
                destination ? destination : "(null)");
        return -1;
    }
    for (int32 ch = 0; ch < kOutChannels; ch++) {
        if (strcmp(source, kCaptureNames[ch]) == 0) {
            input->captureChannel.store(ch, std::memory_order_relaxed);
            if (count_capture_connections() > 0)
                ensure_recorder();
            return 0;
        }
    }
    fprintf(stderr, "%s: connect %s: unknown capture source\n", gNodeName,
            source ? source : "(null)");
    return -1;
}

int mk_disconnect(const char *source, const char *destination)
{
    if (is_midi_port(source) || is_midi_port(destination))
        return midi_connect(source, destination, false) == -1 ? -1 : 0;

    Port *output = port_by_full_name(source);
    if (output && output->type == JD_PORT_AUDIO && output->direction == JD_PORT_OUTPUT) {
        for (int32 ch = 0; ch < kOutChannels; ch++) {
            if (strcmp(destination, kPlaybackNames[ch]) == 0) {
                output->playbackMask &= ~(1u << ch);
                return 0;
            }
        }
        return -1;
    }

    Port *input = port_by_full_name(destination);
    if (input && input->type == JD_PORT_AUDIO && input->direction == JD_PORT_INPUT) {
        input->captureChannel.store(-1, std::memory_order_relaxed);
        if (count_capture_connections() == 0)
            stop_recorder();
        return 0;
    }
    return -1;
}

struct MkRtStart {
    void *(*fn)(void *);
    void *arg;
    std::atomic<int32> tid;
};

static void *mk_rt_start(void *raw)
{
    MkRtStart *start = static_cast<MkRtStart *>(raw);
    void *(*fn)(void *) = start->fn;
    void *arg = start->arg;
    start->tid.store((int32)syscall(SYS_gettid), std::memory_order_release);
    return fn(arg);
}

int mk_create_rt_thread(pthread_t *thread, void *(*fn)(void *), void *arg)
{
    MkRtStart start;
    start.fn = fn;
    start.arg = arg;
    start.tid.store(0, std::memory_order_relaxed);
    if (pthread_create(thread, NULL, mk_rt_start, &start) != 0)
        return -1;
    int32 tid = 0;
    while ((tid = start.tid.load(std::memory_order_acquire)) == 0)
        sched_yield();
    set_thread_priority(tid, B_URGENT_PRIORITY);
    return 0;
}

void mk_hold_latency(int hold)
{
    gHoldLatency.store(hold ? 1 : 0, std::memory_order_relaxed);
}

int mk_port_connections(JdPort *jp, void (*fn)(const char *name, void *ctx), void *ctx)
{
    Port *port = (Port *)jp;
    if (!port || !fn)
        return -1;

    if (port->type == JD_PORT_MIDI) {
        char name[192];
        if (port->direction == JD_PORT_INPUT && port->midiIn) {
            int32 id = 0;
            while (BMidiProducer *p = BMidiRoster::NextProducer(&id)) {
                if (p->IsRemote() && p->IsConnected(port->midiIn)) {
                    snprintf(name, sizeof name, "%s%s", kMidiPrefix, p->Name());
                    fn(name, ctx);
                }
                p->Release();
            }
            return 0;
        }
        if (port->direction == JD_PORT_OUTPUT && port->midiOut) {
            BList *conns = port->midiOut->Connections();
            for (int32 i = 0; conns && i < conns->CountItems(); i++) {
                BMidiConsumer *c = (BMidiConsumer *)conns->ItemAt(i);
                if (c->IsRemote()) {
                    snprintf(name, sizeof name, "%s%s", kMidiPrefix, c->Name());
                    fn(name, ctx);
                }
                c->Release();
            }
            delete conns;
            return 0;
        }
        return -1;
    }

    if (port->type == JD_PORT_AUDIO && port->direction == JD_PORT_OUTPUT) {
        for (int32 ch = 0; ch < kOutChannels; ch++)
            if (port->playbackMask & (1u << ch))
                fn(kPlaybackNames[ch], ctx);
        return 0;
    }

    if (port->type == JD_PORT_AUDIO && port->direction == JD_PORT_INPUT) {
        int32 ch = port->captureChannel.load(std::memory_order_relaxed);
        if (ch >= 0 && ch < kOutChannels)
            fn(kCaptureNames[ch], ctx);
        return 0;
    }

    return -1;
}

const JdBackend kMediaKitBackend = {
    JD_BACKEND_ABI,
    "Media Kit",
    mk_open,
    mk_activate,
    mk_close,
    mk_sample_rate,
    mk_buffer_size,
    mk_port_register,
    mk_port_unregister,
    mk_port_name,
    mk_port_capture_latency,
    mk_port_buffer,
    mk_midi_event_count,
    mk_midi_event_get,
    mk_midi_clear,
    mk_midi_event_write,
    mk_get_ports,
    mk_free_ports,
    mk_connect,
    mk_disconnect,
    mk_create_rt_thread,
    mk_hold_latency,
    mk_port_connections,
};

} /* namespace */

extern "C" const JdBackend *jackdaw_mediakit_backend_entry(uint32_t abi)
{
    return abi == JD_BACKEND_ABI ? &kMediaKitBackend : NULL;
}

extern "C" void jackdaw_mediakit_set_node_name(const char *name)
{
    if (gPlayer || !name || !*name)
        return;
    snprintf(gNodeName, sizeof gNodeName, "%s", name);
}
