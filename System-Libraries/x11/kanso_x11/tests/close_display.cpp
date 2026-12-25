/* Open the display twice. Close it from a second thread while the first
 * still has a window. Both closes have to return. The host display is a
 * stand-in: this test is about the open count, not the Xorg layout. */
#include <X11/Xlib.h>

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <pthread.h>
#include <unistd.h>

extern "C" Display* kanso_host_display(int fd, int width, int height)
{
	(void)fd;
	(void)width;
	(void)height;
	static int token;
	return reinterpret_cast<Display*>(&token);
}

static int gSecond = -1;

static void* second_close(void* arg)
{
	Display* display = static_cast<Display*>(arg);
	Display* again = XOpenDisplay(NULL);
	if (again == NULL) {
		gSecond = 2;
		return NULL;
	}
	gSecond = XCloseDisplay(again);
	(void)display;
	return NULL;
}

int main()
{
	alarm(20);
	Display* display = XOpenDisplay(NULL);
	if (display == NULL) {
		std::fprintf(stderr, "kanso_x11: first open failed\n");
		return 1;
	}
	Window window = XCreateSimpleWindow(
		display, RootWindow(display, 0), 10, 10, 80, 40, 0, 0, 0);
	if (window == 0) {
		std::fprintf(stderr, "kanso_x11: window failed\n");
		return 1;
	}
	pthread_t thread;
	if (pthread_create(&thread, NULL, second_close, display) != 0) {
		std::fprintf(stderr, "kanso_x11: thread failed\n");
		return 1;
	}
	struct timespec limit;
	clock_gettime(CLOCK_REALTIME, &limit);
	limit.tv_sec += 10;
	if (pthread_timedjoin_np(thread, NULL, &limit) != 0) {
		std::fprintf(stderr, "kanso_x11: second close did not return\n");
		return 1;
	}
	if (gSecond != 0) {
		std::fprintf(stderr, "kanso_x11: second close returned %d\n", gSecond);
		return 1;
	}
	if (XCloseDisplay(display) != 0) {
		std::fprintf(stderr, "kanso_x11: first close failed\n");
		return 1;
	}
	std::printf("ok\n");
	return 0;
}
