#include "ui_translate.h"

#include "isa_floor.h"

#include <errno.h>
#include <string.h>

namespace {

const int32_t kShift = 0x1;
const int32_t kCommand = 0x2;
const int32_t kControl = 0x4;
const int32_t kOption = 0x40;

void
CopyText(const struct kanso_ozone_event* event, struct KansoOzoneUiEvent* out)
{
	int32_t length = event->text_len;
	if (length < 0)
		length = 0;
	if (length > KANSO_OZONE_TEXT_MAX)
		length = KANSO_OZONE_TEXT_MAX;
	if (length > 0)
		memcpy(out->text, event->text, static_cast<size_t>(length));
	out->text_len = length;
}

}  // namespace

int
KansoOzoneTranslate(const struct kanso_ozone_event* event,
	struct KansoOzoneUiEvent* out)
{
	if (event == nullptr || out == nullptr)
		return -EINVAL;
	if (event->type < KANSO_OZONE_EVENT_NONE
		|| event->type > KANSO_OZONE_EVENT_IME)
		return -EINVAL;

	memset(out, 0, sizeof(*out));
	out->type = event->type;
	out->window = event->window;
	out->x = event->x;
	out->y = event->y;
	out->dx = event->dx;
	out->dy = event->dy;
	out->buttons = event->buttons;
	out->modifiers = event->modifiers;
	out->key = event->key;
	out->raw_char = event->raw_char;
	out->clicks = event->clicks;
	out->detail = event->detail;
	out->shift = (event->modifiers & kShift) != 0;
	out->command = (event->modifiers & kCommand) != 0;
	out->control = (event->modifiers & kControl) != 0;
	out->option = (event->modifiers & kOption) != 0;
	CopyText(event, out);

	bool button = event->type == KANSO_OZONE_EVENT_MOUSE_DOWN
		|| event->type == KANSO_OZONE_EVENT_MOUSE_UP;
	if (button)
		out->changed = event->detail;
	bool sized = event->type == KANSO_OZONE_EVENT_BOUNDS
		|| event->type == KANSO_OZONE_EVENT_ZOOM;
	if (sized) {
		out->bounds_width = static_cast<int32_t>(event->dx);
		out->bounds_height = static_cast<int32_t>(event->dy);
	}
	return 0;
}

bool
KansoOzoneStateFromEvent(int32_t current,
	const struct kanso_ozone_event* event, int32_t* next)
{
	(void)current;
	if (event == nullptr || next == nullptr)
		return false;
	if (event->type == KANSO_OZONE_EVENT_ZOOM)
		return false;
	if (event->type == KANSO_OZONE_EVENT_MINIMIZE && event->detail != 0) {
		*next = KANSO_OZONE_STATE_MINIMIZED;
		return true;
	}
	return false;
}
