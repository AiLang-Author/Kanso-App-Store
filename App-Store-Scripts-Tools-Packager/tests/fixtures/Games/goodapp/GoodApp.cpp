// None of this may be a finding: each case once was, or easily could be.
const uint32 kMsgSave = 'save';
const uint32 MSG_REPLY = 'rply';
const uint32 MSG_CANCEL = B_QUIT_REQUESTED;
#define MSG_ALIGN -235

SaveManager::SaveManager()
{
}

Settings::Settings()
	:
	fPath(NULL),
	saveCount(0)
{
}

bool
Window::IsSaved() const
{
	return true;
}

status_t
Window::Save()
{
	return fFile.Write(fText);
}

void
Window::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgSave:
			Save();
			break;
		case MSG_REPLY:
			Reply();
			break;
		case (uint32)MSG_ALIGN:
			break;
		default:
			BWindow::MessageReceived(message);
	}
}

void
Window::Build(BMessage* message)
{
	AddChild(new BButton("save", "Save", new BMessage(kMsgSave)));
	AddItem(new BMenuItem("Reply", new BMessage('rply')));
	AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED)));
	AddItem(new BMenuItem("Cancel", new BMessage(MSG_CANCEL)));
	AddItem(new BMenuItem("Align", new BMessage(MSG_ALIGN)));
	AddItem(new BMenuItem("Again", new BMessage(message)));
}
