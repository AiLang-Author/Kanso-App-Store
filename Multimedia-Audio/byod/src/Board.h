// The pedalboard: upstream's chain of pedals with its settings, presets and undo, in
// place of upstream's plug-in class.
//
// JUCE wants one thread for everything but the sound. Kanso gives each window its own
// thread, so there is one here for JUCE, and what touches the pedals from elsewhere
// goes through Run().

#pragma once

#include <pch.h>

#include "Desk.h"
#include "processors/chain/ProcessorChain.h"

class ParamForwardManager;
class StateManager;

class Board : public juce::AudioProcessor {
public:
	static std::shared_ptr<Board> Make();
	~Board() override;

	// Runs it in JUCE's thread and waits for the end. The sound must not call it.
	static void Run(const std::function<void()>& work);

	// Not while Process runs.
	void Init(double rate, int block);
	void Process(float* const* channels, int count, int samples, const MidiEvent* midi,
		int events, bool bypass, double tempo);
	int Latency() const { return latency; }

	juce::MemoryBlock Save();
	bool Load(const void* data, size_t size);

	ProcessorChain& Chain() { return *chain; }
	chowdsp::PresetManager& Presets() { return *presets; }
	juce::AudioProcessorValueTreeState& Settings() { return settings; }
	juce::UndoManager& Undo() { return undo; }

	// What JUCE asks of a plug-in.
	const juce::String getName() const override { return "BYOD"; }
	void prepareToPlay(double, int) override {}
	void releaseResources() override {}
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
	double getTailLengthSeconds() const override { return 0; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	juce::AudioProcessorEditor* createEditor() override { return nullptr; }
	bool hasEditor() const override { return false; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override {}
	void setStateInformation(const void*, int) override {}

private:
	Board();

	struct Tempo : juce::AudioPlayHead {
		juce::Optional<PositionInfo> getPosition() const override;
		std::atomic<double> beats { 120 };
	};

	juce::UndoManager						undo { 500000 };
	juce::AudioProcessorValueTreeState		settings;
	ProcessorStore							store;
	std::unique_ptr<chowdsp::PresetManager>	presets;
	std::unique_ptr<ParamForwardManager>	slots;
	std::unique_ptr<ProcessorChain>			chain;
	std::unique_ptr<StateManager>			state;

	Tempo									tempo;
	std::atomic<int>						latency { 0 };
	juce::MidiBuffer						notes;
	juce::AudioBuffer<float>				dry;
	chowdsp::DelayLine<float, chowdsp::DelayLineInterpolationTypes::None>
											dryDelay { 1 << 10 };
};
