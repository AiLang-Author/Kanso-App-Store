#include "client.h"
#include "document.h"
#include "kanso_ozone.h"
#include "ui_translate.h"

#include <Bitmap.h>
#include <View.h>

#include <curl/curl.h>

#include <poll.h>

#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

const int32_t kWidth = 960;
const int32_t kHeight = 640;
const float kBar = 36;
const char kSignature[] = "application/x-vnd.kanso-ozone-browser";

struct Job {
	int generation;
	std::string url;
};

std::mutex gMu;
std::condition_variable gCv;
std::string gRequest;
int gRequestGen = 0;
bool gRequestPending = false;
bool gQuitFetch = false;
std::string gPage;
std::vector<KansoOzoneLink> gLinks;
std::vector<KansoOzoneLink> gPendingLinks;
int gPageGen = -1;
bool gPageReady = false;
std::string gPageError;

size_t
WriteBody(char* data, size_t size, size_t count, void* user)
{
	std::string* body = static_cast<std::string*>(user);
	size_t bytes = size * count;
	if (body->size() + bytes > 1000000)
		return 0;
	body->append(data, bytes);
	return bytes;
}

std::string
Fetch(const std::string& url, std::string* error)
{
	CURL* curl = curl_easy_init();
	if (curl == nullptr) {
		*error = "curl did not start";
		return std::string();
	}
	std::string body;
	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteBody);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
	curl_easy_setopt(curl, CURLOPT_USERAGENT, "kanso-ozone-browser");
	CURLcode code = curl_easy_perform(curl);
	long status = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
	curl_easy_cleanup(curl);
	if (code != CURLE_OK) {
		*error = curl_easy_strerror(code);
		return std::string();
	}
	if (status >= 400) {
		*error = "HTTP " + std::to_string(status);
		return std::string();
	}
	if (body.find('<') == std::string::npos)
		return body;
	std::vector<char> text(262144);
	char title[256];
	struct KansoOzoneLink links[32];
	int32_t text_len = 0;
	int32_t link_count = 0;
	int32_t scripts = 0;
	title[0] = '\0';
	if (KansoOzoneReadHtml(body.data(), static_cast<int32_t>(body.size()),
		text.data(), static_cast<int32_t>(text.size()), &text_len, title, 256,
		links, 32, &link_count, &scripts) != 0)
		return body;
	std::string page;
	if (title[0] != '\0') {
		page = title;
		page.push_back('\n');
	}
	page.append(text.data(), static_cast<size_t>(text_len));
	bool blank = true;
	for (char c : page) {
		if (c != ' ' && c != '\n' && c != '\t') {
			blank = false;
			break;
		}
	}
	if (blank && scripts > 0)
		page += "This page needs a script engine.\n";
	gPendingLinks.assign(links, links + link_count);
	return page;
}

void
FetchLoop()
{
	for (;;) {
		Job job;
		{
			std::unique_lock<std::mutex> lock(gMu);
			gCv.wait(lock, [] { return gQuitFetch || gRequestPending; });
			if (gQuitFetch)
				return;
			job.generation = gRequestGen;
			job.url = gRequest;
			gRequestPending = false;
		}
		std::string error;
		std::string text = Fetch(job.url, &error);
		std::lock_guard<std::mutex> lock(gMu);
		if (job.generation != gRequestGen)
			continue;
		gPage = std::move(text);
		gLinks.swap(gPendingLinks);
		gPageError = std::move(error);
		gPageGen = job.generation;
		gPageReady = true;
		if (!error.empty())
			gLinks.clear();
	}
}

void
Request(const std::string& url)
{
	std::lock_guard<std::mutex> lock(gMu);
	gRequestGen += 1;
	gRequest = url;
	gRequestPending = true;
	gPageReady = false;
	gCv.notify_one();
}

bool
TakePage(std::string* text, std::string* error, std::vector<KansoOzoneLink>* links)
{
	std::lock_guard<std::mutex> lock(gMu);
	if (!gPageReady)
		return false;
	gPageReady = false;
	*text = gPage;
	*error = gPageError;
	*links = gLinks;
	return true;
}

class Page {
public:
	int32_t width;
	int32_t height;
	std::string address;
	std::string body;
	std::string status;
	std::vector<KansoOzoneLink> links;
	std::vector<float> link_top;
	std::vector<float> link_bottom;
	int scroll;
	bool address_focus;
	BBitmap* bitmap;
	BView* view;

	Page()
		:
		width(kWidth),
		height(kHeight),
		address("https://example.com"),
		scroll(0),
		address_focus(true),
		bitmap(nullptr),
		view(nullptr)
	{
	}

	~Page()
	{
		delete bitmap;
	}

	bool Resize(int32_t new_width, int32_t new_height)
	{
		if (new_width < 64)
			new_width = 64;
		if (new_height < 64)
			new_height = 64;
		if (bitmap != nullptr && new_width == width && new_height == height)
			return true;
		delete bitmap;
		bitmap = nullptr;
		view = nullptr;
		width = new_width;
		height = new_height;
		bitmap = new BBitmap(BRect(0, 0, width - 1, height - 1), B_RGBA32,
			true);
		if (bitmap->InitCheck() != B_OK)
			return false;
		view = new BView(bitmap->Bounds(), "page", B_FOLLOW_ALL, B_WILL_DRAW);
		bitmap->AddChild(view);
		return true;
	}

	void Paint()
	{
		if (bitmap == nullptr || !bitmap->Lock())
			return;
		view->SetHighColor(32, 48, 84);
		view->FillRect(BRect(0, 0, width - 1, kBar - 1));
		view->SetHighColor(255, 255, 255);
		view->SetLowColor(32, 48, 84);
		std::string bar = address;
		if (address_focus)
			bar.push_back('_');
		view->DrawString(bar.c_str(), BPoint(12, 24));
		view->SetHighColor(248, 248, 246);
		view->FillRect(BRect(0, kBar, width - 1, height - 1));
		view->SetHighColor(24, 24, 28);
		view->SetLowColor(248, 248, 246);
		link_top.clear();
		link_bottom.clear();
		float y = kBar + 28 - scroll;
		float limit = static_cast<float>(width) - 16;
		std::string line;
		std::string source = status.empty() ? body : status;
		source.push_back('\n');
		for (size_t i = 0; i < source.size(); ++i) {
			char c = source[i];
			if (c != '\n') {
				line.push_back(c);
				continue;
			}
			DrawWrapped(line, &y, limit);
			line.clear();
		}
		size_t link = 0;
		while (link < links.size()) {
			std::string row = links[link].label;
			row.append("  ");
			row.append(links[link].href);
			link_top.push_back(y);
			view->SetHighColor(20, 60, 140);
			DrawWrapped(row, &y, limit);
			link_bottom.push_back(y);
			link += 1;
		}
		view->Sync();
		bitmap->Unlock();
	}

	void DrawWrapped(const std::string& line, float* y, float limit)
	{
		if (*y > height)
			return;
		if (line.empty()) {
			*y += 8;
			return;
		}
		size_t start = 0;
		while (start < line.size() && *y <= height) {
			size_t count = line.size() - start;
			while (count > 0
				&& view->StringWidth(line.c_str() + start, static_cast<int32>(count))
					> limit)
				count -= 1;
			if (count == 0)
				count = 1;
			if (*y >= kBar)
				view->DrawString(line.c_str() + start, static_cast<int32>(count),
					BPoint(12, *y));
			*y += 18;
			start += count;
		}
	}

	int Present(int32_t window)
	{
		if (bitmap == nullptr || !bitmap->Lock())
			return -EIO;
		struct kanso_ozone_present present;
		present.x = 0;
		present.y = 0;
		present.width = width;
		present.height = height;
		present.src = static_cast<uint8_t*>(bitmap->Bits());
		present.src_stride = bitmap->BytesPerRow();
		int status = kanso_ozone_window_present(window, &present);
		bitmap->Unlock();
		return status;
	}

	std::string HitLink(float y) const
	{
		size_t i = 0;
		while (i < link_top.size() && i < links.size()) {
			if (y >= link_top[i] && y < link_bottom[i])
				return links[i].href;
			i += 1;
		}
		return std::string();
	}
};

std::string
Normalize(const std::string& address)
{
	if (address.compare(0, 7, "http://") == 0
		|| address.compare(0, 8, "https://") == 0)
		return address;
	return "https://" + address;
}

std::string
Resolve(const std::string& page, const std::string& href)
{
	if (href.compare(0, 7, "http://") == 0
		|| href.compare(0, 8, "https://") == 0)
		return href;
	if (href.compare(0, 2, "//") == 0)
		return "https:" + href;
	size_t scheme = page.find("://");
	if (scheme == std::string::npos)
		return href;
	size_t slash = page.find('/', scheme + 3);
	std::string root = slash == std::string::npos ? page : page.substr(0, slash);
	if (!href.empty() && href[0] == '/')
		return root + href;
	size_t dir = page.rfind('/');
	if (dir == std::string::npos || dir < scheme + 3)
		return root + "/" + href;
	return page.substr(0, dir + 1) + href;
}

}  // namespace

int
main(int argc, char** argv)
{
	curl_global_init(CURL_GLOBAL_DEFAULT);
	std::thread fetch(FetchLoop);

	int32_t event_fd = -1;
	int status = kanso_ozone_initialize(kSignature, &event_fd);
	if (status != 0) {
		std::fprintf(stderr, "initialize %d\n", status);
		{
			std::lock_guard<std::mutex> lock(gMu);
			gQuitFetch = true;
			gCv.notify_one();
		}
		fetch.join();
		return 1;
	}

	struct kanso_ozone_screen screen;
	std::memset(&screen, 0, sizeof(screen));
	kanso_ozone_screen(&screen);

	struct kanso_ozone_window_spec spec;
	std::memset(&spec, 0, sizeof(spec));
	spec.kind = KANSO_OZONE_WINDOW_TOPLEVEL;
	spec.x = screen.work_x + 80;
	spec.y = screen.work_y + 48;
	spec.width = kWidth;
	spec.height = kHeight;
	spec.title = "Kanso Ozone";
	int32_t window = kanso_ozone_window_create(&spec);
	if (window <= 0) {
		std::fprintf(stderr, "create %d\n", window);
		kanso_ozone_shutdown();
		{
			std::lock_guard<std::mutex> lock(gMu);
			gQuitFetch = true;
			gCv.notify_one();
		}
		fetch.join();
		return 1;
	}
	status = kanso_ozone_window_show(window, 1);
	std::fprintf(stderr, "show %d window %d\n", status, window);

	struct KansoOzoneClient windows;
	KansoOzoneClientClear(&windows);
	KansoOzoneClientAdd(&windows, window, kWidth, kHeight);

	Page page;
	if (argc > 1 && argv[1] != nullptr && argv[1][0] != '\0')
		page.address = argv[1];
	if (!page.Resize(kWidth, kHeight)) {
		std::fprintf(stderr, "bitmap failed\n");
		kanso_ozone_window_destroy(window);
		kanso_ozone_shutdown();
		{
			std::lock_guard<std::mutex> lock(gMu);
			gQuitFetch = true;
			gCv.notify_one();
		}
		fetch.join();
		return 1;
	}
	page.status = "Loading " + page.address;
	page.Paint();
	page.Present(window);
	Request(Normalize(page.address));

	bool run = true;
	while (run) {
		struct pollfd pfd;
		pfd.fd = event_fd;
		pfd.events = POLLIN;
		poll(&pfd, 1, 50);

		std::string text;
		std::string error;
		std::vector<KansoOzoneLink> links;
		if (TakePage(&text, &error, &links)) {
			if (!error.empty())
				page.status = error;
			else {
				page.status.clear();
				page.body = std::move(text);
				page.links = std::move(links);
				page.scroll = 0;
			}
			page.Paint();
			page.Present(window);
		}

		struct kanso_ozone_event events[16];
		int count = kanso_ozone_poll(events, 16);
		if (count < 0)
			break;
		bool dirty = false;
		for (int i = 0; i < count; ++i) {
			struct KansoOzoneUiEvent ui;
			if (KansoOzoneTranslate(&events[i], &ui) != 0)
				continue;
			if (KansoOzoneClientApply(&windows, &events[i]) == 1) {
				run = false;
				break;
			}
			struct KansoOzoneClientWindow* slot = KansoOzoneClientFind(&windows,
				window);
			if (slot != nullptr && (slot->width != page.width
				|| slot->height != page.height) && page.Resize(slot->width,
				slot->height))
				dirty = true;
			if (ui.type == KANSO_OZONE_EVENT_MOUSE_DOWN && ui.y < kBar)
				page.address_focus = true;
			if (ui.type == KANSO_OZONE_EVENT_MOUSE_DOWN && ui.y >= kBar) {
				page.address_focus = false;
				std::string href = page.HitLink(ui.y);
				if (!href.empty()) {
					page.address = Resolve(Normalize(page.address), href);
					page.status = "Loading " + page.address;
					Request(page.address);
					dirty = true;
				}
			}
			if (ui.type == KANSO_OZONE_EVENT_WHEEL) {
				page.scroll += static_cast<int>(ui.dy * 48);
				dirty = true;
			}
			if (page.scroll < 0)
				page.scroll = 0;
			if (ui.type == KANSO_OZONE_EVENT_KEY_DOWN && page.address_focus) {
				if (ui.raw_char == 10 || ui.raw_char == 13) {
					page.status = "Loading " + page.address;
					Request(Normalize(page.address));
					dirty = true;
				} else if (ui.raw_char == 8 || ui.key == 0x0e) {
					if (!page.address.empty())
						page.address.pop_back();
					dirty = true;
				} else if (ui.text_len == 1 && ui.text[0] >= 32
					&& ui.text[0] < 127 && page.address.size() < 500) {
					page.address.push_back(ui.text[0]);
					dirty = true;
				}
			}
		}
		if (dirty) {
			page.Paint();
			page.Present(window);
		}
	}

	kanso_ozone_window_destroy(window);
	kanso_ozone_shutdown();
	{
		std::lock_guard<std::mutex> lock(gMu);
		gQuitFetch = true;
		gCv.notify_one();
	}
	fetch.join();
	curl_global_cleanup();
	std::fprintf(stderr, "shutdown\n");
	return 0;
}
