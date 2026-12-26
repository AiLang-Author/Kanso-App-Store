#include "client.h"
#include "document.h"
#include "host.h"
#include "software_frame.h"
#include "ui_translate.h"

#include <cstdio>
#include <cstring>
#include <errno.h>

namespace {

int gFails = 0;

void
Expect(bool condition, const char* message)
{
	if (condition)
		return;
	std::fprintf(stderr, "fail: %s\n", message);
	gFails += 1;
}

void
Pixel(uint8_t* frame, int32_t stride, int32_t x, int32_t y, uint8_t value)
{
	uint8_t* pixel = frame + static_cast<int64_t>(y) * stride
		+ static_cast<int64_t>(x) * 4;
	pixel[0] = value;
	pixel[1] = value;
	pixel[2] = value;
	pixel[3] = 255;
}

void
TestPack()
{
	uint8_t frame[4 * 4 * 2];
	std::memset(frame, 0, sizeof(frame));
	int32_t index = 0;
	while (index < 8) {
		Pixel(frame, 16, index % 4, index / 4, static_cast<uint8_t>(index + 1));
		index += 1;
	}

	uint8_t packed[64];
	std::memset(packed, 0x5a, sizeof(packed));
	struct kanso_ozone_present present;
	int status = KansoOzonePackFrame(frame, 16, 4, 2, 1, 1, 2, 1, packed, 64,
		&present);
	Expect(status == 0, "pack damage");
	Expect(present.x == 1 && present.y == 1 && present.width == 2
		&& present.height == 1 && present.src_stride == 8, "damage rect");
	Expect(packed[0] == 6 && packed[4] == 7 && packed[8] == 0x5a,
		"tight damage pixels");

	status = KansoOzonePackFrame(frame, 16, 4, 2, 0, 0, 0, 0, packed, 64,
		&present);
	Expect(status == 0 && present.width == 4 && present.height == 2
		&& present.src_stride == 16, "whole frame");
	Expect(packed[0] == 1 && packed[16] == 5, "whole frame pixels");

	status = KansoOzonePackFrame(frame, 16, 4, 2, 2, 0, 10, 1, packed, 64,
		&present);
	Expect(status == 0 && present.x == 2 && present.width == 2, "clip width");
	Expect(packed[0] == 3 && packed[4] == 4, "clipped pixels");

	status = KansoOzonePackFrame(frame, 16, 4, 2, -1, 0, 1, 1, packed, 64,
		&present);
	Expect(status == -EINVAL, "origin outside");
	status = KansoOzonePackFrame(frame, 16, 4, 2, 1, 1, 2, 1, packed, 4,
		&present);
	Expect(status == -ENOSPC, "packed buffer short");
}

void
TestTranslate()
{
	struct kanso_ozone_event event;
	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_KEY_DOWN;
	event.window = 3;
	event.modifiers = 0x1 | 0x2 | 0x4 | 0x40;
	event.key = 0x0e;
	event.raw_char = 8;
	event.detail = 1;
	event.text_len = 1;
	event.text[0] = '\b';
	struct KansoOzoneUiEvent ui;
	Expect(KansoOzoneTranslate(&event, &ui) == 0, "translate key");
	Expect(ui.shift && ui.command && ui.control && ui.option, "modifiers");
	Expect(ui.key == 0x0e && ui.raw_char == 8 && ui.text_len == 1
		&& ui.text[0] == '\b', "backspace");
	Expect(ui.changed == 0, "key has no button change");

	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_MOUSE_DOWN;
	event.buttons = 0x1;
	event.detail = 0x1;
	event.clicks = 2;
	event.x = 12;
	event.y = 40;
	Expect(KansoOzoneTranslate(&event, &ui) == 0, "translate mouse");
	Expect(ui.changed == 0x1 && ui.buttons == 0x1 && ui.clicks == 2
		&& ui.x == 12 && ui.y == 40, "changed button");

	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_ZOOM;
	event.dx = 1356;
	event.dy = 712;
	event.detail = 1;
	Expect(KansoOzoneTranslate(&event, &ui) == 0, "translate zoom");
	Expect(ui.bounds_width == 1356 && ui.bounds_height == 712, "zoom size");
	int32_t next = KANSO_OZONE_STATE_FULLSCREEN;
	Expect(!KansoOzoneStateFromEvent(KANSO_OZONE_STATE_NORMAL, &event, &next),
		"zoom does not change state");
	Expect(next == KANSO_OZONE_STATE_FULLSCREEN, "zoom leaves the output");

	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_MINIMIZE;
	event.detail = 1;
	Expect(KansoOzoneStateFromEvent(KANSO_OZONE_STATE_NORMAL, &event, &next),
		"minimize is known");
	Expect(next == KANSO_OZONE_STATE_MINIMIZED, "minimized");
	event.detail = 0;
	next = KANSO_OZONE_STATE_MINIMIZED;
	Expect(!KansoOzoneStateFromEvent(KANSO_OZONE_STATE_MINIMIZED, &event, &next),
		"unminimize asks get_state");
	Expect(next == KANSO_OZONE_STATE_MINIMIZED, "unminimize does not guess");

	event.type = 99;
	Expect(KansoOzoneTranslate(&event, &ui) == -EINVAL, "unknown event");
}

struct FakeHost {
	const char* names[8];
	int count;
	int fail_at;
	int32_t shown;
	int32_t presented_x;
	int32_t presented_width;
	uint8_t presented_pixel;
};

int
FakeInitialize(void* ctx, const char* signature, int32_t* event_fd)
{
	FakeHost* host = static_cast<FakeHost*>(ctx);
	host->names[host->count] = "initialize";
	host->count += 1;
	Expect(signature != nullptr && std::strcmp(signature,
		"application/x-vnd.kanso-ozone") == 0, "signature");
	if (host->fail_at == 1)
		return -EIO;
	*event_fd = 4;
	return 0;
}

int
FakeScreen(void* ctx, struct kanso_ozone_screen* screen)
{
	FakeHost* host = static_cast<FakeHost*>(ctx);
	host->names[host->count] = "screen";
	host->count += 1;
	if (host->fail_at == 2)
		return -ENOENT;
	screen->width = 1366;
	screen->height = 768;
	screen->scale = 1;
	return 0;
}

int32_t
FakeCreate(void* ctx, const struct kanso_ozone_window_spec* spec)
{
	FakeHost* host = static_cast<FakeHost*>(ctx);
	host->names[host->count] = "create";
	host->count += 1;
	Expect(spec->width == 640 && spec->height == 400, "window size");
	return 7;
}

int
FakeShow(void* ctx, int32_t window, int32_t visible)
{
	FakeHost* host = static_cast<FakeHost*>(ctx);
	host->names[host->count] = "show";
	host->count += 1;
	host->shown = visible;
	Expect(window == 7 && visible == 1, "show the new window");
	return 0;
}

int
FakePresent(void* ctx, int32_t window, const struct kanso_ozone_present* present)
{
	FakeHost* host = static_cast<FakeHost*>(ctx);
	host->names[host->count] = "present";
	host->count += 1;
	Expect(window == 7, "present window");
	host->presented_x = present->x;
	host->presented_width = present->width;
	host->presented_pixel = present->src[0];
	return 0;
}

void
TestHost()
{
	uint8_t frame[8 * 4];
	std::memset(frame, 0, sizeof(frame));
	Pixel(frame, 16, 1, 0, 9);
	uint8_t packed[64];
	struct kanso_ozone_window_spec spec;
	std::memset(&spec, 0, sizeof(spec));
	spec.kind = KANSO_OZONE_WINDOW_TOPLEVEL;
	spec.width = 640;
	spec.height = 400;
	struct KansoOzoneSoftwareFrame software;
	std::memset(&software, 0, sizeof(software));
	software.pixels = frame;
	software.stride = 16;
	software.width = 4;
	software.height = 2;
	software.damage_x = 1;
	software.damage_y = 0;
	software.damage_width = 1;
	software.damage_height = 1;

	FakeHost fake;
	std::memset(&fake, 0, sizeof(fake));
	struct KansoOzoneHostOps ops;
	std::memset(&ops, 0, sizeof(ops));
	ops.ctx = &fake;
	ops.initialize = FakeInitialize;
	ops.screen = FakeScreen;
	ops.window_create = FakeCreate;
	ops.window_show = FakeShow;
	ops.window_present = FakePresent;

	int32_t window = 0;
	int32_t event_fd = -1;
	int status = KansoOzoneShowSoftwareFrame(&ops,
		"application/x-vnd.kanso-ozone", &spec, &software, packed, 64,
		&window, &event_fd);
	Expect(status == 0 && window == 7 && event_fd == 4, "frame shown");
	Expect(fake.count == 5, "five calls");
	Expect(std::strcmp(fake.names[0], "initialize") == 0
		&& std::strcmp(fake.names[1], "screen") == 0
		&& std::strcmp(fake.names[2], "create") == 0
		&& std::strcmp(fake.names[3], "show") == 0
		&& std::strcmp(fake.names[4], "present") == 0, "call order");
	Expect(fake.presented_x == 1 && fake.presented_width == 1
		&& fake.presented_pixel == 9, "presented damage");

	std::memset(&fake, 0, sizeof(fake));
	fake.fail_at = 2;
	status = KansoOzoneShowSoftwareFrame(&ops, "application/x-vnd.kanso-ozone",
		&spec, &software, packed, 64, &window, &event_fd);
	Expect(status == -ENOENT && fake.count == 2, "screen failure stops");
	Expect(std::strcmp(fake.names[1], "screen") == 0, "stopped at screen");
}

}  // namespace

void
TestDocument()
{
	const char html[] =
		"<html><head><title>YouTube</title>"
		"<script nonce=\"abc\">window.WIZ_global_data={a<b};</script>"
		"<style>body{color:red}</style></head><body>"
		"<a href=\"/\"><svg xmlns=\"http://x\"><path d=\"M1 2\"></path></svg>"
		"Home</a>"
		"<a href=\"/watch?v=1\">Play</a><p>Hello</p></body></html>";
	char text[512];
	char title[64];
	struct KansoOzoneLink links[4];
	int32_t text_len = 0;
	int32_t link_count = 0;
	int32_t scripts = 0;
	int status = KansoOzoneReadHtml(html, static_cast<int32_t>(sizeof(html) - 1),
		text, 512, &text_len, title, 64, links, 4, &link_count, &scripts);
	Expect(status == 0, "read html");
	Expect(std::strcmp(title, "YouTube") == 0, "title");
	Expect(std::strstr(text, "WIZ_global_data") == nullptr, "script omitted");
	Expect(std::strstr(text, "color:red") == nullptr, "style omitted");
	Expect(std::strstr(text, "Hello") != nullptr, "visible text");
	Expect(std::strstr(text, "svg") == nullptr, "svg omitted");
	Expect(std::strstr(text, "M1 2") == nullptr, "path omitted");
	Expect(scripts == 1, "one script");
	Expect(link_count == 2 && std::strcmp(links[0].href, "/") == 0
		&& std::strstr(links[0].label, "Home") != nullptr, "icon link");
	Expect(std::strcmp(links[1].href, "/watch?v=1") == 0
		&& std::strstr(links[1].label, "Play") != nullptr, "link");
}

void
TestClient()
{
	struct KansoOzoneClient client;
	KansoOzoneClientClear(&client);
	Expect(KansoOzoneClientAdd(&client, 1, 640, 400) == 0, "add window");
	struct kanso_ozone_event event;
	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_ZOOM;
	event.window = 1;
	event.x = 0;
	event.y = 0;
	event.dx = 1356;
	event.dy = 712;
	event.detail = 1;
	Expect(KansoOzoneClientApply(&client, &event) == 0, "apply zoom");
	struct KansoOzoneClientWindow* window = KansoOzoneClientFind(&client, 1);
	Expect(window->width == 1356 && window->height == 712
		&& window->state == KANSO_OZONE_STATE_NORMAL, "zoom keeps state");

	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_MINIMIZE;
	event.window = 1;
	event.detail = 1;
	KansoOzoneClientApply(&client, &event);
	Expect(window->state == KANSO_OZONE_STATE_MINIMIZED, "client minimized");

	std::memset(&event, 0, sizeof(event));
	event.type = KANSO_OZONE_EVENT_CLOSE;
	event.window = 1;
	Expect(KansoOzoneClientApply(&client, &event) == 1 && window->alive == 0,
		"client close");
}

int
RunPlatformTests()
{
	TestPack();
	TestTranslate();
	TestHost();
	TestDocument();
	TestClient();
	return gFails;
}
