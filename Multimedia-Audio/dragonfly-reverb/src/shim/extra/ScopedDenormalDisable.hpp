#pragma once

#include <xmmintrin.h>

// Numbers too small to hear cost the processor a lot of time. While one of these
// lives they count as zero.
class ScopedDenormalDisable {
public:
	ScopedDenormalDisable()
		:
		fBefore(_mm_getcsr())
	{
		_mm_setcsr(fBefore | 0x8040);
	}

	~ScopedDenormalDisable() { _mm_setcsr(fBefore); }

	ScopedDenormalDisable(const ScopedDenormalDisable&) = delete;
	ScopedDenormalDisable& operator=(const ScopedDenormalDisable&) = delete;

private:
	unsigned int	fBefore;
};
