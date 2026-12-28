#include "Synth.h"

#include "sst/plugininfra/cpufeatures.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

Synth::Synth(const std::string& data)
	: fEngine(new SurgeSynthesizer(this, data))
{
	fEngine->hostProgram = "MediaWerks";
	fEngine->juceWrapperType = "VST3";
	fEngine->time_data.tempo = 120;
	fEngine->time_data.ppqPos = 0;
}

Synth::~Synth()
{
}

void
Synth::Start(double rate)
{
	fEngine->setSamplerate((float)rate);
	fAt = 0;
}

void
Synth::Stop()
{
	fEngine->audio_processing_active = false;
	fEngine->stopSound();
	fAt = 0;
	DoWaiting();
}

void
Synth::Do(std::function<void(SurgeSynthesizer&)> what)
{
	{
		std::lock_guard<std::mutex> lock(fDoLock);
		fDo.push_back(std::move(what));
	}
	if (!fEngine->audio_processing_active)
		DoWaiting();
}

void
Synth::DoWaiting()
{
	std::unique_lock<std::mutex> lock(fDoLock, std::try_to_lock);
	if (!lock.owns_lock())
		return;			// at the next block
	for (const auto& what : fDo)
		what(*fEngine);
	fDo.clear();
}

void
Synth::Restart(int64_t time)
{
	// The drift, the LFOs and the effects go on where they were unless the sound is
	// opened again.
	const std::string state = State();
	fEngine->audio_processing_active = false;
	fEngine->stopSound();
	fEngine->storage.rngGen.g.seed(1);
	fEngine->storage.noiseRng.reseed(1);
	srand(1);		// the engine draws from this one too
	SetState(state);
	fEngine->storage.rngGen.g.seed(1);
	std::memset(fEngine->output, 0, sizeof(fEngine->output));
	std::memset(fInput, 0, sizeof(fInput));
	fAt = (int)(((time % BLOCK_SIZE) + BLOCK_SIZE) % BLOCK_SIZE);
}

void
Synth::Process(const std::vector<NoteEvent>& events, const Tempo& tempo,
	const float* inLeft, const float* inRight, float* left, float* right, int count)
{
	// Without this, sounds that fade out take many times as long.
	auto guard = sst::plugininfra::cpufeatures::FPUStateGuard();
	SurgeSynthesizer& engine = *fEngine;
	if (!engine.audio_processing_active) {
		engine.stopSound();
		engine.audio_processing_active = true;
	}
	DoWaiting();
	const bool listens = inLeft != nullptr && inRight != nullptr;
	engine.process_input = listens;
	timedata& time = engine.time_data;
	time.tempo = tempo.tempo;
	time.isPlaying = engine.transportRunning = tempo.playing;
	if (tempo.playing)
		time.ppqPos = tempo.position;
	time.timeSigNumerator = tempo.numerator;
	time.timeSigDenominator = tempo.denominator;
	engine.resetStateFromTimeData();

	for (unsigned out = fTouchOut; out != fTouchIn; fTouchOut = ++out) {
		const uint32_t touch = fTouches[out % kTouches];
		const int key = touch >> 8 & 127;
		if ((touch & 127) != 0)
			engine.playNote(0, key, touch & 127, 0);
		else
			engine.releaseNote(0, key, 0);
	}

	size_t next = 0;
	for (int i = 0; i < count;) {
		while (next < events.size() && events[next].at <= i)
			Take(events[next++]);
		if (fAt == 0) {
			std::memcpy(engine.input, fInput, sizeof(fInput));
			engine.process();
			time.ppqPos += BLOCK_SIZE * time.tempo / (60 * engine.storage.samplerate);
		}
		int most = std::min(count - i, BLOCK_SIZE - fAt);
		if (next < events.size())
			most = std::min(most, std::max(events[next].at - i, 1));
		if (listens) {
			std::copy_n(inLeft + i, most, fInput[0] + fAt);
			std::copy_n(inRight + i, most, fInput[1] + fAt);
		}
		std::copy_n(engine.output[0] + fAt, most, left + i);
		std::copy_n(engine.output[1] + fAt, most, right + i);
		i += most;
		fAt = (fAt + most) % BLOCK_SIZE;
	}
	while (next < events.size())
		Take(events[next++]);
}

void
Synth::Take(const NoteEvent& event)
{
	const char channel = (char)event.channel;
	const int value = (int)std::lround(event.value * 127);
	switch (event.kind) {
		case NoteEvent::kNoteOn:
			fEngine->playNote(channel, (char)event.number, (char)std::max(value, 1), 0);
			break;
		case NoteEvent::kNoteOff:
			fEngine->releaseNote(channel, (char)event.number, (char)value);
			break;
		case NoteEvent::kBend:
			fEngine->pitchBend(channel, (int)std::lround(event.value * 16383) - 8192);
			break;
		case NoteEvent::kPressure:
			fEngine->channelAftertouch(channel, value);
			break;
		case NoteEvent::kKeyPressure:
			fEngine->polyAftertouch(channel, event.number, value);
			break;
		case NoteEvent::kControl:
			fEngine->channelController(channel, event.number, value);
			break;
		case NoteEvent::kSetting:
			Set(event.number, event.value);
			break;
	}
}

int
Synth::CountSettings() const
{
	return (int)fEngine->storage.getPatch().param_ptr.size();
}

bool
Synth::Has(int id) const
{
	if (id >= kMacroFirst)
		return id < kMacroFirst + kMacros;
	return id >= 0 && id < CountSettings()
		&& fEngine->storage.getPatch().param_ptr[id] != nullptr;
}

double
Synth::Get(int id) const
{
	if (!Has(id))
		return 0;
	if (id >= kMacroFirst)
		return fEngine->getMacroParameterTarget01(id - kMacroFirst);
	SurgeSynthesizer::ID number;
	fEngine->fromSynthSideId(id, number);
	return fEngine->getParameter01(number);
}

void
Synth::Set(int id, double value)
{
	// The host sends back each change of the window. To set the type of an oscillator or
	// effect again would undo what came after it.
	if (!Has(id) || std::fabs(Get(id) - value) < 1e-6)
		return;
	if (id >= kMacroFirst) {
		fEngine->setMacroParameter01(id - kMacroFirst, (float)value);
		return;
	}
	SurgeSynthesizer::ID number;
	fEngine->fromSynthSideId(id, number);
	fEngine->setParameter01(number, (float)value, true);
}

std::string
Synth::State()
{
	fEngine->populateDawExtraState();
	void* data = nullptr;		// stays with the engine
	const unsigned size = fEngine->saveRaw(&data);
	return data == nullptr ? "" : std::string((const char*)data, size);
}

void
Synth::SetState(const std::string& state)
{
	fEngine->enqueuePatchForLoad(state.data(), (int)state.size());
	fEngine->processAudioThreadOpsWhenAudioEngineUnavailable();
	// The tuning is of the song and not of the sound, so it is kept beside it.
	fEngine->loadFromDawExtraState();
}

void
Synth::Press(int key, int velocity)
{
	const unsigned in = fTouchIn;
	if (in - fTouchOut >= kTouches)
		return;
	fTouches[in % kTouches] = (uint32_t)((key & 127) << 8 | (velocity & 127));
	fTouchIn = in + 1;
}
