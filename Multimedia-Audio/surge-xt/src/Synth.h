// Plays the notes with the engine of Surge XT. Process() belongs to the thread of the
// sound. As in upstream's own window, settings may be changed from any thread.

#pragma once

#include "SurgeSynthesizer.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// What a host sends between two blocks, or in one.
struct NoteEvent {
	enum Kind { kNoteOn, kNoteOff, kBend, kPressure, kKeyPressure, kControl, kSetting };

	Kind	kind;
	int		at;			// samples from the start of the block
	int		channel;	// 0 to 15
	int		number;		// the key, the control, or the setting
	double	value;		// from 0 to 1
};

struct Tempo {
	double	tempo = 120;
	double	position = 0;		// in quarter notes
	int		numerator = 4;
	int		denominator = 4;
	bool	playing = false;
};

// The settings of the engine have its own numbers, the macros these.
static const int kMacroFirst = 5000;
static const int kMacros = n_customcontrollers;

class Synth : private SurgeSynthesizer::PluginLayer {
public:
	explicit Synth(const std::string& data);
	~Synth();

	SurgeSynthesizer& Engine() { return *fEngine; }

	void Start(double rate);
	void Stop();
	// For a mixdown, from this sample of the song. The engine makes 32 samples at a time.
	void Restart(int64_t time);
	// What comes in is for the vocoder and the sounds that ask for it, or null. It is
	// heard 32 samples later.
	void Process(const std::vector<NoteEvent>& events, const Tempo& tempo,
		const float* inLeft, const float* inRight, float* left, float* right, int count);

	// Runs this between two blocks of the sound, or now when nothing plays. It is for what
	// must not change while the engine reads it.
	void Do(std::function<void(SurgeSynthesizer&)> what);

	int CountSettings() const;		// without the macros
	bool Has(int id) const;
	double Get(int id) const;		// from 0 to 1
	void Set(int id, double value);	// nothing happens when it has that value

	std::string State();
	void SetState(const std::string& state);

	// From the keyboard in the window.
	void Press(int key, int velocity);
	void Release(int key) { Press(key, 0); }

private:
	void surgeParameterUpdated(const SurgeSynthesizer::ID&, float) override {}
	void surgeMacroUpdated(long, float) override {}
	void Take(const NoteEvent& event);
	void DoWaiting();

	static const int kTouches = 256;		// a power of 2

	std::unique_ptr<SurgeSynthesizer>	fEngine;
	int						fAt = 0;		// in the 32 samples
	float					fInput[2][BLOCK_SIZE] = {};
	std::mutex				fDoLock;
	std::vector<std::function<void(SurgeSynthesizer&)>> fDo;
	std::atomic<uint32_t>	fTouches[kTouches];
	std::atomic<unsigned>	fTouchIn{0};
	std::atomic<unsigned>	fTouchOut{0};
};
