#ifndef KANSO_OZONE_HOST_H
#define KANSO_OZONE_HOST_H

#include "kanso_ozone.h"

#include <stdint.h>

// The first paint a software Ozone platform performs. The function
// pointers are the C API. A test supplies fakes. The Chromium platform
// supplies kanso_ozone_initialize, kanso_ozone_screen,
// kanso_ozone_window_create, kanso_ozone_window_show, and
// kanso_ozone_window_present. This does not start app_server by itself.

struct KansoOzoneHostOps {
	void* ctx;
	int (*initialize)(void* ctx, const char* signature, int32_t* event_fd);
	int (*screen)(void* ctx, struct kanso_ozone_screen* screen);
	int32_t (*window_create)(void* ctx,
		const struct kanso_ozone_window_spec* spec);
	int (*window_show)(void* ctx, int32_t window, int32_t visible);
	int (*window_present)(void* ctx, int32_t window,
		const struct kanso_ozone_present* present);
};

// pixels is one BGRA frame. A non-positive damage size presents the
// whole frame. packed must hold the damaged rectangle tightly packed.
// On success *window_id is the created id and *event_fd is the poll fd.
// Either pointer may be null. Returns 0, or a negative errno. A failed
// step is not followed by the later steps.

struct KansoOzoneSoftwareFrame {
	const uint8_t* pixels;
	int32_t stride;
	int32_t width;
	int32_t height;
	int32_t damage_x;
	int32_t damage_y;
	int32_t damage_width;
	int32_t damage_height;
};

int KansoOzoneShowSoftwareFrame(const struct KansoOzoneHostOps* ops,
	const char* signature, const struct kanso_ozone_window_spec* spec,
	const struct KansoOzoneSoftwareFrame* frame, uint8_t* packed,
	int32_t packed_cap, int32_t* window_id, int32_t* event_fd);

#endif
