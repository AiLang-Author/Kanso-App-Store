#include "host.h"

#include "isa_floor.h"
#include "software_frame.h"

#include <errno.h>

int
KansoOzoneShowSoftwareFrame(const struct KansoOzoneHostOps* ops,
	const char* signature, const struct kanso_ozone_window_spec* spec,
	const struct KansoOzoneSoftwareFrame* frame, uint8_t* packed,
	int32_t packed_cap, int32_t* window_id, int32_t* event_fd)
{
	if (ops == nullptr || spec == nullptr || frame == nullptr
		|| packed == nullptr)
		return -EINVAL;
	if (ops->initialize == nullptr || ops->screen == nullptr
		|| ops->window_create == nullptr || ops->window_show == nullptr
		|| ops->window_present == nullptr)
		return -EINVAL;

	int32_t fd = -1;
	int status = ops->initialize(ops->ctx, signature, &fd);
	if (status != 0)
		return status;
	if (event_fd != nullptr)
		*event_fd = fd;

	struct kanso_ozone_screen screen;
	status = ops->screen(ops->ctx, &screen);
	if (status != 0)
		return status;

	int32_t id = ops->window_create(ops->ctx, spec);
	if (id <= 0)
		return id < 0 ? id : -EINVAL;
	if (window_id != nullptr)
		*window_id = id;

	status = ops->window_show(ops->ctx, id, 1);
	if (status != 0)
		return status;

	struct kanso_ozone_present present;
	status = KansoOzonePackFrame(frame->pixels, frame->stride, frame->width,
		frame->height, frame->damage_x, frame->damage_y, frame->damage_width,
		frame->damage_height, packed, packed_cap, &present);
	if (status != 0)
		return status;
	if (present.width <= 0 || present.height <= 0)
		return 0;
	return ops->window_present(ops->ctx, id, &present);
}
