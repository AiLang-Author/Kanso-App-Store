// Plays the notes with upstream's engine. Process() and what it calls belong to the
// thread of the sound, the rest may be called from any thread.

#pragma once

#include "Voice.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct Engine;

// What a host sends between two blocks, or in one.
struct Event {
	enum Kind {
		kNoteOn, kNoteOff, kBend, kWheel, kBreath, kFoot, kPortaTime, kPortaSwitch,
		kPedal, kTouch, kSoundOff, kReset, kNotesOff
	};

	Kind	kind;
	int		at;			// samples from the start of the block
	int		channel;	// 0 to 15
	int		value;		// the key, 0 to 127, or for kBend 0 to 16383
	int		velocity;
};

// What a song keeps besides the settings.
struct Extra {
	std::string	name;			// of the voice
	Bank		bank;			// that it came from
	int			number = 0;		// in the bank
	std::string	scale;			// the text of a Scala .scl file, or nothing
	std::string	scaleName;
	std::string	keys;			// the text of a .kbm file, or nothing
	std::string	keysName;
};

// Whether an operator is heard itself, and how much the key scaling adds to the output
// level of an operator, in its units. The bytes are the 21 of the operator.
bool IsCarrier(int algorithm, int op);
int LevelScaling(int key, const uint8_t* bytes);

class Synth {
public:
	Synth();
	~Synth();

	void Init(double rate);
	// Right after Init. The engine makes 64 samples at a time and starts notes only
	// between them. These steps are then the same for each time in the song, in samples.
	void Align(int64_t time);		// not while Process() runs
	void Set(int id, double plain);
	void Process(std::vector<Event>& events, float* out, int count);

	// From the keyboard in the window.
	void Press(int key, int velocity);
	void Release(int key);
	void Panic() { fPanic = true; }

	Extra GetExtra() const;
	void SetExtra(const Extra& extra);
	// Another number after each change.
	int ExtraVersion() const { return fExtraVersion; }
	// False with the reason when the files are not right. Then nothing changes.
	bool Retune(const std::string& scale, const std::string& keys,
		std::string& problem);

	// For the window: the peak since the last call, how loud an operator is from 0 to 1,
	// and in which step its envelope is, -1 for none.
	float Peak() { return fPeak.exchange(0); }
	float OperatorLevel(int op) const { return fLevels[op - 1]; }
	int OperatorStep(int op) const { return fSteps[op - 1]; }
	int PitchStep() const { return fSteps[kOperators]; }
	bool Sounds(int key) const
	{
		return (fHeld[key / 64].load(std::memory_order_relaxed) >> (key % 64) & 1) != 0;
	}

private:
	void Reset();
	void TakeWaiting();
	void Take(const Event& event);
	void KeyDown(int channel, int key, int velocity);
	void KeyUp(int channel, int key);
	void LetGo(int voice);
	void Silence();
	void Pedal(bool down);
	int Shift() const;
	void Look();

	static const int kTouches = 256;		// a power of 2

	std::unique_ptr<Engine>	fEngine;
	double					fValues[kSettingCount];
	bool					fChanged = false;	// the voice, for the notes that sound

	std::atomic<uint32_t>	fTouches[kTouches];	// from the keyboard in the window
	std::atomic<unsigned>	fTouchIn{0};
	std::atomic<unsigned>	fTouchOut{0};
	std::atomic<bool>		fPanic{false};

	std::atomic<float>		fPeak{0};
	std::atomic<float>		fLevels[kOperators];
	std::atomic<int>		fSteps[kOperators + 1];
	std::atomic<uint64_t>	fHeld[2];

	mutable std::mutex		fExtraLock;
	Extra					fExtra;
	std::atomic<int>		fExtraVersion{0};
	std::mutex				fTuningLock;
};
