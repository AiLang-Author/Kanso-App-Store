#ifndef KANSO_OZONE_CLIENT_H
#define KANSO_OZONE_CLIENT_H

#include "kanso_ozone.h"

#include <stdint.h>

// Windows the platform is tracking. A title-bar zoom updates the size
// and leaves state alone. Minimize with detail 1 sets MINIMIZED.
// Unminimize does not guess the restored mode.

struct KansoOzoneClientWindow {
	int32_t id;
	int32_t x;
	int32_t y;
	int32_t width;
	int32_t height;
	int32_t state;
	int alive;
};

struct KansoOzoneClient {
	struct KansoOzoneClientWindow windows[8];
	int32_t count;
};

void KansoOzoneClientClear(struct KansoOzoneClient* client);

// Returns 0, -EINVAL, or -ENOSPC.
int KansoOzoneClientAdd(struct KansoOzoneClient* client, int32_t id,
	int32_t width, int32_t height);

struct KansoOzoneClientWindow* KansoOzoneClientFind(
	struct KansoOzoneClient* client, int32_t id);

// Returns 1 when the event closed this window, 0 when it was applied,
// and -EINVAL when client or event is null.
int KansoOzoneClientApply(struct KansoOzoneClient* client,
	const struct kanso_ozone_event* event);

#endif
