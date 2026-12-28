// The handling of notes comes from upstream's PluginProcessor.cpp and PluginMidi.cpp.
// Differences:
// - In mono mode a higher key takes over again, as up to version 1.0.1.
// - A song sounds the same each time: everything starts from zero.
// - MPE is a setting, instead of being on until two notes come on one channel.
// - All notes off releases transposed notes too.

#include "Synth.h"

#include "PluginFx.h"
#include "engine/EngineMkI.h"
#include "engine/EngineOpl.h"
#include "msfa/dx7note.h"
#include "msfa/env.h"
#include "msfa/exp2.h"
#include "msfa/freqlut.h"
#include "msfa/lfo.h"
#include "msfa/pitchenv.h"
#include "msfa/porta.h"
#include "msfa/sin.h"
#include "msfa/tuning.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <new>

// From upstream's dx7note.cc.
int ScaleLevel(int key, int breakPoint, int leftDepth, int rightDepth, int leftCurve,
	int rightCurve);

static const int kNotes = 16;
static const int kBendMiddle = 0x2000;
static const float kDxVelocity = 0.7874015f;	// 100/127: a DX7 never sends more

// The engine never sets the feedback of a new note and the phase of the LFO. From
// memory that is zero, each mixdown starts the same.
template <typename Type>
struct FromZero {
	template <typename... Arguments>
	static Type* Make(Arguments&&... arguments)
	{
		void* memory = std::calloc(1, sizeof(Type));
		if (memory == nullptr)
			throw std::bad_alloc();
		return new (memory) Type(std::forward<Arguments>(arguments)...);
	}
	void operator()(Type* object) const
	{
		object->~Type();
		std::free(object);
	}
	using Pointer = std::unique_ptr<Type, FromZero>;
};

struct Note {
	FromZero<Dx7Note>::Pointer	sound;
	int							channel = 0;
	int							key = -1;		// with the transposition
	int							velocity = 0;
	bool						down = false;
	bool						sustained = false;
	bool						live = false;
	int							age = -1;
};

struct Engine {
	FmCore								modern;
	EngineMkI							markOne;
	EngineOpl							opl;
	Controllers							controllers;
	FromZero<Lfo>::Pointer				lfo;
	PluginFx							filter;
	Note								notes[kNotes];
	uint8_t								patch[kVoiceBytes + kNameLength + 1] = {};
	float								rest[N];	// made but not yet asked for
	int									restCount = 0;
	int									next = 0;	// the note to look at first
	int									last = 0;	// the note that began last
	int									age = 0;
	bool								pedal = false;
	double								rate = 0;
	std::shared_ptr<TuningState>		tuning = createStandardTuning();
	// Under the lock of the tuning.
	std::shared_ptr<TuningState>		waiting;
	std::shared_ptr<TuningState>		old;
};

bool
IsCarrier(int algorithm, int op)
{
	return FmCore::isCarrier(algorithm, kOperators - op);
}

int
LevelScaling(int key, const uint8_t* bytes)
{
	return ScaleLevel(key, bytes[kBreakPoint], bytes[kLeftDepth], bytes[kRightDepth],
		bytes[kLeftCurve], bytes[kRightCurve]);
}

Synth::Synth()
	: fEngine(new Engine)
{
	static std::once_flag sOnce;
	std::call_once(sOnce, [] {
		Exp2::init();
		Tanh::init();
		Sin::init();
	});
	for (auto& touch : fTouches)
		touch = 0;
	for (auto& level : fLevels)
		level = 0;
	for (auto& step : fSteps)
		step = -1;
	for (auto& held : fHeld)
		held = 0;
	fEngine->controllers.core = &fEngine->markOne;
	for (int id = 0; id < kSettingCount; id++) {
		fValues[id] = std::nan("");
		Set(id, About(id).normal);
	}
}

Synth::~Synth() = default;

void
Synth::Init(double rate)
{
	// These tables are shared by all copies of the plug-in. They only change with the
	// rate, which is the same for all of them.
	static std::mutex sLock;
	static double sRate = 0;
	{
		std::lock_guard<std::mutex> lock(sLock);
		if (sRate != rate) {
			Freqlut::init(rate);
			Lfo::init(rate);
			PitchEnv::init(rate);
			Env::init_sr(rate);
			Porta::init_sr(rate);
			sRate = rate;
		}
	}
	fEngine->rate = rate;
	Reset();
}

void
Synth::Align(int64_t time)
{
	fEngine->restCount = (int)((N - (time % N + N) % N) % N);
	std::fill_n(fEngine->rest, fEngine->restCount, 0.f);
}

void
Synth::Reset()
{
	Engine& e = *fEngine;
	{
		std::lock_guard<std::mutex> lock(fTuningLock);
		if (e.waiting)
			e.tuning = std::move(e.waiting);
	}
	for (Note& note : e.notes) {
		note = Note();
		note.sound.reset(FromZero<Dx7Note>::Make(e.tuning, nullptr));
	}
	e.lfo.reset(FromZero<Lfo>::Make());
	e.lfo->reset(e.patch + kLfoSpeed);
	e.filter.init((int)e.rate);
	e.restCount = 0;
	e.next = e.last = e.age = 0;
	Take({ Event::kReset, 0, 0, 0, 0 });
	Set(kPortamento, fValues[kPortamento]);
	fChanged = false;
}

// Which notes of the scale a transposition is. Octaves go by the length of the scale.
int
Synth::Shift() const
{
	const int by = fEngine->patch[kTranspose] - 24;
	if (fEngine->tuning->is_standard_tuning() || by % 12 != 0
		|| !fEngine->controllers.transpose12AsScale)
		return by;
	return by / 12 * fEngine->tuning->scale_length();
}

void
Synth::Set(int id, double plain)
{
	Engine& e = *fEngine;
	Controllers& c = e.controllers;
	const bool changed = !(fValues[id] == plain);
	fValues[id] = plain;
	const int whole = (int)std::lround(plain);
	const bool on = plain > 0.5;
	if (id < kVoiceBytes) {
		if (!changed)
			return;
		if (id == kTranspose)
			Silence();
		e.patch[id] = (uint8_t)whole;
		fChanged = true;
		return;
	}
	if (id < kOutput) {
		// Operator 1 is the highest bit.
		const int bit = 1 << (kOperators - 1 - (id - kOperatorOn));
		uint8_t& bits = e.patch[kVoiceBytes + kNameLength];
		bits = on ? bits | bit : bits & ~bit;
		fChanged = fChanged || changed;
		return;
	}
	if (id >= kWheelRange && id <= kTouchBias) {
		FmMod* const from[] = { &c.wheel, &c.foot, &c.breath, &c.at };
		FmMod& mod = *from[(id - kWheelRange) / 4];
		switch ((id - kWheelRange) % 4) {
			case 0: mod.range = whole; break;
			case 1: mod.pitch = on; break;
			case 2: mod.amp = on; break;
			case 3: mod.eg = on; break;
		}
		c.refresh();
		return;
	}
	switch (id) {
		case kOutput: e.filter.uiGain = plain; break;
		case kCutoff: e.filter.uiCutoff = plain; break;
		case kResonance: e.filter.uiReso = plain; break;
		case kTune:
			// Up to a semitone. An octave is 1 << 24.
			c.masterTune = (int)(plain * kBendMiddle) * 2048.0f / 12;
			break;
		case kMono:
			if (changed)
				Silence();
			break;
		case kPortamento:
			c.portamento_cc = whole * 127 / 99;
			c.portamento_enable_cc = c.portamento_cc > 0;
			break;
		case kGlissando: c.portamento_gliss_cc = on; break;
		case kEngine:
			c.core = whole == kModern ? &e.modern
				: whole == kOpl ? static_cast<FmCore*>(&e.opl) : &e.markOne;
			break;
		case kBendUp: c.pitch_range_up = whole; break;
		case kBendDown: c.pitch_range_dn = whole; break;
		case kBendStep: c.pitch_step = whole; break;
		case kOctaves: c.transpose12AsScale = on; break;
		case kMpe:
			if (changed)
				Silence();
			c.mpeEnabled = on;
			break;
		case kMpeRange: c.mpePitchBendRange = whole; break;
	}
}

void
Synth::Process(std::vector<Event>& events, float* out, int count)
{
	Engine& e = *fEngine;
	TakeWaiting();
	if (fChanged) {
		fChanged = false;
		for (Note& note : e.notes)
			if (note.live)
				note.sound->update(e.patch, note.key, note.velocity, note.channel);
		e.lfo->reset(e.patch + kLfoSpeed);
	}

	auto next = events.begin();
	auto take = [&](int until) {
		for (; next != events.end() && next->at <= until; ++next)
			Take(*next);
	};
	const int ready = std::min(e.restCount, count);
	std::copy_n(e.rest, ready, out);
	std::copy(e.rest + ready, e.rest + e.restCount, e.rest);
	e.restCount -= ready;
	for (int i = ready; i < count; i += N) {
		take(i);
		AlignedBuf<int32_t, N> made;
		float sum[N] = {};
		std::fill_n(made.get(), N, 0);
		const int32_t wave = e.lfo->getsample();
		const int32_t delay = e.lfo->getdelay();
		for (Note& note : e.notes) {
			if (!note.live)
				continue;
			note.sound->compute(made.get(), wave, delay, &e.controllers);
			for (int k = 0; k < N; k++) {
				// 12 bits, as the converter of a DX7 has.
				const int32_t value = made.get()[k] >> 4;
				const int cut = value < -(1 << 24) ? 0x8000
					: value >= (1 << 24) ? 0x7fff : value >> 9;
				sum[k] += std::clamp(cut / (float)0x8000, -1.0f, 1.0f);
				made.get()[k] = 0;
			}
		}
		const int fits = std::min((int)N, count - i);
		std::copy_n(sum, fits, out + i);
		std::copy(sum + fits, sum + N, e.rest);
		e.restCount = N - fits;
	}
	take(count);
	if (count > 0)
		e.filter.process(out, count);

	float peak = 0;
	for (int i = 0; i < count; i++)
		peak = std::max(peak, std::fabs(out[i]));
	if (peak > fPeak.load(std::memory_order_relaxed))
		fPeak = peak;
	Look();
}

// What came from other threads.
void
Synth::TakeWaiting()
{
	Engine& e = *fEngine;
	if (fTuningLock.try_lock()) {
		if (e.waiting) {
			Silence();
			// The old one is freed by the thread that brings the next.
			e.old = std::move(e.tuning);
			e.tuning = std::move(e.waiting);
			for (Note& note : e.notes)
				note.sound->tuning_state_ = e.tuning;
		}
		fTuningLock.unlock();
	}
	if (fPanic.exchange(false))
		Silence();
	unsigned at = fTouchOut.load(std::memory_order_relaxed);
	for (; at != fTouchIn.load(std::memory_order_acquire); at++) {
		const uint32_t touch = fTouches[at % kTouches];
		const int key = touch & 0x7f;
		const int velocity = touch >> 8;
		if (velocity > 0)
			KeyDown(0, key, velocity);
		else
			KeyUp(0, key);
	}
	fTouchOut.store(at, std::memory_order_release);
}

void
Synth::Press(int key, int velocity)
{
	const unsigned at = fTouchIn.load(std::memory_order_relaxed);
	// Nobody plays when the host does not run. An old note would come much too late.
	if (at - fTouchOut.load(std::memory_order_acquire) >= (unsigned)kTouches)
		return;
	fTouches[at % kTouches] = (uint32_t)(key & 0x7f) | (uint32_t)velocity << 8;
	fTouchIn.store(at + 1, std::memory_order_release);
}

void
Synth::Release(int key)
{
	Press(key, 0);
}

void
Synth::Take(const Event& event)
{
	Engine& e = *fEngine;
	Controllers& c = e.controllers;
	switch (event.kind) {
		case Event::kNoteOn:
			KeyDown(event.channel, event.value, event.velocity);
			break;
		case Event::kNoteOff:
			KeyUp(event.channel, event.value);
			break;
		case Event::kBend:
			if (!c.mpeEnabled || event.channel == 0) {
				c.pitch_cc = event.value;
				break;
			}
			for (Note& note : e.notes)
				if (note.down && note.channel == event.channel) {
					note.sound->mpePitchBend = event.value;
					break;
				}
			break;
		case Event::kWheel: c.modwheel_cc = event.value; break;
		case Event::kBreath: c.breath_cc = event.value; break;
		case Event::kFoot: c.foot_cc = event.value; break;
		case Event::kTouch: c.aftertouch_cc = event.value; break;
		case Event::kPortaTime: c.portamento_cc = event.value; break;
		case Event::kPortaSwitch: c.portamento_enable_cc = event.value >= 64; break;
		case Event::kPedal: Pedal(event.value >= 64); break;
		case Event::kSoundOff: Silence(); break;
		case Event::kReset:
			c.pitch_cc = kBendMiddle;
			c.modwheel_cc = c.breath_cc = c.foot_cc = c.aftertouch_cc = 0;
			Pedal(false);
			break;
		case Event::kNotesOff:
			for (int i = 0; i < kNotes; i++)
				if (e.notes[i].down)
					LetGo(i);
			break;
	}
	c.refresh();
}

void
Synth::Pedal(bool down)
{
	fEngine->pedal = down;
	if (down)
		return;
	for (Note& note : fEngine->notes)
		if (note.sustained && !note.down) {
			note.sound->keyup();
			note.sustained = false;
		}
}

void
Synth::KeyDown(int channel, int key, int velocity)
{
	Engine& e = *fEngine;
	if (velocity <= 0) {
		KeyUp(channel, key);
		return;
	}
	key += Shift();
	if (key < 0 || key > 127)
		return;
	if (fValues[kSoftVelocity] > 0.5)
		velocity = std::max(1, (int)(velocity * kDxVelocity));

	// The best note to take: one that is silent, then one that is let go, then the same
	// key, then the oldest.
	bool first = true;
	int best = e.next;
	int bestScore = -1;
	for (int i = 0; i < kNotes; i++) {
		const int at = (e.next + i) % kNotes;
		const Note& note = e.notes[at];
		first = first && !note.down;
		const int score = (note.sound->isPlaying() ? 0 : 4) + (note.down ? 0 : 2)
			+ (note.key == key ? 1 : 0);
		if (score > bestScore || (score == bestScore && note.age < e.notes[best].age)) {
			best = at;
			bestScore = score;
		}
	}
	if (first)
		e.lfo->keydown();
	e.next = (best + 1) % kNotes;

	Note& note = e.notes[best];
	note.channel = channel;
	note.key = key;
	note.velocity = velocity;
	note.sustained = e.pedal;
	note.down = true;
	note.age = e.age++;
	// A note that still sounds would click.
	const bool stolen = note.sound->isPlaying();
	note.sound->init(e.patch, key, velocity, channel, &e.controllers);
	const bool sync = e.patch[kKeySync] != 0;
	if (sync && !stolen)
		note.sound->oscSync();
	if (e.notes[e.last].key != -1 && e.controllers.portamento_enable_cc
		&& e.controllers.portamento_cc > 0)
		note.sound->initPortamento(*e.notes[e.last].sound);

	if (fValues[kMono] > 0.5) {
		for (Note& other : e.notes) {
			if (!other.live)
				continue;
			if (!other.down) {
				other.live = false;
				note.sound->transferSignal(*other.sound);
				break;
			}
			if (other.key < key) {
				other.live = false;
				note.sound->transferState(*other.sound);
				break;
			}
			// The highest key is heard. This one waits.
			return;
		}
	} else if (!sync) {
		// Two of the same key would cancel each other out more or less by chance.
		for (Note& other : e.notes)
			if (&other != &note && other.sound->isPlaying() && other.key == key) {
				note.sound->transferPhase(*other.sound);
				break;
			}
	}
	note.live = true;
	e.last = best;
}

void
Synth::KeyUp(int channel, int key)
{
	key += Shift();
	for (int i = 0; i < kNotes; i++) {
		const Note& note = fEngine->notes[i];
		if (note.down && note.key == key
			&& (!fEngine->controllers.mpeEnabled || note.channel == channel)) {
			LetGo(i);
			return;
		}
	}
}

void
Synth::LetGo(int which)
{
	Engine& e = *fEngine;
	Note& note = e.notes[which];
	note.down = false;
	if (fValues[kMono] > 0.5 && note.live) {
		// Back to the highest key that is still held.
		Note* target = nullptr;
		for (Note& other : e.notes)
			if (other.down && (target == nullptr || other.key > target->key))
				target = &other;
		if (target != nullptr) {
			note.live = false;
			target->live = true;
			target->sound->transferState(*note.sound);
		}
	}
	if (e.pedal)
		note.sustained = true;
	else
		note.sound->keyup();
}

void
Synth::Silence()
{
	for (Note& note : fEngine->notes) {
		note.key = -1;
		note.down = note.sustained = note.live = false;
		if (note.sound)
			note.sound->oscSync();
	}
}

// For the window.
void
Synth::Look()
{
	uint64_t held[2] = {};
	Note* shown = nullptr;
	const int shift = Shift();
	for (Note& note : fEngine->notes) {
		const int key = note.key - shift;
		if (note.down && key >= 0 && key < 128)
			held[key / 64] |= 1ull << (key % 64);
		if (note.live && (shown == nullptr || note.down > shown->down
				|| (note.down == shown->down && note.age > shown->age)))
			shown = &note;
	}
	for (int i = 0; i < 2; i++)
		fHeld[i].store(held[i], std::memory_order_relaxed);
	VoiceStatus status = {};
	const bool sounds = shown != nullptr && shown->sound->isPlaying();
	if (sounds)
		shown->sound->peekVoiceStatus(status);
	for (int i = 0; i < kOperators; i++) {
		// 1 << 24 is full, and the engine starts with operator 6.
		fLevels[kOperators - 1 - i] = sounds ? status.amp[i] / (float)(1 << 24) : 0;
		fSteps[kOperators - 1 - i] = sounds ? status.ampStep[i] : -1;
	}
	fSteps[kOperators] = sounds ? status.pitchStep : -1;
}

Extra
Synth::GetExtra() const
{
	std::lock_guard<std::mutex> lock(fExtraLock);
	return fExtra;
}

void
Synth::SetExtra(const Extra& extra)
{
	std::lock_guard<std::mutex> lock(fExtraLock);
	fExtra = extra;
	fExtraVersion++;
}

bool
Synth::Retune(const std::string& scale, const std::string& keys, std::string& problem)
{
	juce::AlertWindow::Problem().clear();
	std::shared_ptr<TuningState> tuning;
	if (scale.empty() && keys.empty())
		tuning = createStandardTuning();
	else if (keys.empty())
		tuning = createTuningFromSCLData(scale);
	else if (scale.empty())
		tuning = createTuningFromKBMData(keys);
	else
		tuning = createTuningFromSCLAndKBMData(scale, keys);
	if (!tuning) {
		problem = juce::AlertWindow::Problem();
		return false;
	}
	std::shared_ptr<TuningState> old;	// is freed after the lock
	std::lock_guard<std::mutex> lock(fTuningLock);
	fEngine->waiting.swap(tuning);
	old.swap(fEngine->old);
	return true;
}
