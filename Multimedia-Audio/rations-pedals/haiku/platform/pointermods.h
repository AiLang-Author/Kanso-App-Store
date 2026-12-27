// The modifier keys NAMp's view passes to its editor with a pointer event.

#pragma once

namespace Steinberg
{

enum PointerMod : unsigned {
	kPointerShift = 1u << 0,
	kPointerControl = 1u << 1,
};

} // namespace Steinberg
