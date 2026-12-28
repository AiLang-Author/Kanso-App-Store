// The pedalboard for the plug-in and its window, without any header of JUCE: those of
// JUCE and of the Interface Kit do not fit into one file.
//
// The board belongs to JUCE's thread. The window asks it to do something and goes on at
// once. What there is to see comes back as a Picture, so that a slow preset or the sound
// never holds the window up.

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct Color {
	uint8_t	red = 0;
	uint8_t	green = 0;
	uint8_t	blue = 0;

	bool operator==(const Color&) const = default;
};

// A knob, a menu or a switch of a pedal, or of the whole board when pedal is 0.
struct ControlKey {
	uint64_t	pedal = 0;
	int			number = -1;

	bool operator==(const ControlKey&) const = default;
};

struct Control {
	enum Kind { kKnob, kMenu, kSwitch };

	ControlKey				key;
	Kind					kind = kKnob;
	std::string				name;
	std::string				text;			// the value, with its unit
	float					value = 0;		// from 0 to 1
	float					normal = 0;
	float					middle = 0;		// where the ring of a knob starts
	int						choice = 0;
	std::vector<std::string> choices;
	bool					enabled = true;
	int						host = -1;		// its number in the host

	bool operator==(const Control&) const = default;
};

struct Port {
	enum Kind { kAudio, kModulation, kLevel };

	Kind		kind = kAudio;
	std::string	about;
	bool		used = false;

	bool operator==(const Port&) const = default;
};

struct Pedal {
	enum Face { kPlain, kMeter, kTuner, kScope, kLevels, kMidi };

	uint64_t				id = 0;
	std::string				name;
	Color					color;
	Color					light;
	float					x = 0;			// of the board, from 0 to 1
	float					y = 0;
	bool					on = true;
	bool					fixed = false;	// the input or the output
	int						host = -1;		// the number of its switch in the host
	std::vector<Port>		in;
	std::vector<Port>		out;
	std::vector<Control>	controls;
	Face					face = kPlain;
	std::string				faceText;
	float					faceValue = 0;
	bool					faceOn = false;
	std::vector<float>		facePoints;

	bool operator==(const Pedal&) const = default;
};

struct Cable {
	uint64_t	from = 0;
	int			out = 0;
	uint64_t	to = 0;
	int			in = 0;

	bool operator==(const Cable&) const = default;
};

struct Picture {
	uint64_t				done = 0;		// the last thing asked for that is in it
	std::vector<Pedal>		pedals;			// the input and the output come first
	std::vector<Cable>		cables;
	std::vector<Control>	globals;
	std::string				preset;
	bool					changed = false;	// since the preset was opened
	bool					undo = false;
	bool					redo = false;
	// Of the circuit of one pedal, after its menu item for that.
	uint64_t				partsOf = 0;
	std::string				partsNote;
	std::vector<Control>	parts;
};

struct MenuItem {
	int						id = 0;			// 0: a title, or a line when it has no name
	std::string				name;
	bool					marked = false;
	bool					enabled = true;
	std::vector<MenuItem>	items;			// of a menu in this menu
};

struct PedalType {
	std::string	name;
	std::string	group;
	int			in = 0;
	int			out = 0;
};

struct PedalInfo {
	std::string	name;
	std::string	about;
	std::string	authors;
	std::string	link;
};

struct PresetName {
	std::string	name;
	std::string	group;
};

struct MidiEvent {
	int		offset;		// in samples
	uint8_t	bytes[3];
};

class Board;

class Desk {
public:
	// What a host may show and move: the settings of the board, then 12 places for each
	// of 40 pedals. The numbers stay the same whatever is on the board.
	static constexpr int kGlobals = 10;
	static constexpr int kPlaces = 500;
	static constexpr int kParameters = kGlobals + kPlaces;

	Desk();
	~Desk();
	Desk(const Desk&) = delete;
	Desk& operator=(const Desk&) = delete;

	// For the sound. Init, Save and Load wait for the board.
	void Init(double rate, int block);
	// Until EndMixdown, Process plays a new copy of the board from its start. Not all
	// pedals go back to their start in Init, and two mixdowns have to be the same.
	void StartMixdown(double rate, int block);
	void EndMixdown() { fMixdown = false; }
	void Process(float* const* channels, int count, int samples, const MidiEvent* midi,
		int events, bool bypass, double tempo);
	int Latency() const;
	std::vector<char> Save();
	bool Load(const void* data, size_t size);
	void Move(int parameter, float value);		// as the host says

	// For the host, from its own thread. They may wait a moment for the board.
	struct Parameter {
		std::string	name;
		float		value = 0;
		float		normal = 0;
		int			steps = 0;		// 0: turns without steps
		bool		used = false;
	};
	std::vector<Parameter> Parameters();
	std::string TextOf(int parameter, float value);
	bool ValueOf(int parameter, const std::string& text, float& value);

	// For the window.
	void Watch(bool on);
	std::shared_ptr<const Picture> Look();
	uint64_t Asked() const { return fAsked; }
	uint64_t Layout() const { return fLayout; }	// changes with the pedals and their names
	std::string Message();		// what went wrong, once
	std::string Question();		// asks for a file of these kinds ("*.wav;*.aif"),
								// once
	void Answer(const std::string& path);	// empty: none

	void Begin(const ControlKey& key);
	void Turn(const ControlKey& key, float value);
	void End(const ControlKey& key);
	void Set(const ControlKey& key, float value);
	void Choose(const ControlKey& key, int choice);
	void TurnOn(uint64_t pedal, bool on);
	void Learn(uint64_t pedal, bool on);

	void Add(const std::string& name, float x, float y);
	void AddToEnd(const std::string& name, float x, float y);
	void Insert(const Cable& cable, const std::string& name, float x, float y);
	void PutInto(const Cable& cable, uint64_t pedal);
	void Replace(uint64_t pedal, const std::string& name);	// empty: takes it out
	void Duplicate(uint64_t pedal);
	void Remove(const std::vector<uint64_t>& pedals);
	void Place(uint64_t pedal, float x, float y);
	void Connect(const Cable& cable);
	void Disconnect(const Cable& cable);
	void Undo();
	void Redo();
	void OpenPreset(int number);
	void OpenPreset(const std::string& path);
	void SavePreset(const std::string& path);
	void PickMenu(uint64_t pedal, int id);
	void HideParts();

	// These wait for the board, for a menu that was asked for.
	std::vector<MenuItem> MenuOf(uint64_t pedal);
	PedalInfo InfoOf(uint64_t pedal);
	std::vector<PresetName> Presets();

	static const std::vector<PedalType>& Types();
	static bool Fits(const Picture& picture, const Cable& cable);

private:
	struct Watcher;

	void Ask(std::function<void(Board&)> work);

	std::shared_ptr<Board>			fBoard;
	std::shared_ptr<Board>			fCopy;		// for mixdowns
	bool							fMixdown = false;
	std::unique_ptr<Watcher>		fWatcher;
	std::mutex						fLock;		// for what follows
	std::shared_ptr<const Picture>	fPicture;
	std::string						fMessage;
	std::string						fQuestion;
	std::atomic<uint64_t>			fAsked { 0 };
	std::atomic<uint64_t>			fDone { 0 };
	std::atomic<uint64_t>			fLayout { 1 };
};
