// Upstream's tuning shows what is wrong with a file in a box of JUCE. Here the window
// asks for the text and shows it.

#pragma once

#include <string>

namespace juce {

struct AlertWindow {
	enum AlertIconType { WarningIcon };

	static void showMessageBoxAsync(AlertIconType, const char*, const std::string& text,
		const char*)
	{
		Problem() = text;
	}

	static std::string& Problem()
	{
		thread_local std::string sProblem;
		return sProblem;
	}
};

}	// namespace juce
