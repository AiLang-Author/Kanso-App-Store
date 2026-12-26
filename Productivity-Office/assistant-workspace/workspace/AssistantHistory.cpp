#include "AssistantHistory.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

/* About 50000 tokens. Older turns drop off first. The host trims further
 * when the model is a small local one. */
static const size_t kHistoryBytes = 192 * 1024;
static const size_t kMessageBytes = 64 * 1024;

static const char kUser[] = "{\"role\":\"user\",\"content\":\"";
static const char kReply[] = "{\"role\":\"assistant\",\"content\":\"";
static const char kEnd[] = "\"}";

/* Length of the UTF-8 character at p, or 0 when it is not one. */
static size_t
utf8_len(const unsigned char* p)
{
	size_t n;
	size_t i;
	if (p[0] < 0x80)
		return 1;
	if (p[0] >= 0xC2 && p[0] <= 0xDF)
		n = 2;
	else if (p[0] >= 0xE0 && p[0] <= 0xEF)
		n = 3;
	else if (p[0] >= 0xF0 && p[0] <= 0xF4)
		n = 4;
	else
		return 0;
	for (i = 1; i < n; i++) {
		if ((p[i] & 0xC0) != 0x80)
			return 0;
	}
	if ((p[0] == 0xE0 && p[1] < 0xA0) || (p[0] == 0xED && p[1] > 0x9F)
		|| (p[0] == 0xF0 && p[1] < 0x90) || (p[0] == 0xF4 && p[1] > 0x8F))
		return 0;
	return n;
}

std::string
json_quote(const char* text)
{
	std::string out;
	const unsigned char* p = (const unsigned char*)text;
	while (*p != '\0') {
		size_t n = utf8_len(p);
		if (n == 0) {
			out += '?';
			p++;
			continue;
		}
		if (*p == '"' || *p == '\\') {
			out += '\\';
			out += (char)*p;
		} else if (*p == '\n') {
			out += "\\n";
		} else if (*p == '\t') {
			out += "\\t";
		} else if (*p < 0x20) {
			char hex[8];
			snprintf(hex, sizeof hex, "\\u%04x", *p);
			out += hex;
		} else {
			out.append((const char*)p, n);
		}
		p += n;
	}
	return out;
}

static bool
hex4(const char* p, unsigned* value)
{
	int i;
	*value = 0;
	for (i = 0; i < 4; i++) {
		char c = p[i];
		*value <<= 4;
		if (c >= '0' && c <= '9')
			*value |= (unsigned)(c - '0');
		else if (c >= 'a' && c <= 'f')
			*value |= (unsigned)(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			*value |= (unsigned)(c - 'A' + 10);
		else
			return false;
	}
	return true;
}

static void
put_utf8(std::string* out, unsigned c)
{
	if (c < 0x80) {
		*out += (char)c;
	} else if (c < 0x800) {
		*out += (char)(0xC0 | (c >> 6));
		*out += (char)(0x80 | (c & 63));
	} else if (c < 0x10000) {
		*out += (char)(0xE0 | (c >> 12));
		*out += (char)(0x80 | ((c >> 6) & 63));
		*out += (char)(0x80 | (c & 63));
	} else {
		*out += (char)(0xF0 | (c >> 18));
		*out += (char)(0x80 | ((c >> 12) & 63));
		*out += (char)(0x80 | ((c >> 6) & 63));
		*out += (char)(0x80 | (c & 63));
	}
}

std::string
json_unquote(const char* q)
{
	std::string out;
	while (*q != '\0' && *q != '"') {
		unsigned c;
		unsigned low;
		if (*q != '\\' || q[1] == '\0') {
			out += *q++;
			continue;
		}
		q++;
		if (*q == 'u' && hex4(q + 1, &c)) {
			q += 5;
			if (c >= 0xD800 && c < 0xDC00 && q[0] == '\\' && q[1] == 'u'
				&& hex4(q + 2, &low) && low >= 0xDC00 && low < 0xE000) {
				c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
				q += 6;
			}
			if (c != 0 && (c < 0xD800 || c >= 0xE000))
				put_utf8(&out, c);
			continue;
		}
		if (*q == 'n')
			out += '\n';
		else if (*q == 't')
			out += '\t';
		else if (*q != 'r' && *q != 'b' && *q != 'f')
			out += *q;
		q++;
	}
	return out;
}

static std::string
quote_capped(const char* text)
{
	size_t n = strlen(text);
	if (n <= kMessageBytes)
		return json_quote(text);
	n = kMessageBytes;
	while (n > 0 && ((unsigned char)text[n] & 0xC0) == 0x80)
		n--;
	return json_quote((std::string(text, n) + "\n[the rest was cut]").c_str());
}

void
ChatHistory::Clear()
{
	fTurns.clear();
	fBytes = 0;
}

void
ChatHistory::Add(const char* user, const char* reply)
{
	Turn turn;
	if (user[0] == '\0' || reply[0] == '\0')
		return;
	turn.user = quote_capped(user);
	turn.reply = quote_capped(reply);
	fBytes += turn.user.size() + turn.reply.size();
	fTurns.push_back(turn);
	while (fTurns.size() > 1 && fBytes > kHistoryBytes) {
		fBytes -= fTurns.front().user.size() + fTurns.front().reply.size();
		fTurns.pop_front();
	}
}

std::string
ChatHistory::Messages(const char* user) const
{
	std::string out = "[";
	for (const Turn& turn : fTurns) {
		out += kUser + turn.user + kEnd + ",";
		out += kReply + turn.reply + kEnd + ",";
	}
	return out + kUser + json_quote(user) + kEnd + "]";
}

std::string
ChatHistory::Data() const
{
	std::string out;
	for (const Turn& turn : fTurns) {
		out += kUser + turn.user + kEnd + "\n";
		out += kReply + turn.reply + kEnd + "\n";
	}
	return out;
}

void
ChatHistory::SetData(const char* data)
{
	std::string user;
	Clear();
	while (*data != '\0') {
		const char* nl = strchr(data, '\n');
		std::string line(data, nl != NULL ? (size_t)(nl - data) : strlen(data));
		if (line.compare(0, sizeof kUser - 1, kUser) == 0) {
			user = json_unquote(line.c_str() + sizeof kUser - 1);
		} else if (line.compare(0, sizeof kReply - 1, kReply) == 0) {
			Add(user.c_str(), json_unquote(line.c_str() + sizeof kReply - 1).c_str());
			user.clear();
		}
		if (nl == NULL)
			break;
		data = nl + 1;
	}
}

void
ChatHistory::SetTranscript(const char* transcript)
{
	static const char kYou[] = "You: ";
	static const char kAnswer[] = "\nAssistant: ";
	const char* p = transcript;
	Clear();
	while (strncmp(p, kYou, sizeof kYou - 1) == 0) {
		const char* text = p + sizeof kYou - 1;
		const char* answer = strstr(text, kAnswer);
		const char* reply;
		const char* next;
		const char* end;
		if (answer == NULL)
			break;
		reply = answer + sizeof kAnswer - 1;
		next = strstr(reply, "\n\nYou: ");
		if (next != NULL) {
			end = next;
		} else {
			/* A chat that was closed before the answer has no blank line. */
			size_t n = strlen(reply);
			if (n < 2 || strcmp(reply + n - 2, "\n\n") != 0)
				break;
			end = reply + n - 2;
		}
		if (strncmp(reply, "The service ", 12) != 0)
			Add(std::string(text, (size_t)(answer - text)).c_str(),
				std::string(reply, (size_t)(end - reply)).c_str());
		if (next == NULL)
			break;
		p = next + 2;
	}
}
