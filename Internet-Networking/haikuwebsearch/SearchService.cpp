/*
 *  Distributed under the terms of the MIT license.
 */
#include "SearchService.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

static const int kPort = 8888;
static const int kWaitMs = 700;

std::string
search_url(const std::string& pattern, const char* query)
{
	static const char kHex[] = "0123456789ABCDEF";
	std::string encoded;
	std::string url = pattern;
	size_t at;
	for (const unsigned char* p = (const unsigned char*)query; *p != '\0'; p++) {
		if ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z')
			|| (*p >= 'a' && *p <= 'z') || *p == '-' || *p == '_'
			|| *p == '.' || *p == '~') {
			encoded += (char)*p;
		} else {
			encoded += '%';
			encoded += kHex[*p >> 4];
			encoded += kHex[*p & 15];
		}
	}
	at = url.find("%s");
	if (at == std::string::npos)
		return url + encoded;
	return url.replace(at, 2, encoded);
}

static bool
answers(const char* host)
{
	struct sockaddr_in addr = {};
	struct pollfd wait;
	int error = 0;
	socklen_t size = sizeof error;
	bool ok;
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return false;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(kPort);
	inet_pton(AF_INET, host, &addr.sin_addr);
	ok = connect(fd, (struct sockaddr*)&addr, sizeof addr) == 0;
	if (!ok && errno == EINPROGRESS) {
		wait.fd = fd;
		wait.events = POLLOUT;
		wait.revents = 0;
		ok = poll(&wait, 1, kWaitMs) == 1
			&& getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) == 0
			&& error == 0;
	}
	close(fd);
	return ok;
}

std::string
find_searxng()
{
	static const char* const kHosts[] = {"127.0.0.1", "10.0.2.2"};
	const char* named = getenv("SEARXNG_URL");
	if (named != NULL && named[0] != '\0')
		return std::string(named) + "/search?q=%s";
	for (const char* host : kHosts) {
		if (answers(host)) {
			return std::string("http://") + host + ":" + std::to_string(kPort)
				+ "/search?q=%s";
		}
	}
	return "";
}
