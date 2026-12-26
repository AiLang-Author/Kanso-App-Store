#ifndef KANSO_OZONE_SOFTWARE_FRAME_H
#define KANSO_OZONE_SOFTWARE_FRAME_H

#include "kanso_ozone.h"

#include <stdint.h>

// Pack a damaged rectangle out of a BGRA frame for
// kanso_ozone_window_present. The clip matches OzoneWindow::Present.
// A non-positive width or height packs the whole frame. An origin
// outside the frame returns -EINVAL. The packed rows are tight
// (src_stride == width * 4). Returns 0, or a negative errno.
// -ENOSPC means packed_cap is too small.

int KansoOzonePackFrame(const uint8_t* frame, int32_t frame_stride,
	int32_t frame_width, int32_t frame_height, int32_t x, int32_t y,
	int32_t width, int32_t height, uint8_t* packed, int32_t packed_cap,
	struct kanso_ozone_present* present);

#endif
