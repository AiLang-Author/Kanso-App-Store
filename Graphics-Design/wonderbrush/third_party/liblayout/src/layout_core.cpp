// Subset of liblayout 1.4.1 for the WonderBrush port.
// Kanso and the vendored Haiku tree do not ship this library. The
// upstream package is headers plus a Haiku-ABI liblayout.so, which
// will not load here. These classes are the ones the v2.1 link asks for.

#include "layout.h"
#include "MDividable.h"
#include "MGroup.h"
#include "Space.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <View.h>

#include <cstdarg>
#include <cstdio>

rgb_color M_FILL_COLOR = {216, 216, 216, 255};
rgb_color M_LOW_COLOR = {184, 184, 184, 255};
rgb_color M_HI_COLOR = {255, 255, 255, 255};
rgb_color BLACK_COLOR = {0, 0, 0, 255};
rgb_color WHITE_COLOR = {255, 255, 255, 255};

extern "C" LAYOUT_VERSION_INFO LIBLAYOUT_VERSION = {1, 4, 1};

void
SetDefaultColors(uchar red, uchar green, uchar blue)
{
	M_FILL_COLOR.red = red;
	M_FILL_COLOR.green = green;
	M_FILL_COLOR.blue = blue;
	M_FILL_COLOR.alpha = 255;
}

void
SetDefaultColors(rgb_color color)
{
	SetDefaultColors(color.red, color.green, color.blue);
}

minimax::minimax(int minx, int miny, int maxx, int maxy, float wght)
{
	mini.x = (float)minx;
	mini.y = (float)miny;
	maxi.x = (float)maxx;
	maxi.y = (float)maxy;
	weight = wght;
}

static const BFont*
font_for(fontspec which)
{
	if (which == M_BOLD_FONT && be_bold_font != NULL)
		return be_bold_font;
	if (which == M_FIXED_FONT && be_fixed_font != NULL)
		return be_fixed_font;
	return be_plain_font;
}

MView::MView()
{
	FILL_COLOR = ui_color(B_PANEL_BACKGROUND_COLOR);
	LOW_COLOR = M_LOW_COLOR;
	HI_COLOR = M_HI_COLOR;
	mpm = minimax();
	ct_mpm = minimax();
	flags = 0;
	for (int i = 0; i < 4; i++)
		_expansiondata[i] = 0;
}

MView::~MView()
{
}

void
MView::reloadfont(BFont**)
{
}

const BFont*
MView::getfont(fontspec which)
{
	return font_for(which);
}

void
MView::setcolor(rgb_color color, bool deep)
{
	FILL_COLOR = color;
	BView* view = dynamic_cast<BView*>(this);
	if (view == NULL)
		return;
	view->SetViewColor(color);
	if (!deep)
		return;
	for (int32 i = 0; i < view->CountChildren(); i++) {
		MView* child = dynamic_cast<MView*>(view->ChildAt(i));
		if (child != NULL)
			child->setcolor(color, true);
	}
}

void
MView::setcolor(uchar red, uchar green, uchar blue, bool deep)
{
	rgb_color color = {red, green, blue, 255};
	setcolor(color, deep);
}

rgb_color
MView::getcolor()
{
	return FILL_COLOR;
}

void MView::_expansionmview1() {}
void MView::_expansionmview2() {}
void MView::_expansionmview3() {}
void MView::_expansionmview4() {}

status_t
MView::archive(BMessage*)
{
	return B_OK;
}

status_t
MView::unarchive(BMessage*)
{
	return B_OK;
}

MGroup::MGroup()
{
}

MGroup::~MGroup()
{
}

void
MGroup::reloadfont(BFont** fonts)
{
	MView::reloadfont(fonts);
	BView* view = dynamic_cast<BView*>(this);
	if (view == NULL)
		return;
	for (int32 i = 0; i < view->CountChildren(); i++) {
		MView* child = dynamic_cast<MView*>(view->ChildAt(i));
		if (child != NULL)
			child->reloadfont(fonts);
	}
}

MDividable::MDividable()
	:
	labelwidth(0),
	rolemodel(NULL)
{
}

MDividable::~MDividable()
{
}

void
MDividable::DivideSameAs(MDividable* other)
{
	if (other == NULL)
		return;
	labelwidth = other->labelwidth;
	rolemodel = other;
}

float
MDividable::LabelWidth()
{
	return labelwidth > 0 ? labelwidth : 0;
}

void
DivideSame(MView* first, MView* second, ...)
{
	MDividable* items[64];
	int count = 0;
	MView* views[2] = {first, second};
	for (int i = 0; i < 2; i++) {
		MDividable* item = dynamic_cast<MDividable*>(views[i]);
		if (item != NULL && count < 64)
			items[count++] = item;
	}
	va_list args;
	va_start(args, second);
	for (;;) {
		MView* view = va_arg(args, MView*);
		if (view == NULL)
			break;
		MDividable* item = dynamic_cast<MDividable*>(view);
		if (item != NULL && count < 64)
			items[count++] = item;
	}
	va_end(args);

	float width = 0;
	for (int i = 0; i < count; i++) {
		float one = items[i]->LabelWidth();
		if (one > width)
			width = one;
	}
	for (int i = 0; i < count; i++) {
		items[i]->labelwidth = width;
		items[i]->rolemodel = items[0];
	}
}

static void
place(MView* view, BRect rect)
{
	BView* bview = dynamic_cast<BView*>(view);
	if (bview == NULL)
		return;
	bview->MoveTo(rect.LeftTop());
	float width = rect.Width();
	float height = rect.Height();
	if (width < 0)
		width = 0;
	if (height < 0)
		height = 0;
	bview->ResizeTo(width, height);
}

Space::Space()
	:
	BView(BRect(0, 0, 0, 0), "space", B_FOLLOW_NONE, 0)
{
	ct_mpm = minimax(0, 0, 10000, 10000, 1);
	mpm = ct_mpm;
}

Space::Space(minimax size)
	:
	BView(BRect(0, 0, 0, 0), "space", B_FOLLOW_NONE, 0)
{
	ct_mpm = size;
	mpm = size;
}

Space::~Space()
{
}

status_t
Space::Archive(BMessage* archive, bool deep) const
{
	return BView::Archive(archive, deep);
}

minimax
Space::layoutprefs()
{
	mpm = ct_mpm;
	if (mpm.maxi.x < mpm.mini.x)
		mpm.maxi.x = mpm.mini.x;
	if (mpm.maxi.y < mpm.mini.y)
		mpm.maxi.y = mpm.mini.y;
	return mpm;
}

BRect
Space::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}
