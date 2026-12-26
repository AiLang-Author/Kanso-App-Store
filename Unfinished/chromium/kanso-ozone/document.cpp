#include "document.h"

#include "isa_floor.h"

#include <errno.h>
#include <string.h>

namespace {

char
Fold(char c)
{
	if (c >= 'A' && c <= 'Z')
		return static_cast<char>(c + 32);
	return c;
}

bool
Matches(const char* html, int32_t length, int32_t at, const char* literal)
{
	int32_t i = 0;
	while (literal[i] != '\0') {
		if (at + i >= length)
			return false;
		if (Fold(html[at + i]) != literal[i])
			return false;
		i += 1;
	}
	return true;
}

int32_t
FindClose(const char* html, int32_t length, int32_t at, const char* close)
{
	int32_t close_len = static_cast<int32_t>(strlen(close));
	while (at + close_len <= length) {
		if (Matches(html, length, at, close))
			return at;
		at += 1;
	}
	return length;
}

void
Append(char* dest, int32_t cap, int32_t* used, char c)
{
	if (dest == nullptr || cap < 2 || *used >= cap - 1)
		return;
	dest[*used] = c;
	*used += 1;
	dest[*used] = '\0';
}

void
AppendText(char* dest, int32_t cap, int32_t* used, const char* html,
	int32_t from, int32_t to)
{
	int32_t i = from;
	while (i < to) {
		char c = html[i];
		if (c == '&') {
			if (Matches(html, to, i, "&amp;")) {
				Append(dest, cap, used, '&');
				i += 5;
				continue;
			}
			if (Matches(html, to, i, "&lt;")) {
				Append(dest, cap, used, '<');
				i += 4;
				continue;
			}
			if (Matches(html, to, i, "&gt;")) {
				Append(dest, cap, used, '>');
				i += 4;
				continue;
			}
			if (Matches(html, to, i, "&nbsp;")) {
				Append(dest, cap, used, ' ');
				i += 6;
				continue;
			}
			Append(dest, cap, used, ' ');
			i += 1;
			continue;
		}
		if (c != '\r')
			Append(dest, cap, used, c);
		i += 1;
	}
}

void
CopyRange(char* dest, int32_t cap, const char* html, int32_t from, int32_t to)
{
	if (dest == nullptr || cap < 2)
		return;
	int32_t used = 0;
	int32_t i = from;
	while (i < to && used < cap - 1) {
		char c = html[i];
		if (c == '\n' || c == '\r' || c == '\t')
			c = ' ';
		dest[used] = c;
		used += 1;
		i += 1;
	}
	dest[used] = '\0';
}

bool
IsNameChar(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '/';
}

void
ReadHref(const char* html, int32_t length, int32_t from, int32_t to,
	char* href, int32_t href_cap)
{
	if (href == nullptr || href_cap < 2)
		return;
	href[0] = '\0';
	int32_t i = from;
	while (i + 5 < to) {
		if (!Matches(html, to, i, "href")) {
			i += 1;
			continue;
		}
		i += 4;
		while (i < to && (html[i] == ' ' || html[i] == '\t' || html[i] == '='))
			i += 1;
		if (i >= to)
			return;
		char quote = 0;
		if (html[i] == '"' || html[i] == '\'') {
			quote = html[i];
			i += 1;
		}
		int32_t start = i;
		while (i < to) {
			if (quote != 0 && html[i] == quote)
				break;
			if (quote == 0 && (html[i] == ' ' || html[i] == '\t' || html[i] == '>'))
				break;
			i += 1;
		}
		CopyRange(href, href_cap, html, start, i);
		return;
	}
}

}  // namespace

int
KansoOzoneReadHtml(const char* html, int32_t length, char* text,
	int32_t text_cap, int32_t* text_len, char* title, int32_t title_cap,
	struct KansoOzoneLink* links, int32_t link_cap, int32_t* link_count,
	int32_t* script_count)
{
	if (html == nullptr || length < 0 || text == nullptr || text_cap < 2
		|| text_len == nullptr)
		return -EINVAL;
	text[0] = '\0';
	*text_len = 0;
	if (title != nullptr && title_cap > 0)
		title[0] = '\0';
	if (link_count != nullptr)
		*link_count = 0;
	if (script_count != nullptr)
		*script_count = 0;

	int in_link = 0;
	int32_t label_used = 0;
	struct KansoOzoneLink* open_link = nullptr;

	int32_t i = 0;
	while (i < length) {
		if (html[i] != '<') {
			int32_t start = i;
			while (i < length && html[i] != '<')
				i += 1;
			AppendText(text, text_cap, text_len, html, start, i);
			if (in_link && open_link != nullptr) {
				AppendText(open_link->label,
					static_cast<int32_t>(sizeof(open_link->label)),
					&label_used, html, start, i);
			}
			continue;
		}

		int32_t tag = i + 1;
		int32_t name_end = tag;
		while (name_end < length) {
			char folded = Fold(html[name_end]);
			if (folded == '/' && name_end != tag)
				break;
			if (!IsNameChar(folded))
				break;
			name_end += 1;
		}
		char name[16];
		int32_t name_len = name_end - tag;
		if (name_len > 15)
			name_len = 15;
		int32_t n = 0;
		while (n < name_len) {
			name[n] = Fold(html[tag + n]);
			n += 1;
		}
		name[n] = '\0';

		int32_t end = name_end;
		while (end < length && html[end] != '>')
			end += 1;
		if (end >= length)
			break;
		bool closer = name[0] == '/';

		if (strcmp(name, "svg") == 0) {
			int depth = 1;
			i = end + 1;
			while (i < length && depth > 0) {
				int32_t nested = FindClose(html, length, i, "<svg");
				int32_t close = FindClose(html, length, i, "</svg");
				if (close >= length) {
					i = length;
					break;
				}
				if (nested < close) {
					depth += 1;
					i = nested + 4;
					continue;
				}
				depth -= 1;
				i = FindClose(html, length, close, ">") + 1;
				if (i > length)
					i = length;
			}
			continue;
		}

		if (strcmp(name, "script") == 0 || strcmp(name, "style") == 0) {
			const char* close = strcmp(name, "script") == 0
				? "</script" : "</style";
			if (script_count != nullptr && strcmp(name, "script") == 0)
				*script_count += 1;
			int32_t found = FindClose(html, length, end + 1, close);
			i = found;
			if (i < length)
				i = FindClose(html, length, i, ">") + 1;
			if (i > length)
				i = length;
			continue;
		}

		if (strcmp(name, "title") == 0 && title != nullptr) {
			int32_t found = FindClose(html, length, end + 1, "</title");
			CopyRange(title, title_cap, html, end + 1, found);
			i = found;
			continue;
		}

		if (strcmp(name, "a") == 0 && links != nullptr && link_count != nullptr
			&& *link_count < link_cap) {
			open_link = &links[*link_count];
			open_link->href[0] = '\0';
			open_link->label[0] = '\0';
			label_used = 0;
			ReadHref(html, length, name_end, end, open_link->href,
				static_cast<int32_t>(sizeof(open_link->href)));
			in_link = 1;
			i = end + 1;
			continue;
		}
		if (strcmp(name, "/a") == 0) {
			if (in_link && open_link != nullptr && open_link->href[0] != '\0'
				&& link_count != nullptr)
				*link_count += 1;
			in_link = 0;
			open_link = nullptr;
			i = end + 1;
			continue;
		}

		if (!closer && (strcmp(name, "br") == 0 || strcmp(name, "p") == 0
			|| strcmp(name, "div") == 0 || strcmp(name, "tr") == 0
			|| strcmp(name, "li") == 0 || strcmp(name, "h1") == 0
			|| strcmp(name, "h2") == 0 || strcmp(name, "h3") == 0))
			Append(text, text_cap, text_len, '\n');
		if (closer && (strcmp(name, "/p") == 0 || strcmp(name, "/div") == 0
			|| strcmp(name, "/li") == 0 || strcmp(name, "/h1") == 0
			|| strcmp(name, "/h2") == 0 || strcmp(name, "/h3") == 0))
			Append(text, text_cap, text_len, '\n');

		i = end + 1;
	}
	return 0;
}
