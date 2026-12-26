/* The turns of one chat that the model answered, as the service takes them.
 * The transcript is for the person. It also holds errors, and it is cut at
 * the end, so it cannot be sent back to the model.
 */
#ifndef ASSISTANT_HISTORY_H
#define ASSISTANT_HISTORY_H

#include <cstddef>
#include <deque>
#include <string>

/* The text of a JSON string: quotes, control characters and bytes that are
 * not UTF-8 are taken care of. One bad byte in a saved chat would make the
 * service refuse every later message in it. */
std::string json_quote(const char* text);
/* The reverse. q is the first byte after the opening quote. */
std::string json_unquote(const char* q);

class ChatHistory {
public:
	void Clear();
	void Add(const char* user, const char* reply);
	size_t Turns() const { return fTurns.size(); }
	/* The "messages" array: the earlier turns, then this message. */
	std::string Messages(const char* user) const;
	/* The saved form, one message on a line. */
	std::string Data() const;
	void SetData(const char* data);
	/* For chats saved before there was a messages file. */
	void SetTranscript(const char* transcript);

private:
	struct Turn {
		std::string user;
		std::string reply;
	};
	std::deque<Turn> fTurns;
	size_t fBytes = 0;
};

#endif
