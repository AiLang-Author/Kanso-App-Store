#include "MApplication.h"
#include "MWindow.h"

#include <Font.h>
#include <InterfaceDefs.h>

static const BFont*
font_for(fontspec which)
{
	if (which == M_BOLD_FONT && be_bold_font != NULL)
		return be_bold_font;
	if (which == M_FIXED_FONT && be_fixed_font != NULL)
		return be_fixed_font;
	return be_plain_font;
}

void
MWindow::initobject()
{
	flags = M_USE_CALCULATED_MINX | M_USE_CALCULATED_MINY | M_WIN_AUTORESIZE;
	fontlist = NULL;
	pop = NULL;
	mousethread = -1;
	lastrect = BRect();
	dragpoint = BPoint();
	_expansiondata[0] = 0;
}

MWindow::MWindow(BRect frame, const char* name, window_type type, uint32 windowFlags,
	uint32 workspaces)
	:
	BWindow(frame, name, type, windowFlags, workspaces)
{
	initobject();
}

MWindow::MWindow(BRect frame, const char* name, window_look look, window_feel feel,
	uint32 windowFlags, uint32 workspaces)
	:
	BWindow(frame, name, look, feel, windowFlags, workspaces)
{
	initobject();
}

MWindow::~MWindow()
{
}

status_t
MWindow::Archive(BMessage* archive, bool deep) const
{
	return BWindow::Archive(archive, deep);
}

const BFont*
MWindow::getfont(fontspec which)
{
	return font_for(which);
}

void
MWindow::MessageReceived(BMessage* message)
{
	if (message->what == M_RECALCULATE_SIZE) {
		RecalcSize();
		return;
	}
	BWindow::MessageReceived(message);
}

void
MWindow::Show()
{
	RecalcSize();
	BWindow::Show();
}

void
MWindow::RecalcSize()
{
	if (_expansiondata[0] != 0)
		return;
	BView* top = ChildAt(0);
	MView* view = dynamic_cast<MView*>(top);
	if (view == NULL)
		return;

	_expansiondata[0] = 1;
	minimax size = view->layoutprefs();
	float minWidth = 32;
	float minHeight = 32;
	float maxWidth = 10000;
	float maxHeight = 10000;
	if (flags & M_USE_CALCULATED_MINX)
		minWidth = size.mini.x;
	if (flags & M_USE_CALCULATED_MINY)
		minHeight = size.mini.y;
	if (flags & M_USE_CALCULATED_MAXX)
		maxWidth = size.maxi.x;
	if (flags & M_USE_CALCULATED_MAXY)
		maxHeight = size.maxi.y;
	if (maxWidth < minWidth)
		maxWidth = minWidth;
	if (maxHeight < minHeight)
		maxHeight = minHeight;
	SetSizeLimits(minWidth, maxWidth, minHeight, maxHeight);

	BRect bounds = Bounds();
	float width = bounds.Width() + 1.0f;
	float height = bounds.Height() + 1.0f;
	if (width < minWidth)
		width = minWidth;
	if (height < minHeight)
		height = minHeight;
	if (width > maxWidth)
		width = maxWidth;
	if (height > maxHeight)
		height = maxHeight;
	if (width - 1.0f != bounds.Width() || height - 1.0f != bounds.Height())
		ResizeTo(width - 1.0f, height - 1.0f);

	if (flags & M_WIN_AUTORESIZE)
		view->layout(Bounds());
	lastrect = Bounds();
	_expansiondata[0] = 0;
}

void
MWindow::FrameResized(float width, float height)
{
	BWindow::FrameResized(width, height);
	if ((flags & M_WIN_AUTORESIZE) == 0 || _expansiondata[0] != 0)
		return;
	MView* view = dynamic_cast<MView*>(ChildAt(0));
	if (view == NULL)
		return;
	_expansiondata[0] = 1;
	view->layout(Bounds());
	lastrect = Bounds();
	_expansiondata[0] = 0;
}

status_t
MWindow::GetSupportedSuites(BMessage* message)
{
	return BWindow::GetSupportedSuites(message);
}

BHandler*
MWindow::ResolveSpecifier(BMessage* message, int32 index, BMessage* specifier,
	int32 command, const char* property)
{
	return BWindow::ResolveSpecifier(message, index, specifier, command, property);
}

void
MWindow::ScreenChanged(BRect frame, color_space mode)
{
	BWindow::ScreenChanged(frame, mode);
}

void
MWindow::WorkspaceActivated(int32 workspace, bool active)
{
	BWindow::WorkspaceActivated(workspace, active);
}

void MWindow::_expansionmwindow1() {}
void MWindow::_expansionmwindow2() {}
void MWindow::_expansionmwindow3() {}

MApplication::MApplication(char* signature)
	:
	BApplication(signature)
{
}

MApplication::~MApplication()
{
}

status_t
MApplication::Archive(BMessage* archive, bool deep) const
{
	return BApplication::Archive(archive, deep);
}

void
MApplication::MessageReceived(BMessage* message)
{
	BApplication::MessageReceived(message);
}

status_t
MApplication::GetSupportedSuites(BMessage* message)
{
	return BApplication::GetSupportedSuites(message);
}

BHandler*
MApplication::ResolveSpecifier(BMessage* message, int32 index, BMessage* specifier,
	int32 command, const char* property)
{
	return BApplication::ResolveSpecifier(message, index, specifier, command,
		property);
}

void MApplication::_expansionmapplication1() {}
void MApplication::_expansionmapplication2() {}
