// The few things that the engine of ZL Equalizer takes from JUCE. Upstream's list of
// settings goes through this into a plain table, which src/Equalizer.cpp reads.

#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace juce {

template <typename Type>
struct NormalisableRange {
	using Map = std::function<Type(Type, Type, Type)>;

	NormalisableRange() = default;
	NormalisableRange(Type least, Type most, Type step)
		: start(least), end(most), interval(step)
	{
	}
	NormalisableRange(Type least, Type most, Map from, Map to, Map snap)
		: start(least), end(most), fFrom(from), fTo(to), fSnap(snap)
	{
	}

	Type convertFrom0to1(Type part) const
	{
		return fFrom ? fFrom(start, end, part) : start + (end - start) * part;
	}
	Type convertTo0to1(Type value) const
	{
		return fTo ? fTo(start, end, value) : (value - start) / (end - start);
	}
	Type snapToLegalValue(Type value) const
	{
		if (fSnap)
			return fSnap(start, end, value);
		value = start + interval * std::round((value - start) / interval);
		return value < start ? start : value > end ? end : value;
	}

	Type	start = 0;
	Type	end = 1;
	Type	interval = 0;

private:
	Map		fFrom;
	Map		fTo;
	Map		fSnap;
};

struct StringArray : std::vector<std::string> {
	using std::vector<std::string>::vector;

	int size() const { return (int)std::vector<std::string>::size(); }
};

struct ParameterID {
	ParameterID(const std::string& name, int) : id(name) {}

	std::string	id;
};

struct Attributes {
	Attributes withAutomatable(bool on) const
	{
		Attributes copy = *this;
		copy.automatable = on;
		return copy;
	}
	Attributes withLabel(const std::string&) const { return *this; }
	Attributes withMeta(bool) const { return *this; }

	bool	automatable = true;
};

using AudioParameterFloatAttributes = Attributes;
using AudioParameterBoolAttributes = Attributes;
using AudioParameterChoiceAttributes = Attributes;

struct RangedAudioParameter {
	std::string					id;
	std::string					name;
	NormalisableRange<float>	range;
	StringArray					choices;	// none for a number
	float						normal = 0;
	bool						automatable = true;

	void beginChangeGesture() {}
	void setValueNotifyingHost(float) {}
	void endChangeGesture() {}
};

struct AudioParameterFloat : RangedAudioParameter {
	AudioParameterFloat(const ParameterID& key, const std::string& title,
		const NormalisableRange<float>& limits, float value, const Attributes& more)
	{
		id = key.id;
		name = title;
		range = limits;
		normal = value;
		automatable = more.automatable;
	}
};

struct AudioParameterChoice : RangedAudioParameter {
	AudioParameterChoice(const ParameterID& key, const std::string& title,
		const StringArray& all, int value, const Attributes& more)
	{
		id = key.id;
		name = title;
		range = NormalisableRange<float>(0, (float)(all.size() - 1), 1);
		choices = all;
		normal = (float)value;
		automatable = more.automatable;
	}
};

struct AudioParameterBool : AudioParameterChoice {
	AudioParameterBool(const ParameterID& key, const std::string& title, bool value,
		const Attributes& more)
		: AudioParameterChoice(key, title, { "Off", "On" }, value, more)
	{
	}
};

struct AudioProcessorValueTreeState {
	struct ParameterLayout {
		template <typename... All>
		void add(std::unique_ptr<All>... each)
		{
			(all.push_back(std::move(each)), ...);
		}

		std::vector<std::unique_ptr<RangedAudioParameter>> all;
	};
};

class AudioProcessor {
public:
	virtual ~AudioProcessor() = default;
	virtual void setLatencySamples(int samples) = 0;
};

// Upstream lets another thread tell the host about a new delay. Here that is only a
// number that anyone may read, so it needs no thread.
class AsyncUpdater {
public:
	virtual ~AsyncUpdater() = default;
	virtual void handleAsyncUpdate() = 0;
	void triggerAsyncUpdate() { handleAsyncUpdate(); }
};

}	// namespace juce
