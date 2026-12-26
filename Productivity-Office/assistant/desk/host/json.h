/* Small JSON field readers. Enough for the frames this service already speaks. */
#ifndef ASSISTANT_JSON_H
#define ASSISTANT_JSON_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *
json_skip_ws(const char *s)
{
	while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')
		s++;
	return s;
}

static const char *
json_skip_value(const char *p)
{
	if (*p == '"') {
		p++;
		while (*p && *p != '"') {
			if (*p == '\\' && p[1])
				p += 2;
			else
				p++;
		}
		if (*p == '"')
			p++;
		return p;
	}
	if (*p == '{' || *p == '[') {
		char open = *p;
		char close = open == '{' ? '}' : ']';
		int depth = 1;
		p++;
		while (*p && depth > 0) {
			if (*p == '"') {
				p++;
				while (*p && *p != '"') {
					if (*p == '\\' && p[1])
						p += 2;
					else
						p++;
				}
				if (*p == '"')
					p++;
				continue;
			}
			if (*p == open)
				depth++;
			else if (*p == close)
				depth--;
			if (depth > 0)
				p++;
			else
				p++;
		}
		return p;
	}
	while (*p && *p != ',' && *p != '}' && *p != ']'
		&& *p != ' ' && *p != '\n' && *p != '\r' && *p != '\t')
		p++;
	return p;
}

/* Four hex digits, or -1. */
static long
json_hex4(const char *s, size_t n)
{
	long v = 0;
	int i;
	if (n < 4)
		return -1;
	for (i = 0; i < 4; i++) {
		char c = s[i];
		v <<= 4;
		if (c >= '0' && c <= '9')
			v |= c - '0';
		else if (c >= 'a' && c <= 'f')
			v |= c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			v |= c - 'A' + 10;
		else
			return -1;
	}
	return v;
}

static size_t
json_put_utf8(char *out, long v)
{
	if (v < 0x80) {
		out[0] = (char)v;
		return 1;
	}
	if (v < 0x800) {
		out[0] = (char)(0xC0 | (v >> 6));
		out[1] = (char)(0x80 | (v & 0x3F));
		return 2;
	}
	if (v < 0x10000) {
		out[0] = (char)(0xE0 | (v >> 12));
		out[1] = (char)(0x80 | ((v >> 6) & 0x3F));
		out[2] = (char)(0x80 | (v & 0x3F));
		return 3;
	}
	out[0] = (char)(0xF0 | (v >> 18));
	out[1] = (char)(0x80 | ((v >> 12) & 0x3F));
	out[2] = (char)(0x80 | ((v >> 6) & 0x3F));
	out[3] = (char)(0x80 | (v & 0x3F));
	return 4;
}

/* The result is never longer than the input. */
static char *
json_unescape(const char *s, size_t n)
{
	char *out = malloc(n + 1);
	size_t i = 0;
	size_t w = 0;
	if (out == NULL)
		return NULL;
	while (i < n) {
		if (s[i] == '\\' && i + 1 < n) {
			char c = s[i + 1];
			if (c == 'n')
				out[w++] = '\n';
			else if (c == 'r')
				out[w++] = '\r';
			else if (c == 't')
				out[w++] = '\t';
			else if (c == 'b' || c == 'f')
				out[w++] = ' ';
			else if (c == 'u' && json_hex4(s + i + 2, n - i - 2) >= 0) {
				long v = json_hex4(s + i + 2, n - i - 2);
				i += 6;
				if (v >= 0xD800 && v < 0xDC00 && i + 1 < n
					&& s[i] == '\\' && s[i + 1] == 'u') {
					long lo = json_hex4(s + i + 2, n - i - 2);
					if (lo >= 0xDC00 && lo < 0xE000) {
						v = 0x10000 + ((v - 0xD800) << 10) + (lo - 0xDC00);
						i += 6;
					}
				}
				/* Half of a pair is not a character. */
				if (v >= 0xD800 && v < 0xE000)
					v = 0xFFFD;
				if (v != 0)
					w += json_put_utf8(out + w, v);
				continue;
			} else
				out[w++] = c;
			i += 2;
			continue;
		}
		out[w++] = s[i++];
	}
	out[w] = '\0';
	return out;
}

static char *
json_escape(const char *s)
{
	size_t n = 0;
	const char *p;
	char *out;
	char *w;
	if (s == NULL)
		s = "";
	for (p = s; *p; p++) {
		if (*p == '"' || *p == '\\' || *p == '\n' || *p == '\r')
			n += 2;
		else if ((unsigned char)*p < 32)
			n += 6;
		else
			n += 1;
	}
	out = malloc(n + 1);
	if (out == NULL)
		return NULL;
	w = out;
	for (p = s; *p; p++) {
		if (*p == '"' || *p == '\\') {
			*w++ = '\\';
			*w++ = *p;
		} else if (*p == '\n') {
			*w++ = '\\';
			*w++ = 'n';
		} else if (*p == '\r') {
			*w++ = '\\';
			*w++ = 'r';
		} else if ((unsigned char)*p < 32) {
			w += sprintf(w, "\\u%04x", (unsigned char)*p);
		} else {
			*w++ = *p;
		}
	}
	*w = '\0';
	return out;
}

/* Raw JSON value, including quotes or brackets. */
static char *
json_raw_field(const char *json, const char *key)
{
	char pat[96];
	const char *p;
	if (json == NULL || key == NULL)
		return NULL;
	snprintf(pat, sizeof pat, "\"%s\"", key);
	p = json;
	while ((p = strstr(p, pat)) != NULL) {
		const char *q = json_skip_ws(p + strlen(pat));
		const char *end;
		char *out;
		size_t n;
		if (*q != ':') {
			p += 1;
			continue;
		}
		q = json_skip_ws(q + 1);
		end = json_skip_value(q);
		if (end == q) {
			p += 1;
			continue;
		}
		n = (size_t)(end - q);
		out = malloc(n + 1);
		if (out == NULL)
			return NULL;
		memcpy(out, q, n);
		out[n] = '\0';
		return out;
	}
	return NULL;
}

static char *
json_string_field_from(const char *json, const char *key)
{
	char *raw;
	char *out;
	size_t n;
	if (json == NULL)
		return NULL;
	raw = json_raw_field(json, key);
	if (raw == NULL || raw[0] != '"') {
		free(raw);
		return NULL;
	}
	n = strlen(raw);
	if (n < 2 || raw[n - 1] != '"') {
		free(raw);
		return NULL;
	}
	out = json_unescape(raw + 1, n - 2);
	free(raw);
	return out;
}

static char *
json_string_field(const char *json, const char *key)
{
	return json_string_field_from(json, key);
}

#endif
