#include "PaintTrace.h"

#include <OS.h>
#include <Rect.h>
#include <View.h>
#include <Window.h>

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <atomic>

namespace {

std::atomic<int32> gWindowThread(-1);

int
trace_fd()
{
	static int fd = open("/tmp/vision-thread.log",
		O_CREAT | O_WRONLY | O_APPEND | O_CLOEXEC, 0666);
	return fd;
}

void
write_line(const char* line)
{
	int fd = trace_fd();
	if (fd < 0 || line == NULL)
		return;
	size_t n = strlen(line);
	if (n > 0)
		write(fd, line, n);
}

struct Slot {
	const char* site;
	int32 width;
	int32 height;
	int32 count;
};

Slot*
slot_for(const char* site)
{
	static Slot slots[24];
	for (int i = 0; i < 24; i++) {
		if (slots[i].site == site)
			return &slots[i];
		if (slots[i].site == NULL) {
			slots[i].site = site;
			slots[i].width = -1;
			slots[i].height = -1;
			return &slots[i];
		}
	}
	return &slots[0];
}

bool
expects_other_thread(const char* site)
{
	return strcmp(site, "ClientWindow::Show") == 0
		|| strcmp(site, "ServerAgent::SocketThread") == 0;
}

}  // namespace

void
VisionPaintNoteWindow(BWindow* window)
{
	static bool banner = false;
	if (!banner) {
		banner = true;
		write_line("# vision thread trace. bad=1 is a UI site off the "
			"window thread or without the window lock. "
			"Show and SocketThread are expected on other threads. "
			"AttachedToWindow can run on the creating thread before "
			"the looper exists.\n");
	}
	if (window != NULL && window->Thread() >= 0)
		gWindowThread.store((int32)window->Thread());
}

void
VisionPaintTrace(BView* view, const char* site, const BRect* update)
{
	if (view == NULL || site == NULL)
		return;

	thread_id self = find_thread(NULL);
	BWindow* window = view->Window();
	thread_id owner = window != NULL ? window->Thread() : -1;
	thread_id locker = window != NULL ? window->LockingThread() : -1;
	bool lockedByMe = window != NULL && window->IsLocked();
	if (owner >= 0)
		gWindowThread.store((int32)owner);

	// Bounds() and Frame() assert unless this thread holds the window lock.
	BRect frame(0, 0, 0, 0);
	BRect bounds(0, 0, 0, 0);
	int32 width = -1;
	int32 height = -1;
	if (lockedByMe) {
		frame = view->Frame();
		bounds = view->Bounds();
		width = (int32)bounds.Width();
		height = (int32)bounds.Height();
	}

	Slot* slot = slot_for(site);
	bool sizeChanged = slot->width != width || slot->height != height;
	slot->width = width;
	slot->height = height;
	slot->count++;

	bool offWindow = owner >= 0 && self != owner;
	bool unlocked = window != NULL && !lockedByMe;
	bool bad = !expects_other_thread(site) && (offWindow || unlocked);
	bool sample = (slot->count % 200) == 0;
	if (!bad && !sizeChanged && slot->count > 3 && !sample)
		return;

	char updateText[64];
	updateText[0] = '-';
	updateText[1] = '\0';
	if (update != NULL) {
		snprintf(updateText, sizeof(updateText), "%.0f,%.0f,%.0f,%.0f",
			update->left, update->top, update->right, update->bottom);
	}

	const char* name = view->Name() != NULL ? view->Name() : "";
	char line[640];
	snprintf(line, sizeof(line),
		"vision site=%s view=%s self=%d window=%d locker=%d locked=%d "
		"bad=%d frame=%.0f,%.0f,%.0f,%.0f bounds=%dx%d update=%s count=%d\n",
		site, name, (int)self, (int)owner, (int)locker, lockedByMe ? 1 : 0,
		bad ? 1 : 0, frame.left, frame.top, frame.right, frame.bottom,
		(int)width, (int)height, updateText, (int)slot->count);
	write_line(line);
}

void
VisionPaintTraceOffWindow(const char* site)
{
	if (site == NULL)
		return;
	thread_id self = find_thread(NULL);
	thread_id owner = gWindowThread.load();
	char line[320];
	snprintf(line, sizeof(line),
		"vision site=%s view=- self=%d window=%d locker=- locked=0 "
		"bad=0 frame=- bounds=- update=- count=1 note=other-thread\n",
		site, (int)self, (int)owner);
	write_line(line);
}
