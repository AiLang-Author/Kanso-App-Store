#ifndef KANSO_OZONE_DOCUMENT_H
#define KANSO_OZONE_DOCUMENT_H

#include <stdint.h>

// One link read from an HTML document. href and label are NUL-terminated
// and truncated to the arrays below.

struct KansoOzoneLink {
	char href[480];
	char label[160];
};

// Reads visible text, the title, and links. A <script> or <style> element
// is omitted, including one whose opening tag carries attributes
// (`<script nonce="...">`). The scan for the closing tag is literal, so
// a `<` inside the script does not end it. Returns 0, or -EINVAL.
// *script_count is how many script elements were skipped. It may be null.

int KansoOzoneReadHtml(const char* html, int32_t length, char* text,
	int32_t text_cap, int32_t* text_len, char* title, int32_t title_cap,
	struct KansoOzoneLink* links, int32_t link_cap, int32_t* link_count,
	int32_t* script_count);

#endif
