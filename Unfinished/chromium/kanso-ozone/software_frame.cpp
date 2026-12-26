#include "software_frame.h"

#include "isa_floor.h"
#include "sse2_blit.h"

#include <errno.h>
#include <stdint.h>

int
KansoOzonePackFrame(const uint8_t* frame, int32_t frame_stride,
	int32_t frame_width, int32_t frame_height, int32_t x, int32_t y,
	int32_t width, int32_t height, uint8_t* packed, int32_t packed_cap,
	struct kanso_ozone_present* present)
{
	if (present != nullptr) {
		present->x = 0;
		present->y = 0;
		present->width = 0;
		present->height = 0;
		present->src = nullptr;
		present->src_stride = 0;
	}
	if (frame == nullptr || packed == nullptr || present == nullptr)
		return -EINVAL;
	if (frame_width <= 0 || frame_height <= 0)
		return -EINVAL;
	if (frame_stride < frame_width * 4)
		return -EINVAL;

	if (width <= 0 || height <= 0) {
		x = 0;
		y = 0;
		width = frame_width;
		height = frame_height;
	}
	if (x < 0 || y < 0 || x >= frame_width || y >= frame_height)
		return -EINVAL;
	if (x + width > frame_width)
		width = frame_width - x;
	if (y + height > frame_height)
		height = frame_height - y;
	if (width <= 0 || height <= 0)
		return 0;

	int32_t stride = width * 4;
	int64_t bytes = static_cast<int64_t>(stride) * static_cast<int64_t>(height);
	if (bytes > packed_cap)
		return -ENOSPC;

	const uint8_t* source = frame
		+ static_cast<int64_t>(y) * static_cast<int64_t>(frame_stride)
		+ static_cast<int64_t>(x) * 4;
	kanso_sse2_copy_rows(packed, stride, source, frame_stride, stride, height);
	present->x = x;
	present->y = y;
	present->width = width;
	present->height = height;
	present->src = packed;
	present->src_stride = stride;
	return 0;
}
