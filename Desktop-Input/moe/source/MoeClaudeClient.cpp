// Kanso has no BHttpSession. The mascot runs. Chat replies locally.
// The Haiku client that talks to Claude is source/haiku/MoeClaudeClient.cpp.
#include "MoeClaudeClient.h"

#include "MoeDefs.h"

#include <Message.h>

static MoeClaudeClient* sClient = NULL;

MoeClaudeClient*
MoeClaudeClient::Client(void)
{
	if (sClient == NULL) {
		sClient = new MoeClaudeClient();
		sClient->Run();
	}
	return sClient;
}

MoeClaudeClient::MoeClaudeClient(void)
	:
	BLooper("MoeClaudeClient"),
	fHttpSession(NULL),
	fToolSchemasFetchedAt(0),
	fToolLoopCount(0)
{
}

MoeClaudeClient::~MoeClaudeClient(void)
{
}

void
MoeClaudeClient::SendChat(const char*, BMessenger replyTo)
{
	BMessage reply(MOE_CHAT_RESPONSE);
	reply.AddString("text",
		"Moe is on the desk. Chat is not connected on Kanso yet.");
	replyTo.SendMessage(&reply);
}

void
MoeClaudeClient::ClearHistory(void)
{
}

void
MoeClaudeClient::ReloadSettings(void)
{
}

bool
MoeClaudeClient::HasApiKey(void) const
{
	return false;
}

void
MoeClaudeClient::MessageReceived(BMessage* message)
{
	BLooper::MessageReceived(message);
}
