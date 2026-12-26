#include "client.h"

#include "isa_floor.h"
#include "ui_translate.h"

#include <errno.h>
#include <string.h>

void
KansoOzoneClientClear(struct KansoOzoneClient* client)
{
	if (client == nullptr)
		return;
	memset(client, 0, sizeof(*client));
}

int
KansoOzoneClientAdd(struct KansoOzoneClient* client, int32_t id,
	int32_t width, int32_t height)
{
	if (client == nullptr || id <= 0 || width <= 0 || height <= 0)
		return -EINVAL;
	if (client->count >= 8)
		return -ENOSPC;
	struct KansoOzoneClientWindow* window = &client->windows[client->count];
	memset(window, 0, sizeof(*window));
	window->id = id;
	window->width = width;
	window->height = height;
	window->state = KANSO_OZONE_STATE_NORMAL;
	window->alive = 1;
	client->count += 1;
	return 0;
}

struct KansoOzoneClientWindow*
KansoOzoneClientFind(struct KansoOzoneClient* client, int32_t id)
{
	if (client == nullptr)
		return nullptr;
	int32_t i = 0;
	while (i < client->count) {
		if (client->windows[i].id == id)
			return &client->windows[i];
		i += 1;
	}
	return nullptr;
}

int
KansoOzoneClientApply(struct KansoOzoneClient* client,
	const struct kanso_ozone_event* event)
{
	if (client == nullptr || event == nullptr)
		return -EINVAL;
	struct KansoOzoneUiEvent ui;
	if (KansoOzoneTranslate(event, &ui) != 0)
		return 0;
	struct KansoOzoneClientWindow* window = KansoOzoneClientFind(client,
		ui.window);
	if (window == nullptr || !window->alive)
		return 0;

	if (ui.type == KANSO_OZONE_EVENT_CLOSE) {
		window->alive = 0;
		return 1;
	}
	if (ui.type == KANSO_OZONE_EVENT_BOUNDS || ui.type == KANSO_OZONE_EVENT_ZOOM) {
		window->x = static_cast<int32_t>(ui.x);
		window->y = static_cast<int32_t>(ui.y);
		if (ui.bounds_width > 0)
			window->width = ui.bounds_width;
		if (ui.bounds_height > 0)
			window->height = ui.bounds_height;
	}

	int32_t next = window->state;
	if (KansoOzoneStateFromEvent(window->state, event, &next))
		window->state = next;
	return 0;
}
