#pragma once

// The little that upstream's DSP.cpp takes from the DISTRHO Plugin Framework.

#include <cmath>
#include <cstdint>
#include <limits>

static inline bool
d_isNotEqual(float a, float b)
{
	return std::fabs(a - b) >= std::numeric_limits<float>::epsilon();
}
