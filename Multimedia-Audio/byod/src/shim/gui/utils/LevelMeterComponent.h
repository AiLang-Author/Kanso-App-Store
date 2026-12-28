// The levels that the window's meters show. In upstream this is a JUCE view.

#pragma once

#include <pch.h>

struct LevelMeterComponent
{
    using LevelDataType = std::array<std::atomic<float>, 2>;
};
