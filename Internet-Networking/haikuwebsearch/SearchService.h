/*
 *  Distributed under the terms of the MIT license.
 */
#ifndef SEARCH_SERVICE_H
#define SEARCH_SERVICE_H

#include <string>

/* Put the query, percent-encoded, in place of the %s in an address. */
std::string search_url(const std::string& pattern, const char* query);

/* The address of the SearXNG search page, with %s for the query. Looks on
 * this PC, then on the PC that hosts this virtual machine, as the Assistant
 * does. SEARXNG_URL names another one. Empty when none answers. */
std::string find_searxng();

#endif
