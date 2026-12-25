#include "MButton.h"
#include "MCheckBox.h"
#include "MMenuBar.h"
#include "MPopup.h"
#include "MScrollView.h"
#include "MStringView.h"
#include "MTextControl.h"
#include "MTextView.h"
#include "SpinButton.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollBar.h>
#include <SupportDefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cstdarg>

static float
line_height()
{
	if (be_plain_font == NULL)
		return 20.0f;
	return be_plain_font->Size() + 8.0f;
}

static void
place(BView* view, BRect rect)
{
	view->MoveTo(rect.LeftTop());
	float width = rect.Width();
	float height = rect.Height();
	if (width < 0)
		width = 0;
	if (height < 0)
		height = 0;
	view->ResizeTo(width, height);
}

static minimax
fixed_line(float width, float weight)
{
	float height = line_height();
	minimax size;
	size.mini.x = width;
	size.mini.y = height;
	size.maxi.x = 10000;
	size.maxi.y = height;
	size.weight = weight;
	return size;
}

MButton::MButton(const char* label, BMessage* message, BHandler* handler,
	minimax size)
	:
	BButton(label != NULL ? label : "", message)
{
	ct_mpm = size;
	target = handler;
	ID = 0;
	mousethread = -1;
	lastwhen = 0;
	initialdelay = 0;
	repeatdelay = 0;
	buttonmask = 0;
	if (handler != NULL)
		SetTarget(handler);
}

MButton::~MButton()
{
}

status_t
MButton::Archive(BMessage* archive, bool deep) const
{
	return BButton::Archive(archive, deep);
}

minimax
MButton::layoutprefs()
{
	float width = 24.0f;
	const char* text = Label();
	if (text != NULL)
		width += StringWidth(text);
	float height = line_height();
	if (ct_mpm.mini.x > width)
		width = ct_mpm.mini.x;
	if (ct_mpm.mini.y > height)
		height = ct_mpm.mini.y;
	mpm.mini.x = width;
	mpm.mini.y = height;
	mpm.maxi.x = width;
	mpm.maxi.y = height;
	mpm.weight = 0;
	return mpm;
}

BRect
MButton::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}

void
MButton::setcolor(rgb_color color, bool deep)
{
	MView::setcolor(color, deep);
}

void
MButton::Draw(BRect update)
{
	BButton::Draw(update);
}

void
MButton::AttachedToWindow()
{
	BButton::AttachedToWindow();
}

void
MButton::DetachedFromWindow()
{
	BButton::DetachedFromWindow();
}

void
MButton::MouseDown(BPoint where)
{
	BButton::MouseDown(where);
}

MCheckBox::MCheckBox(const char* label, ulong id, bool state)
	:
	BCheckBox(label != NULL ? label : "", NULL)
{
	target = NULL;
	BMessage* message = new BMessage(M_CHECKBOX_SELECTED);
	message->AddInt32("id", (int32)id);
	SetMessage(message);
	SetValue(state ? B_CONTROL_ON : B_CONTROL_OFF);
}

MCheckBox::MCheckBox(const char* label, BMessage* message, BHandler* handler,
	bool state)
	:
	BCheckBox(label != NULL ? label : "", message)
{
	target = handler;
	if (handler != NULL)
		SetTarget(handler);
	SetValue(state ? B_CONTROL_ON : B_CONTROL_OFF);
}

MCheckBox::MCheckBox(BMessage* archive)
	:
	BCheckBox(archive)
{
	target = NULL;
}

MCheckBox::~MCheckBox()
{
}

status_t
MCheckBox::Archive(BMessage* archive, bool deep) const
{
	return BCheckBox::Archive(archive, deep);
}

void
MCheckBox::AttachedToWindow()
{
	BCheckBox::AttachedToWindow();
}

void
MCheckBox::DetachedFromWindow()
{
	BCheckBox::DetachedFromWindow();
}

minimax
MCheckBox::layoutprefs()
{
	const char* text = Label();
	float width = 22.0f + (text != NULL ? StringWidth(text) : 0);
	mpm = fixed_line(width, 0);
	mpm.maxi.x = 10000;
	return mpm;
}

BRect
MCheckBox::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}

static void
fill_popup(BPopUpMenu* menu, BMessage* prototype, BHandler* handler,
	char* first, va_list args)
{
	if (menu == NULL)
		return;
	int32 index = 0;
	for (char* item = first; item != NULL; item = va_arg(args, char*)) {
		BMessage* message = NULL;
		if (prototype != NULL)
			message = new BMessage(*prototype);
		else
			message = new BMessage(M_POPUP_SELECTED);
		message->AddInt32("index", index);
		BMenuItem* entry = new BMenuItem(item, message);
		if (handler != NULL)
			entry->SetTarget(handler);
		menu->AddItem(entry);
		if (index == 0)
			entry->SetMarked(true);
		index++;
	}
}

MPopup::MPopup(char* label, char* item, ...)
	:
	BMenuField(label != NULL ? label : "", new BPopUpMenu("popup"))
{
	target = NULL;
	poplabel = NULL;
	popup = dynamic_cast<BPopUpMenu*>(Menu());
	va_list args;
	va_start(args, item);
	fill_popup(popup, NULL, NULL, item, args);
	va_end(args);
}

MPopup::MPopup(char* label, BMessage* message, BHandler* handler, char* item,
	...)
	:
	BMenuField(label != NULL ? label : "", new BPopUpMenu("popup"))
{
	target = handler;
	poplabel = NULL;
	popup = dynamic_cast<BPopUpMenu*>(Menu());
	va_list args;
	va_start(args, item);
	fill_popup(popup, message, handler, item, args);
	va_end(args);
	delete message;
}

MPopup::~MPopup()
{
}

status_t
MPopup::Archive(BMessage* archive, bool deep) const
{
	return BMenuField::Archive(archive, deep);
}

float
MPopup::LabelWidth()
{
	const char* text = Label();
	if (text == NULL)
		return 0;
	return StringWidth(text) + 8.0f;
}

minimax
MPopup::layoutprefs()
{
	mpm = fixed_line(LabelWidth() + 80.0f, 1);
	return mpm;
}

BRect
MPopup::layout(BRect rect)
{
	place(this, rect);
	float divider = labelwidth > 0 ? labelwidth : LabelWidth();
	SetDivider(divider);
	return Frame();
}

void
MPopup::reloadfont(BFont** fonts)
{
	MView::reloadfont(fonts);
}

void
MPopup::AttachedToWindow()
{
	BMenuField::AttachedToWindow();
}

void
MPopup::DetachedFromWindow()
{
	BMenuField::DetachedFromWindow();
}

void
MPopup::_expansionmpopup1()
{
}

MTextControl::MTextControl(char* label, char* text)
	:
	BTextControl(label, text, NULL)
{
	lastheight = 0;
}

MTextControl::MTextControl(char* label, char* text, BMessage* message)
	:
	BTextControl(label, text, message)
{
	lastheight = 0;
}

MTextControl::~MTextControl()
{
}

status_t
MTextControl::Archive(BMessage* archive, bool deep) const
{
	return BTextControl::Archive(archive, deep);
}

void
MTextControl::SetLabel(const char* label)
{
	BTextControl::SetLabel(label);
}

float
MTextControl::LabelWidth()
{
	const char* text = Label();
	if (text == NULL)
		return 0;
	return StringWidth(text) + 8.0f;
}

minimax
MTextControl::layoutprefs()
{
	mpm = fixed_line(LabelWidth() + 80.0f, 1);
	lastheight = mpm.mini.y;
	return mpm;
}

BRect
MTextControl::layout(BRect rect)
{
	place(this, rect);
	float divider = labelwidth > 0 ? labelwidth : LabelWidth();
	SetDivider(divider);
	return Frame();
}

void
MTextControl::reloadfont(BFont** fonts)
{
	MView::reloadfont(fonts);
}

void
MTextControl::AttachedToWindow()
{
	BTextControl::AttachedToWindow();
}

void
MTextControl::DetachedFromWindow()
{
	BTextControl::DetachedFromWindow();
}

MTextView::MTextView(minimax size)
	:
	BTextView(BRect(0, 0, 80, 40), "text", BRect(2, 2, 78, 38),
		B_FOLLOW_ALL, B_WILL_DRAW | B_NAVIGABLE)
{
	ct_mpm = size;
	resizer = -1;
}

MTextView::~MTextView()
{
}

status_t
MTextView::Archive(BMessage* archive, bool deep) const
{
	return BTextView::Archive(archive, deep);
}

minimax
MTextView::layoutprefs()
{
	mpm = ct_mpm;
	if (mpm.mini.x < 40)
		mpm.mini.x = 40;
	if (mpm.mini.y < line_height())
		mpm.mini.y = line_height();
	if (mpm.maxi.x < mpm.mini.x)
		mpm.maxi.x = mpm.mini.x;
	if (mpm.maxi.y < mpm.mini.y)
		mpm.maxi.y = mpm.mini.y;
	return mpm;
}

BRect
MTextView::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}

void
MTextView::AttachedToWindow()
{
	BTextView::AttachedToWindow();
}

void
MTextView::DetachedFromWindow()
{
	BTextView::DetachedFromWindow();
}

void
MTextView::MessageReceived(BMessage* message)
{
	BTextView::MessageReceived(message);
}

MScrollView::MScrollView(MView* target, bool horizontal, bool vertical,
	border_style border, minimax size)
	:
	BScrollView("scroll", dynamic_cast<BView*>(target), B_FOLLOW_ALL, 0,
		horizontal, vertical, border)
{
	kid = target;
	ct_mpm = size;
	float frame = 0;
	if (border == B_PLAIN_BORDER)
		frame = 1;
	else if (border != B_NO_BORDER)
		frame = 2;
	leftinset = frame;
	topinset = frame;
	rightinset = frame + (vertical ? B_V_SCROLL_BAR_WIDTH : 0);
	bottominset = frame + (horizontal ? B_H_SCROLL_BAR_HEIGHT : 0);
}

MScrollView::~MScrollView()
{
}

status_t
MScrollView::Archive(BMessage* archive, bool deep) const
{
	return BScrollView::Archive(archive, deep);
}

minimax
MScrollView::layoutprefs()
{
	minimax inner;
	if (kid != NULL)
		inner = kid->layoutprefs();
	mpm.mini.x = inner.mini.x + leftinset + rightinset;
	mpm.mini.y = inner.mini.y + topinset + bottominset;
	mpm.maxi.x = inner.maxi.x + leftinset + rightinset;
	mpm.maxi.y = inner.maxi.y + topinset + bottominset;
	mpm.weight = inner.weight > 0 ? inner.weight : 1;
	if (ct_mpm.mini.x > mpm.mini.x)
		mpm.mini.x = ct_mpm.mini.x;
	if (ct_mpm.mini.y > mpm.mini.y)
		mpm.mini.y = ct_mpm.mini.y;
	if (mpm.maxi.x < mpm.mini.x)
		mpm.maxi.x = mpm.mini.x;
	if (mpm.maxi.y < mpm.mini.y)
		mpm.maxi.y = mpm.mini.y;
	return mpm;
}

BRect
MScrollView::layout(BRect rect)
{
	place(this, rect);
	if (kid != NULL) {
		BRect inner = Bounds();
		inner.left += leftinset;
		inner.top += topinset;
		inner.right -= rightinset;
		inner.bottom -= bottominset;
		if (inner.right < inner.left)
			inner.right = inner.left;
		if (inner.bottom < inner.top)
			inner.bottom = inner.top;
		kid->layout(inner);
	}
	return Frame();
}

void
MScrollView::AttachedToWindow()
{
	BScrollView::AttachedToWindow();
}

void
MScrollView::DetachedFromWindow()
{
	BScrollView::DetachedFromWindow();
}

MMenuBar::MMenuBar(menu_layout layout, bool resizeToFit)
	:
	BMenuBar(BRect(0, 0, 10, 18), "menubar",
		B_FOLLOW_LEFT_RIGHT | B_FOLLOW_TOP, layout, resizeToFit)
{
}

MMenuBar::~MMenuBar()
{
}

status_t
MMenuBar::Archive(BMessage* archive, bool deep) const
{
	return BMenuBar::Archive(archive, deep);
}

minimax
MMenuBar::layoutprefs()
{
	float width = 32;
	float height = line_height();
	mpm.mini.x = width;
	mpm.maxi.x = width + 10000;
	mpm.mini.y = height;
	mpm.maxi.y = height;
	mpm.weight = 1;
	return mpm;
}

BRect
MMenuBar::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}

void
MMenuBar::reloadfont(BFont** fonts)
{
	MView::reloadfont(fonts);
}

void
MMenuBar::AttachedToWindow()
{
	BMenuBar::AttachedToWindow();
}

void
MMenuBar::DetachedFromWindow()
{
	BMenuBar::DetachedFromWindow();
}

void MMenuBar::_expansionmmenubar1() {}
void MMenuBar::_expansionmmenubar2() {}

MStringView::MStringView(const char* label, alignment align, minimax size)
	:
	BStringView(BRect(0, 0, 10, 10), "label", label != NULL ? label : "")
{
	ct_mpm = size;
	SetAlignment(align);
}

MStringView::~MStringView()
{
}

status_t
MStringView::Archive(BMessage* archive, bool deep) const
{
	return BStringView::Archive(archive, deep);
}

minimax
MStringView::layoutprefs()
{
	mpm = ct_mpm;
	const char* text = Text();
	float width = 4.0f + (text != NULL ? StringWidth(text) : 0);
	float height = line_height();
	if (mpm.mini.x < width)
		mpm.mini.x = width;
	if (mpm.mini.y < height)
		mpm.mini.y = height;
	if (mpm.maxi.x < mpm.mini.x)
		mpm.maxi.x = mpm.mini.x;
	if (mpm.maxi.y < mpm.mini.y)
		mpm.maxi.y = mpm.mini.y;
	return mpm;
}

BRect
MStringView::layout(BRect rect)
{
	place(this, rect);
	return Frame();
}

void
MStringView::AttachedToWindow()
{
	BStringView::AttachedToWindow();
}

void
MStringView::DetachedFromWindow()
{
	BStringView::DetachedFromWindow();
}

SpinButton::SpinButton(const char* label, spinmode spinMode, BHandler* handler)
	:
	BControl("spin", label != NULL ? label : "", new BMessage(M_SPIN_TICK),
		B_WILL_DRAW | B_NAVIGABLE)
{
	mode = spinMode;
	target = handler;
	tb1 = NULL;
	tb2 = NULL;
	tv = NULL;
	height = 0;
	lx = 0;
	ly = 0;
	if (handler != NULL)
		SetTarget(handler);
	BRect frame(0, 0, 70, 18);
	BTextView* field = new BTextView(frame, "value", BRect(2, 2, 68, 16),
		B_FOLLOW_NONE, B_WILL_DRAW | B_NAVIGABLE);
	field->SetText(mode == SPIN_INTEGER ? "0" : "0");
	AddChild(field);
	SetValue(0);
}

SpinButton::~SpinButton()
{
}

void
SpinButton::reloadfont(BFont** fonts)
{
	MView::reloadfont(fonts);
}

minimax
SpinButton::layoutprefs()
{
	mpm = fixed_line(LabelWidth() + 70.0f, 1);
	return mpm;
}

BRect
SpinButton::layout(BRect rect)
{
	place(this, rect);
	float divider = labelwidth > 0 ? labelwidth : LabelWidth();
	BView* field = ChildAt(0);
	if (field != NULL) {
		float width = Bounds().Width() - divider;
		if (width < 24)
			width = 24;
		float height = Bounds().Height();
		if (height < 1)
			height = 1;
		field->MoveTo(divider, 0);
		field->ResizeTo(width, height);
	}
	return Frame();
}

float
SpinButton::LabelWidth()
{
	const char* text = Label();
	if (text == NULL || text[0] == '\0')
		return 0;
	return StringWidth(text) + 6.0f;
}

void
SpinButton::AllAttached()
{
	BControl::AllAttached();
}

void
SpinButton::DetachedFromWindow()
{
	BControl::DetachedFromWindow();
}

void
SpinButton::Draw(BRect update)
{
	BControl::Draw(update);
	const char* text = Label();
	if (text == NULL || text[0] == '\0')
		return;
	font_height fontHeight;
	GetFontHeight(&fontHeight);
	SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	float y = (Bounds().Height() + fontHeight.ascent - fontHeight.descent) / 2.0f;
	DrawString(text, BPoint(2, y));
}

void
SpinButton::MessageReceived(BMessage* message)
{
	BControl::MessageReceived(message);
}

void
SpinButton::SetEnabled(bool enabled)
{
	BControl::SetEnabled(enabled);
	BTextView* field = dynamic_cast<BTextView*>(ChildAt(0));
	if (field != NULL)
		field->MakeEditable(enabled);
}

void
SpinButton::SetValue(int32 value)
{
	BControl::SetValue(value);
	BTextView* field = dynamic_cast<BTextView*>(ChildAt(0));
	if (field == NULL)
		return;
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%" B_PRId32, value);
	if (strcmp(field->Text(), buffer) != 0)
		field->SetText(buffer);
}

void
SpinButton::SetValue(double value)
{
	BTextView* field = dynamic_cast<BTextView*>(ChildAt(0));
	if (field != NULL) {
		char buffer[64];
		snprintf(buffer, sizeof(buffer), "%g", value);
		if (strcmp(field->Text(), buffer) != 0)
			field->SetText(buffer);
	}
	BControl::SetValue((int32)value);
}
