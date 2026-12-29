/*
 * First Night: the window for the music video.
 *
 * note.x draws the picture into a shared folder. This program shows the
 * finished frames and plays the song. The song is the clock: note.x reads
 * song_ms.txt and draws the frame that belongs to it.
 *
 * --ask offers the video once per user, then plays it or leaves.
 *
 * Copyright © 2026 Sean Collins, 2 Paws Machine and Engineering. SCSL v1.0.
 */

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <MessageRunner.h>
#include <Path.h>
#include <SoundPlayer.h>
#include <View.h>
#include <Window.h>

#include <atomic>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static const char* kSignature = "application/x-vnd.Kanso-FirstNight";
static const char* kPlayer = "/usr/share/kanso/FirstNight/note.x";

static const int32 kWidth = 960;
static const int32 kHeight = 540;
static const bigtime_t kPictureEnd = 400000000LL;
	// The picture runs a few seconds past the end of the song.
static const bigtime_t kAudioPatience = 2000000LL;

enum { kMsgTick = 'tick' };


// #pragma mark - Song


class Song {
public:
								Song();
								~Song();

			void				Start(const char* path);
			bool				Stop();
			bool				Started() const { return fStarted; }
			bigtime_t			Clock();

private:
	// fState: the sound is being opened, it plays, or the picture runs on
	// system time.
	enum { kOpening, kPlaying, kSilent };

	static	void*				_OpenThread(void* cookie);
			void				_Open();
			status_t			_Prepare();
			void				_GoSilent(const char* why);
	static	void				_Play(void* cookie, void* buffer, size_t size,
									const media_raw_audio_format& format);
			void				_Fill(uint8* out, size_t size);

			char				fPath[700];
			pthread_t			fOpener;
			std::atomic<int32>	fState;
			std::atomic<bool>	fOpened;

			BMediaFile*			fFile;
			BMediaTrack*		fTrack;
			BSoundPlayer*		fPlayer;
			media_format		fFormat;
			uint8*				fBuffer;
			size_t				fFrameSize;
			size_t				fHave;
			size_t				fUsed;
			bool				fDone;
			std::atomic<int64>	fLatency;
			bool				fStarted;
			bigtime_t			fStartedAt;
			bigtime_t			fLast;

	// Written by the sound thread, read by the window. fSeq is odd while
	// the other two change.
			std::atomic<uint32>	fSeq;
			std::atomic<int64>	fSent;
			std::atomic<int64>	fSentAt;
			std::atomic<int64>	fChunk;
};


Song::Song()
	:
	fState(kOpening),
	fOpened(false),
	fFile(NULL),
	fTrack(NULL),
	fPlayer(NULL),
	fBuffer(NULL),
	fFrameSize(0),
	fHave(0),
	fUsed(0),
	fDone(false),
	fLatency(0),
	fStarted(false),
	fStartedAt(0),
	fLast(0),
	fSeq(0),
	fSent(0),
	fSentAt(0),
	fChunk(0)
{
	fPath[0] = '\0';
}


Song::~Song()
{
	Stop();
}


/*!	Always starts the clock. The sound is opened on its own thread, so a
	sound card that never answers does not hold the window. Until the song
	plays, and without a working sound card, the picture runs on system
	time.
*/
void
Song::Start(const char* path)
{
	if (fStarted)
		return;
	fStarted = true;
	fStartedAt = system_time();
	strlcpy(fPath, path, sizeof(fPath));
	if (pthread_create(&fOpener, NULL, _OpenThread, this) != 0) {
		fOpened = true;
		_GoSilent("the sound thread did not start");
	}
}


void*
Song::_OpenThread(void* cookie)
{
	prctl(PR_SET_NAME, "first night sound");
	((Song*)cookie)->_Open();
	return NULL;
}


/*!	Runs on the sound thread. The player starts only while the window
	still waits for the sound.
*/
void
Song::_Open()
{
	status_t status = _Prepare();
	if (status != B_OK) {
		_GoSilent(strerror(status));
		fOpened = true;
		return;
	}
	int32 opening = kOpening;
	if (!fState.compare_exchange_strong(opening, kPlaying)) {
		fOpened = true;
		return;
	}
	fPlayer->SetHasData(true);
	status = fPlayer->Start();
	if (status != B_OK)
		_GoSilent(strerror(status));
	else {
		bigtime_t latency = fPlayer->Latency();
		if (latency < 0 || latency > 1000000)
			latency = 0;
		fLatency = latency;
	}
	fOpened = true;
}


/*!	Opens the song and makes the player, without starting it. */
status_t
Song::_Prepare()
{
	entry_ref ref;
	status_t status = get_ref_for_path(fPath, &ref);
	if (status != B_OK)
		return status;
	fFile = new BMediaFile(&ref);
	status = fFile->InitCheck();
	if (status != B_OK)
		return status;

	for (int32 i = 0; i < fFile->CountTracks() && fTrack == NULL; i++) {
		BMediaTrack* track = fFile->TrackAt(i);
		if (track == NULL)
			continue;
		memset(&fFormat, 0, sizeof(fFormat));
		fFormat.type = B_MEDIA_RAW_AUDIO;
		fFormat.u.raw_audio = media_multi_audio_format::wildcard;
		if (track->InitCheck() == B_OK
			&& track->DecodedFormat(&fFormat) == B_OK
			&& fFormat.type == B_MEDIA_RAW_AUDIO) {
			fTrack = track;
		} else
			fFile->ReleaseTrack(track);
	}
	if (fTrack == NULL)
		return B_MEDIA_NO_HANDLER;

	const media_raw_audio_format& raw = fFormat.u.raw_audio;
	fFrameSize = (raw.format & media_raw_audio_format::B_AUDIO_SIZE_MASK)
		* raw.channel_count;
	if (fFrameSize == 0 || raw.buffer_size < fFrameSize || raw.frame_rate < 1)
		return B_BAD_DATA;
	fBuffer = new uint8[raw.buffer_size];

	fPlayer = new BSoundPlayer(&raw, "First Night", _Play, NULL, this);
	return fPlayer->InitCheck();
}


/*!	The picture runs on system time from now on. Said once. */
void
Song::_GoSilent(const char* why)
{
	int32 state = fState.load();
	while (state != kSilent) {
		if (fState.compare_exchange_weak(state, kSilent)) {
			fprintf(stderr, "FirstNight: no sound, the picture runs on "
				"system time: %s\n", why);
			return;
		}
	}
}


/*!	False while the sound thread is still stuck in the sound card: then
	nothing is freed, because that thread still uses it. The program is
	about to exit, which frees it.
*/
bool
Song::Stop()
{
	if (!fStarted)
		return true;
	if (!fOpened.load())
		return false;
	pthread_join(fOpener, NULL);
	fStarted = false;
	// The player goes first: its thread reads the track.
	if (fPlayer != NULL) {
		fPlayer->Stop();
		delete fPlayer;
		fPlayer = NULL;
	}
	if (fTrack != NULL) {
		fFile->ReleaseTrack(fTrack);
		fTrack = NULL;
	}
	delete fFile;
	fFile = NULL;
	delete[] fBuffer;
	fBuffer = NULL;
	return true;
}


/*!	Song time heard now. It never runs backwards. */
bigtime_t
Song::Clock()
{
	if (!fStarted)
		return 0;
	bigtime_t now = system_time();
	bigtime_t clock;
	if (now - fStartedAt > kAudioPatience) {
		int32 state = fState.load();
		if (state == kOpening)
			_GoSilent("the sound card did not open");
		else if (state == kPlaying && fSeq.load() == 0)
			_GoSilent("the sound card does not run");
	}
	if (fState.load() != kPlaying)
		clock = now - fStartedAt;
	else {
		uint32 seq;
		int64 sent, at, chunk;
		do {
			seq = fSeq.load();
			sent = fSent.load();
			at = fSentAt.load();
			chunk = fChunk.load();
		} while ((seq & 1) != 0 || seq != fSeq.load());
		// No buffer yet: the picture holds where system time left it.
		if (seq == 0)
			return fLast;
		float rate = fFormat.u.raw_audio.frame_rate;
		// Between two buffers the clock follows system time. A sound card
		// that stalls holds the picture.
		bigtime_t since = now - at;
		bigtime_t most = (bigtime_t)(chunk * 2000000.0 / rate);
		if (since > most)
			since = most;
		clock = (bigtime_t)(sent * 1000000.0 / rate) + since - fLatency;
	}
	if (clock > fLast)
		fLast = clock;
	return fLast;
}


void
Song::_Play(void* cookie, void* buffer, size_t size,
	const media_raw_audio_format&)
{
	((Song*)cookie)->_Fill((uint8*)buffer, size);
}


void
Song::_Fill(uint8* out, size_t size)
{
	int64 frames = size / fFrameSize;
	int64 before = fSent.load() + fChunk.load();

	fSeq++;
	fSent = before;
	fSentAt = system_time();
	fChunk = frames;
	fSeq++;

	while (size > 0) {
		if (fUsed == fHave && !fDone) {
			// In: the room in fBuffer, in frames. Out: the frames decoded.
			int64 count = fFormat.u.raw_audio.buffer_size / fFrameSize;
			media_header header;
			status_t status = fTrack->ReadFrames(fBuffer, &count, &header);
			if (status != B_OK || count <= 0) {
				if (status != B_LAST_BUFFER_ERROR) {
					fprintf(stderr, "FirstNight: the song stopped: %s\n",
						strerror(status));
				}
				fDone = true;
			} else {
				fHave = count * fFrameSize;
				fUsed = 0;
			}
		}
		if (fDone) {
			// Silence after the last note. The picture still needs a clock.
			int value = fFormat.u.raw_audio.format
				== media_raw_audio_format::B_AUDIO_UCHAR ? 0x80 : 0;
			memset(out, value, size);
			break;
		}
		size_t part = fHave - fUsed;
		if (part > size)
			part = size;
		memcpy(out, fBuffer + fUsed, part);
		fUsed += part;
		out += part;
		size -= part;
	}
}


// #pragma mark - Player


/*!	note.x and the folder it shares with this program. */
class Player {
public:
								Player();
								~Player();

			status_t			Start();
			void				Stop();
			bool				Running();
			bool				SongPath(char* path, size_t size);
			void				SetClock(bigtime_t clock);
			int32				Generation(int32* _slot);
			bool				ReadSize(int32* _width, int32* _height,
									int32* _pitch);
			bool				ReadFrame(int32 slot, BBitmap* bitmap,
									int32 pitch);

private:
			int					_Open(const char* name, int flags);
			ssize_t				_ReadText(const char* name, char* text,
									size_t size);
			void				_WriteText(const char* name, const char* text);

			char				fFolder[64];
			int					fDir;
			pid_t				fChild;
};


Player::Player()
	:
	fDir(-1),
	fChild(-1)
{
	snprintf(fFolder, sizeof(fFolder), "/dev/shm/first_night-%u",
		(unsigned)getuid());
}


Player::~Player()
{
	Stop();
	if (fDir >= 0)
		close(fDir);
}


/*!	Call from the main thread: the player is told to leave when the thread
	that started it ends.
*/
status_t
Player::Start()
{
	// /dev/shm is open to everybody. Only a real folder of this user will do.
	if (mkdir(fFolder, 0700) != 0 && errno != EEXIST)
		return errno;
	fDir = open(fFolder, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fDir < 0)
		return errno;
	struct stat st;
	if (fstat(fDir, &st) != 0 || st.st_uid != getuid())
		return B_NOT_ALLOWED;
	fchmod(fDir, 0700);

	// Nothing of an earlier play may be taken for this one.
	static const char* const kOld[] = {"gen.txt", "meta.bin", "frame0.raw",
		"frame1.raw", "music.txt", "cmd.txt"};
	for (const char* name : kOld)
		unlinkat(fDir, name, 0);
	_WriteText("cmd.txt", "");
	_WriteText("music.txt", "");
	_WriteText("song_ms.txt", "0\n");
	char size[32];
	snprintf(size, sizeof(size), "%d %d\n", (int)kWidth, (int)kHeight);
	_WriteText("size.txt", size);

	pid_t parent = getpid();
	fChild = fork();
	if (fChild < 0)
		return errno;
	if (fChild == 0) {
		setpgid(0, 0);
		prctl(PR_SET_PDEATHSIG, SIGKILL);
		if (getppid() != parent)
			_exit(1);
		for (int fd = 3; fd < 1024; fd++)
			close(fd);
		execl(kPlayer, kPlayer, "window", fFolder, (char*)NULL);
		_exit(127);
	}
	setpgid(fChild, fChild);
	return B_OK;
}


void
Player::Stop()
{
	if (fChild <= 0)
		return;
	_WriteText("cmd.txt", "quit\n");
	for (int i = 0; i < 40; i++) {
		if (!Running())
			break;
		snooze(50000);
	}
	if (fChild > 0) {
		kill(-fChild, SIGKILL);
		waitpid(fChild, NULL, 0);
		fChild = -1;
	}
	// Two frames are 4 MB of memory.
	unlinkat(fDir, "frame0.raw", 0);
	unlinkat(fDir, "frame1.raw", 0);
}


bool
Player::Running()
{
	if (fChild <= 0)
		return false;
	pid_t done = waitpid(fChild, NULL, WNOHANG);
	if (done == 0 || (done < 0 && errno == EINTR))
		return true;
	fChild = -1;
	return false;
}


/*!	True once the player has asked for the song: "once:<path>". */
bool
Player::SongPath(char* path, size_t size)
{
	char text[700];
	if (_ReadText("music.txt", text, sizeof(text)) <= 0)
		return false;
	// A line without its end is still being written.
	char* end = strchr(text, '\n');
	if (end == NULL || strncmp(text, "once:", 5) != 0)
		return false;
	*end = '\0';
	return strlcpy(path, text + 5, size) < size;
}


void
Player::SetClock(bigtime_t clock)
{
	char text[32];
	snprintf(text, sizeof(text), "%lld\n", (long long)(clock / 1000));
	_WriteText("song_ms.txt", text);
}


int32
Player::Generation(int32* _slot)
{
	char text[64];
	int generation, slot = 0;
	if (_ReadText("gen.txt", text, sizeof(text)) <= 0
		|| sscanf(text, "%d %d", &generation, &slot) < 1 || generation < 0)
		return -1;
	*_slot = slot == 1 ? 1 : 0;
	return generation;
}


bool
Player::ReadSize(int32* _width, int32* _height, int32* _pitch)
{
	int32 meta[3];
	int fd = _Open("meta.bin", O_RDONLY);
	if (fd < 0)
		return false;
	ssize_t got = read(fd, meta, sizeof(meta));
	close(fd);
	if (got != (ssize_t)sizeof(meta) || meta[0] < 16 || meta[1] < 16
		|| meta[0] > 4096 || meta[1] > 4096 || meta[2] < meta[0] * 4
		|| meta[2] > 65536)
		return false;
	*_width = meta[0];
	*_height = meta[1];
	*_pitch = meta[2];
	return true;
}


bool
Player::ReadFrame(int32 slot, BBitmap* bitmap, int32 pitch)
{
	int fd = _Open(slot == 1 ? "frame1.raw" : "frame0.raw", O_RDONLY);
	if (fd < 0)
		return false;
	uint8* bits = (uint8*)bitmap->Bits();
	int32 stride = bitmap->BytesPerRow();
	int32 rows = bitmap->Bounds().IntegerHeight() + 1;
	size_t line = (bitmap->Bounds().IntegerWidth() + 1) * 4;
	bool ok = true;
	if (stride == pitch) {
		size_t size = (size_t)pitch * rows;
		ok = pread(fd, bits, size, 0) == (ssize_t)size;
	} else {
		for (int32 y = 0; y < rows && ok; y++) {
			ok = pread(fd, bits + (size_t)y * stride, line, (off_t)y * pitch)
				== (ssize_t)line;
		}
	}
	close(fd);
	return ok;
}


int
Player::_Open(const char* name, int flags)
{
	return openat(fDir, name, flags | O_NOFOLLOW | O_CLOEXEC, 0600);
}


ssize_t
Player::_ReadText(const char* name, char* text, size_t size)
{
	int fd = _Open(name, O_RDONLY);
	if (fd < 0)
		return -1;
	ssize_t got = read(fd, text, size - 1);
	close(fd);
	text[got > 0 ? got : 0] = '\0';
	return got;
}


/*!	The player never sees half a line: the file is renamed into place. */
void
Player::_WriteText(const char* name, const char* text)
{
	int fd = _Open("window.tmp", O_WRONLY | O_CREAT | O_TRUNC);
	if (fd < 0)
		return;
	size_t size = strlen(text);
	bool ok = write(fd, text, size) == (ssize_t)size;
	close(fd);
	if (ok)
		renameat(fDir, "window.tmp", fDir, name);
}


// #pragma mark - Window


class PictureView : public BView {
public:
	PictureView(BRect frame)
		:
		BView(frame, "picture", B_FOLLOW_ALL_SIDES,
			B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS),
		fBitmap(NULL)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetHighColor(0, 0, 0);
	}

	void SetBitmap(BBitmap* bitmap)
	{
		fBitmap = bitmap;
		Invalidate(fBitmap != NULL ? _Picture() : Bounds());
	}

	void Draw(BRect update) override
	{
		if (fBitmap == NULL) {
			FillRect(update);
			return;
		}
		BRect bounds = Bounds();
		BRect to = _Picture();
		// Black beside or above a picture that has another shape.
		if (to.left > bounds.left)
			FillRect(BRect(bounds.left, bounds.top, to.left - 1, bounds.bottom));
		if (to.right < bounds.right)
			FillRect(BRect(to.right + 1, bounds.top, bounds.right, bounds.bottom));
		if (to.top > bounds.top)
			FillRect(BRect(bounds.left, bounds.top, bounds.right, to.top - 1));
		if (to.bottom < bounds.bottom)
			FillRect(BRect(bounds.left, to.bottom + 1, bounds.right, bounds.bottom));
		DrawBitmap(fBitmap, fBitmap->Bounds(), to);
	}

private:
	BRect _Picture() const
	{
		BRect bounds = Bounds();
		float width = fBitmap->Bounds().Width() + 1;
		float height = fBitmap->Bounds().Height() + 1;
		float scale = min_c((bounds.Width() + 1) / width,
			(bounds.Height() + 1) / height);
		float w = floorf(width * scale);
		float h = floorf(height * scale);
		float x = floorf((bounds.Width() + 1 - w) / 2);
		float y = floorf((bounds.Height() + 1 - h) / 2);
		return BRect(x, y, x + w - 1, y + h - 1);
	}

			BBitmap*			fBitmap;
};


class PictureWindow : public BWindow {
public:
								PictureWindow(Player* player);
	virtual						~PictureWindow();

	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Tick();
			void				_ShowFrame();

			Player*				fPlayer;
			Song*				fSong;
			PictureView*		fView;
			BBitmap*			fBitmaps[2];
			int32				fNext;
			int32				fGeneration;
			BMessageRunner*		fRunner;
};


PictureWindow::PictureWindow(Player* player)
	:
	BWindow(BRect(0, 0, kWidth - 1, kHeight - 1), "First Night",
		B_TITLED_WINDOW, B_QUIT_ON_WINDOW_CLOSE | B_ASYNCHRONOUS_CONTROLS),
	fPlayer(player),
	fSong(new Song),
	fNext(0),
	fGeneration(-1)
{
	fBitmaps[0] = fBitmaps[1] = NULL;
	fView = new PictureView(Bounds());
	AddChild(fView);
	SetSizeLimits(319, 32767, 179, 32767);
	CenterOnScreen();
	fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick),
		16000);
}


PictureWindow::~PictureWindow()
{
	delete fRunner;
	// A sound thread stuck in the sound card keeps the song.
	if (fSong->Stop())
		delete fSong;
	fView->SetBitmap(NULL);
	delete fBitmaps[0];
	delete fBitmaps[1];
}


void
PictureWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	if (message->what == B_KEY_DOWN) {
		int8 key = 0;
		if (message->FindInt8("byte", &key) == B_OK
			&& (key == B_ESCAPE || key == 'q' || key == 'Q')) {
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
	}
	BWindow::DispatchMessage(message, handler);
}


void
PictureWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgTick)
		_Tick();
	else
		BWindow::MessageReceived(message);
}


void
PictureWindow::_Tick()
{
	if (!fPlayer->Running()) {
		fprintf(stderr, "FirstNight: the picture stopped\n");
		PostMessage(B_QUIT_REQUESTED);
		return;
	}
	if (!fSong->Started()) {
		char path[700];
		if (fPlayer->SongPath(path, sizeof(path)))
			fSong->Start(path);
	}
	if (fSong->Started()) {
		bigtime_t clock = fSong->Clock();
		fPlayer->SetClock(clock);
		if (clock >= kPictureEnd + 500000) {
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
	}
	_ShowFrame();
}


void
PictureWindow::_ShowFrame()
{
	int32 slot, width, height, pitch;
	int32 generation = fPlayer->Generation(&slot);
	if (generation < 0 || generation == fGeneration
		|| !fPlayer->ReadSize(&width, &height, &pitch))
		return;

	// app_server may still draw the last bitmap, so the other one is filled.
	BBitmap*& bitmap = fBitmaps[fNext];
	BRect bounds(0, 0, width - 1, height - 1);
	if (bitmap == NULL || bitmap->Bounds() != bounds) {
		delete bitmap;
		bitmap = new BBitmap(bounds, B_RGB32);
		if (bitmap->InitCheck() != B_OK) {
			delete bitmap;
			bitmap = NULL;
			return;
		}
	}
	if (!fPlayer->ReadFrame(slot, bitmap, pitch))
		return;
	fGeneration = generation;
	fView->SetBitmap(bitmap);
	fNext = 1 - fNext;
}


// #pragma mark - Application


/*!	The offer is made once per user. The mark is written before the
	question, so a crash or a restart does not ask again. Without a mark
	there is no question either.
*/
static bool
first_offer()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path, true) != B_OK
		|| path.Append("assistant") != B_OK)
		return false;
	if (mkdir(path.Path(), 0700) != 0 && errno != EEXIST)
		return false;
	if (path.Append("first_night.offered") != B_OK)
		return false;
	int fd = open(path.Path(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
	if (fd < 0)
		return false;
	close(fd);
	return true;
}


class FirstNightApp : public BApplication {
public:
	FirstNightApp(bool ask)
		:
		BApplication(kSignature),
		fAsk(ask)
	{
	}

	void ReadyToRun() override
	{
		if (fAsk) {
			BAlert* alert = new BAlert("First Night",
				"Watch First Night, a music video?\n\n"
				"This is a live test of Kanso's animation engine. Nothing is "
				"recorded: every frame is drawn from vector art while the "
				"song plays, the way a game draws its scenes.",
				"No", "Yes", NULL, B_WIDTH_AS_USUAL, B_IDEA_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() != 1) {
				PostMessage(B_QUIT_REQUESTED);
				return;
			}
		}
		status_t status = access(kPlayer, X_OK) == 0
			? fPlayer.Start() : B_ENTRY_NOT_FOUND;
		if (status != B_OK) {
			fprintf(stderr, "FirstNight: cannot start %s: %s\n", kPlayer,
				strerror(status));
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		(new PictureWindow(&fPlayer))->Show();
	}

private:
			Player				fPlayer;
			bool				fAsk;
};


int
main(int argc, char** argv)
{
	bool ask = false;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--ask") == 0)
			ask = true;
	}
	if (ask && !first_offer())
		return 0;
	FirstNightApp app(ask);
	app.Run();
	return 0;
}
