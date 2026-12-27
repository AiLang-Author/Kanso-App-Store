#include <Alert.h>
#include <Application.h>
#include <Messenger.h>
#include <OS.h>

#include <string>
#include <unistd.h>

#include "Commands.h"
#include "Dialogs.h"
#include "Engine.h"
#include "MainWindow.h"
#include "Paths.h"

// The fatal thread may hold the engine lock. Go() on that thread would
// redraw the session window and take the lock again. A side thread shows
// the alert, and the fatal thread waits without running the window loop.
static int32
crash_alert(void* data)
{
	sem_id done = *(sem_id*)data;
	BAlert* alert = new BAlert("MediaWerks", "The app crashed.", "Exit",
		NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->Go();
	release_sem(done);
	return 0;
}

static void
crash_and_exit(const char* text)
{
	(void)text;
	if (be_app == NULL)
		return;
	sem_id done = create_sem(0, "mediawerks-crash");
	if (done < 0)
		return;
	thread_id thread = spawn_thread(crash_alert, "crash-alert",
		B_NORMAL_PRIORITY, &done);
	if (thread < 0 || resume_thread(thread) != B_OK)
		return;
	while (acquire_sem(done) == B_INTERRUPTED) {
	}
}

// MediaWerks. Named for MetroWerks CodeWarrior. The arrange and console
// are this program. The engine underneath is Ardour, through libardour.

static bool
has_session(const std::string& folder, const std::string& name)
{
	return access((folder + "/" + name + ".ardour").c_str(), R_OK) == 0;
}

static bool
start_session(const std::string& folder, const std::string& name)
{
	ask_about_backup(folder.c_str(), name.c_str());
	return engine_start(folder.c_str(), name.c_str());
}

// Opens Projects/Untitled, or makes it. A folder of that name without a
// session in it is somebody's, so the next number is used.
static void
start_untitled()
{
	for (int n = 1; n < 100; n++) {
		std::string name = "Untitled";
		if (n > 1)
			name += " " + std::to_string(n);
		std::string folder = paths().projects + "/" + name;
		if (access(folder.c_str(), F_OK) == 0 && !has_session(folder, name))
			continue;
		start_session(folder, name);
		return;
	}
}

class MediaWerksApp : public BApplication {
public:
	MediaWerksApp()
		:
		BApplication("application/x-vnd.kanso-mediawerks")
	{
	}

	void ReadyToRun()
	{
		// ScanPlugins runs in the window constructor. VST3 instantiate
		// needs AudioEngine::instance(), so the engine starts first.
		// The last session, or Projects/Untitled when that one is gone.
		std::string folder;
		std::string name;
		if (!paths_last_session(&folder, &name) || !has_session(folder, name)
			|| !start_session(folder, name))
			start_untitled();
		MainWindow* window = new MainWindow();
		fWindow = BMessenger(window);
		window->Show();
		window->PostMessage(kMsgEngine);
	}

	// Deskbar and logout ask the app, not the window. The window asks about
	// unsaved changes, and quits the app when it goes.
	bool QuitRequested()
	{
		if (fWindow.IsValid()) {
			fWindow.SendMessage(B_QUIT_REQUESTED);
			return false;
		}
		engine_shutdown();
		return true;
	}

	void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgWindowGone) {
			fWindow = BMessenger();
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BApplication::MessageReceived(message);
	}

private:
	BMessenger	fWindow;
};

int
main()
{
	engine_prepare();
	engine_set_crash_handler(crash_and_exit);
	MediaWerksApp app;
	app.Run();
	engine_shutdown();
	return 0;
}
