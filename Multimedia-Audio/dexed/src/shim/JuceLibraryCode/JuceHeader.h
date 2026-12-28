// What upstream's filter takes from JUCE. It asks for "../JuceLibraryCode/JuceHeader.h",
// which is found from the empty folder "here".

#pragma once

namespace juce {

template <typename Type>
struct MathConstants {
	static constexpr Type pi = static_cast<Type>(3.141592653589793238L);
};

}	// namespace juce
