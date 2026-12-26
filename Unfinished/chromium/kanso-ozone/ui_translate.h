#ifndef KANSO_OZONE_UI_TRANSLATE_H
#define KANSO_OZONE_UI_TRANSLATE_H

#include "kanso_ozone.h"

#include <stdint.h>

// One pipe event in the shape a platform event source consumes.
// changed is the mouse button mask that went down or up (event.detail
// on a mouse button event, otherwise 0). For a bounds or zoom event,
// bounds_width and bounds_height are the client size in pixels.

struct KansoOzoneUiEvent {
	int32_t type;
	int32_t window;
	float x;
	float y;
	float dx;
	float dy;
	int32_t buttons;
	int32_t changed;
	int32_t modifiers;
	int32_t key;
	int32_t raw_char;
	int32_t clicks;
	int32_t detail;
	int32_t text_len;
	char text[KANSO_OZONE_TEXT_MAX];
	int shift;
	int command;
	int control;
	int option;
	int32_t bounds_width;
	int32_t bounds_height;
};

// Returns 0, or -EINVAL. Modifier flags use the Haiku bits:
// shift 0x1, command 0x2, control 0x4, option 0x40.
int KansoOzoneTranslate(const struct kanso_ozone_event* event,
	struct KansoOzoneUiEvent* out);

// True when the event itself names the next window state. A title-bar
// zoom posts KANSO_OZONE_EVENT_ZOOM and does not change get_state, so
// this returns false and leaves *next alone. Unminimize also returns
// false: the visible mode was saved by the module, and the platform
// has to call get_state. Minimize with detail 1 writes MINIMIZED.
bool KansoOzoneStateFromEvent(int32_t current,
	const struct kanso_ozone_event* event, int32_t* next);

#endif
