#include "HGroup.h"
#include "LayeredGroup.h"
#include "MBorder.h"
#include "VGroup.h"

#include <Font.h>
#include <InterfaceDefs.h>

#include <cstdarg>

// minimax values are pixel counts. BRect::Width() is one less than the
// pixel count, and BView::ResizeTo() takes that Width() value. A child
// given `pixels` along an axis gets a rect whose Width()/Height() is
// pixels - 1, then the cursor advances by `pixels`.

static void
add_children(BView* parent, MView* first, va_list args)
{
	for (MView* kid = first; kid != NULL; kid = va_arg(args, MView*)) {
		BView* view = dynamic_cast<BView*>(kid);
		if (view != NULL)
			parent->AddChild(view);
	}
}

static float
axis_min(const minimax& size, bool horizontal)
{
	return horizontal ? size.mini.x : size.mini.y;
}

static float
axis_max(const minimax& size, bool horizontal)
{
	return horizontal ? size.maxi.x : size.maxi.y;
}

static bool
grows(const MView* view, bool horizontal)
{
	if (view->mpm.weight <= 0)
		return false;
	if (horizontal && (view->flags & M_NO_X_LEFTOVERS))
		return false;
	if (!horizontal && (view->flags & M_NO_Y_LEFTOVERS))
		return false;
	return true;
}

// A maximum at or above this is "fill the window", not a content size.
// Springs, scroll views, and the canvas use 1000..10000. A real control
// cap in this UI (an icon, a swatch row, the color field at 259) stays under it.
static const float kUnlimited = 10000.0f;
static const float kContentMax = 1000.0f;

static bool
is_content_max(float value)
{
	return value > 0.0f && value < kContentMax;
}

static float
grow_cap(const MView* view, bool horizontal)
{
	float cap = axis_max(view->mpm, horizontal);
	float minv = axis_min(view->mpm, horizontal);
	if (cap < minv)
		cap = minv;
	if (cap < 1.0f)
		cap = 1.0f;
	return cap;
}

static float
group_weight(const minimax& ctor)
{
	// Plain groups keep the MView default of 1. A negative weight was an
	// internal "sum the children" sentinel; child weights stay inside the group.
	if (ctor.weight < 0.0f)
		return 1.0f;
	return ctor.weight;
}

static void
limit_axis(float ctMin, float ctMax, float* minv, float* maxv)
{
	if (ctMin > *minv)
		*minv = ctMin;
	// A positive constructor maximum is a real cap, including the default
	// 10000. Zero or negative means "no cap" (WonderBrush passes -1).
	if (ctMax > 0.0f && ctMax < *maxv)
		*maxv = ctMax;
	if (*maxv < *minv)
		*maxv = *minv;
}

static float
primary_cap(float minv, float maxv)
{
	if (maxv >= kContentMax)
		return kUnlimited;
	if (maxv < minv)
		maxv = minv;
	if (maxv < 0.0f)
		maxv = 0.0f;
	return maxv;
}

static void
layout_children(BView* parent, BRect rect, bool horizontal)
{
	const int32 count = parent->CountChildren();
	if (count <= 0)
		return;

	struct Item {
		MView* view;
		float pixels;
	};
	Item items[256];
	int32 used = 0;
	float sumMin = 0;

	for (int32 i = 0; i < count && used < 256; i++) {
		MView* view = dynamic_cast<MView*>(parent->ChildAt(i));
		if (view == NULL)
			continue;
		view->layoutprefs();
		items[used].view = view;
		items[used].pixels = axis_min(view->mpm, horizontal);
		if (items[used].pixels < 0)
			items[used].pixels = 0;
		sumMin += items[used].pixels;
		used++;
	}

	float available = (horizontal ? rect.Width() : rect.Height()) + 1.0f;
	if (available < 1.0f)
		available = 1.0f;
	float extra = available - sumMin;
	if (extra < 0)
		extra = 0;

	for (int pass = 0; pass < 8 && extra > 0.5f; pass++) {
		float weight = 0;
		for (int32 i = 0; i < used; i++) {
			MView* view = items[i].view;
			if (!grows(view, horizontal))
				continue;
			if (items[i].pixels + 0.5f >= grow_cap(view, horizontal))
				continue;
			weight += view->mpm.weight;
		}
		if (weight <= 0)
			break;
		float consumed = 0;
		for (int32 i = 0; i < used; i++) {
			MView* view = items[i].view;
			if (!grows(view, horizontal))
				continue;
			float room = grow_cap(view, horizontal) - items[i].pixels;
			if (room <= 0)
				continue;
			float share = extra * (view->mpm.weight / weight);
			if (share > room)
				share = room;
			items[i].pixels += share;
			consumed += share;
		}
		if (consumed < 0.5f)
			break;
		extra -= consumed;
	}

	// Weight 0 refuses a share while a sibling can still grow. Once every
	// weighted sibling is at its cap, a group flagged to fill (the sidebar)
	// takes what is left so its lists use the column.
	for (int pass = 0; pass < 8 && extra > 0.5f; pass++) {
		float weight = 0;
		for (int32 i = 0; i < used; i++) {
			MView* view = items[i].view;
			if (view->mpm.weight > 0.0f)
				continue;
			if ((view->flags & M_USE_FULL_SIZE) == 0)
				continue;
			if (items[i].pixels + 0.5f >= grow_cap(view, horizontal))
				continue;
			weight += 1.0f;
		}
		if (weight <= 0.0f)
			break;
		float consumed = 0;
		for (int32 i = 0; i < used; i++) {
			MView* view = items[i].view;
			if (view->mpm.weight > 0.0f)
				continue;
			if ((view->flags & M_USE_FULL_SIZE) == 0)
				continue;
			float room = grow_cap(view, horizontal) - items[i].pixels;
			if (room <= 0.0f)
				continue;
			float share = extra * (1.0f / weight);
			if (share > room)
				share = room;
			items[i].pixels += share;
			consumed += share;
		}
		if (consumed < 0.5f)
			break;
		extra -= consumed;
	}

	float cross = (horizontal ? rect.Height() : rect.Width()) + 1.0f;
	if (cross < 1.0f)
		cross = 1.0f;
	float cursor = horizontal ? rect.left : rect.top;

	for (int32 i = 0; i < used; i++) {
		MView* view = items[i].view;
		float pixels = items[i].pixels;
		if (pixels < 1.0f)
			pixels = 0;
		float crossPixels = cross;
		float crossCap = grow_cap(view, !horizontal);
		if (crossCap < crossPixels)
			crossPixels = crossCap;
		float crossMin = axis_min(view->mpm, !horizontal);
		if (crossMin < 0.0f)
			crossMin = 0.0f;
		if (crossPixels < crossMin)
			crossPixels = crossMin;
		if (crossPixels < 1.0f)
			crossPixels = 1.0f;

		BRect child;
		if (horizontal) {
			float right = pixels > 0 ? cursor + pixels - 1.0f : cursor;
			child.Set(cursor, rect.top, right, rect.top + crossPixels - 1.0f);
		} else {
			float bottom = pixels > 0 ? cursor + pixels - 1.0f : cursor;
			child.Set(rect.left, cursor, rect.left + crossPixels - 1.0f, bottom);
		}
		view->layout(child);
		cursor += pixels;
	}
}

static void
init_group(BView* view)
{
	view->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	MView* mview = dynamic_cast<MView*>(view);
	if (mview == NULL)
		return;
	mview->flags |= M_USE_FULL_SIZE;
}

static uint32
group_flags()
{
	return B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE;
}

HGroup::HGroup(MView* kid, ...)
	:
	BView(BRect(0, 0, 0, 0), "hgroup", B_FOLLOW_ALL, group_flags())
{
	init_group(this);
	size = NULL;
	totalweight = 0;
	numkids = 0;
	childorder = NULL;
	mkid = NULL;
	totalminx = 0;
	totalmaxx = 0;
	lastrect = NULL;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
}

HGroup::HGroup(minimax sizeLimit, MView* kid, ...)
	:
	BView(BRect(0, 0, 0, 0), "hgroup", B_FOLLOW_ALL, group_flags())
{
	init_group(this);
	ct_mpm = sizeLimit;
	size = NULL;
	totalweight = 0;
	numkids = 0;
	childorder = NULL;
	mkid = NULL;
	totalminx = 0;
	totalmaxx = 0;
	lastrect = NULL;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
}

HGroup::~HGroup()
{
}

status_t
HGroup::Archive(BMessage* archive, bool deep) const
{
	return BView::Archive(archive, deep);
}

minimax
HGroup::layoutprefs()
{
	float minx = 0;
	float miny = 0;
	float maxx = 0;
	float maxy = 0;
	numkids = 0;
	for (int32 i = 0; i < CountChildren(); i++) {
		MView* child = dynamic_cast<MView*>(ChildAt(i));
		if (child == NULL)
			continue;
		minimax one = child->layoutprefs();
		float childMinX = one.mini.x > 0.0f ? one.mini.x : 0.0f;
		minx += childMinX;
		if (maxx < kUnlimited) {
			maxx += primary_cap(one.mini.x, one.maxi.x);
			if (maxx > kUnlimited)
				maxx = kUnlimited;
		}
		if (one.mini.y > miny)
			miny = one.mini.y;
		numkids++;
	}
	// The row is as tall as its tallest child wants to be at rest. A child's
	// maximum is room it can use, not a request to stretch the row. The color
	// field's max of 259 was making the toolbar a tall empty band.
	maxy = miny;
	if (numkids == 0) {
		minx = ct_mpm.mini.x;
		miny = ct_mpm.mini.y;
		maxx = ct_mpm.maxi.x;
		maxy = ct_mpm.maxi.y;
	}
	limit_axis(ct_mpm.mini.x, ct_mpm.maxi.x, &minx, &maxx);
	limit_axis(ct_mpm.mini.y, ct_mpm.maxi.y, &miny, &maxy);
	mpm.mini.x = minx;
	mpm.mini.y = miny;
	mpm.maxi.x = maxx;
	mpm.maxi.y = maxy;
	mpm.weight = group_weight(ct_mpm);
	totalminx = minx;
	totalmaxx = maxx;
	totalweight = mpm.weight;
	return mpm;
}

BRect
HGroup::layout(BRect rect)
{
	MoveTo(rect.LeftTop());
	ResizeTo(rect.Width(), rect.Height());
	layout_children(this, Bounds(), true);
	return Frame();
}

void
HGroup::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (Parent() != NULL)
		SetViewColor(Parent()->ViewColor());
}

void
HGroup::DetachedFromWindow()
{
	BView::DetachedFromWindow();
}

void
HGroup::MouseDown(BPoint where)
{
	BView::MouseDown(where);
}

void HGroup::_expansionhgroup1() {}
void HGroup::_expansionhgroup2() {}
void HGroup::_expansionhgroup3() {}

VGroup::VGroup(MView* kid, ...)
	:
	BView(BRect(0, 0, 0, 0), "vgroup", B_FOLLOW_ALL, group_flags())
{
	init_group(this);
	size = NULL;
	totalweight = 0;
	numkids = 0;
	childorder = NULL;
	mkid = NULL;
	totalminy = 0;
	totalmaxy = 0;
	lastrect = NULL;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
}

VGroup::VGroup(minimax sizeLimit, MView* kid, ...)
	:
	BView(BRect(0, 0, 0, 0), "vgroup", B_FOLLOW_ALL, group_flags())
{
	init_group(this);
	ct_mpm = sizeLimit;
	size = NULL;
	totalweight = 0;
	numkids = 0;
	childorder = NULL;
	mkid = NULL;
	totalminy = 0;
	totalmaxy = 0;
	lastrect = NULL;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
}

VGroup::~VGroup()
{
}

status_t
VGroup::Archive(BMessage* archive, bool deep) const
{
	return BView::Archive(archive, deep);
}

minimax
VGroup::layoutprefs()
{
	float minx = 0;
	float miny = 0;
	float maxx = 0;
	float maxy = 0;
	bool widthCapped = false;
	numkids = 0;
	for (int32 i = 0; i < CountChildren(); i++) {
		MView* child = dynamic_cast<MView*>(ChildAt(i));
		if (child == NULL)
			continue;
		minimax one = child->layoutprefs();
		float childMinY = one.mini.y > 0.0f ? one.mini.y : 0.0f;
		miny += childMinY;
		if (maxy < kUnlimited) {
			maxy += primary_cap(one.mini.y, one.maxi.y);
			if (maxy > kUnlimited)
				maxy = kUnlimited;
		}
		if (one.mini.x > minx)
			minx = one.mini.x;
		// A fixed-width child (the icon row) caps the column. A child that
		// can grow to the window does not, so the canvas column still widens.
		if (is_content_max(one.maxi.x) && one.maxi.x >= one.mini.x) {
			if (!widthCapped || one.maxi.x < maxx)
				maxx = one.maxi.x;
			widthCapped = true;
		}
		numkids++;
	}
	if (!widthCapped)
		maxx = kUnlimited;
	if (numkids == 0) {
		minx = ct_mpm.mini.x;
		miny = ct_mpm.mini.y;
		maxx = ct_mpm.maxi.x;
		maxy = ct_mpm.maxi.y;
	}
	limit_axis(ct_mpm.mini.x, ct_mpm.maxi.x, &minx, &maxx);
	limit_axis(ct_mpm.mini.y, ct_mpm.maxi.y, &miny, &maxy);
	mpm.mini.x = minx;
	mpm.mini.y = miny;
	mpm.maxi.x = maxx;
	mpm.maxi.y = maxy;
	mpm.weight = group_weight(ct_mpm);
	totalminy = miny;
	totalmaxy = maxy;
	totalweight = mpm.weight;
	return mpm;
}

BRect
VGroup::layout(BRect rect)
{
	MoveTo(rect.LeftTop());
	ResizeTo(rect.Width(), rect.Height());
	layout_children(this, Bounds(), false);
	return Frame();
}

void
VGroup::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (Parent() != NULL)
		SetViewColor(Parent()->ViewColor());
}

void
VGroup::DetachedFromWindow()
{
	BView::DetachedFromWindow();
}

void
VGroup::MouseDown(BPoint where)
{
	BView::MouseDown(where);
}

void VGroup::_expansionvgroup1() {}
void VGroup::_expansionvgroup2() {}
void VGroup::_expansionvgroup3() {}

LayeredGroup::LayeredGroup(MView* kid, ...)
	:
	BControl("layered", NULL, NULL, B_WILL_DRAW)
{
	init_group(this);
	numkids = 0;
	activekid = 0;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
	numkids = CountChildren();
}

LayeredGroup::LayeredGroup(minimax sizeLimit, MView* kid, ...)
	:
	BControl("layered", NULL, NULL, B_WILL_DRAW)
{
	init_group(this);
	ct_mpm = sizeLimit;
	numkids = 0;
	activekid = 0;
	va_list args;
	va_start(args, kid);
	add_children(this, kid, args);
	va_end(args);
	numkids = CountChildren();
}

LayeredGroup::~LayeredGroup()
{
}

status_t
LayeredGroup::Archive(BMessage* archive, bool deep) const
{
	return BControl::Archive(archive, deep);
}

static void
stack_axis(float childMin, float childMax, float* minv, float* maxv, bool* pinned)
{
	if (childMin > *minv)
		*minv = childMin;
	if (is_content_max(childMax) && childMax >= childMin) {
		if (!*pinned || childMax > *maxv)
			*maxv = childMax;
		*pinned = true;
	}
}

minimax
LayeredGroup::layoutprefs()
{
	float minx = 0;
	float miny = 0;
	float maxx = 0;
	float maxy = 0;
	bool pinnedX = false;
	bool pinnedY = false;
	int32 kids = 0;
	for (int32 i = 0; i < CountChildren(); i++) {
		MView* child = dynamic_cast<MView*>(ChildAt(i));
		if (child == NULL)
			continue;
		minimax one = child->layoutprefs();
		stack_axis(one.mini.x, one.maxi.x, &minx, &maxx, &pinnedX);
		stack_axis(one.mini.y, one.maxi.y, &miny, &maxy, &pinnedY);
		kids++;
	}
	if (!pinnedX)
		maxx = kUnlimited;
	if (!pinnedY)
		maxy = kUnlimited;
	if (kids == 0) {
		minx = ct_mpm.mini.x;
		miny = ct_mpm.mini.y;
		maxx = ct_mpm.maxi.x;
		maxy = ct_mpm.maxi.y;
	}
	limit_axis(ct_mpm.mini.x, ct_mpm.maxi.x, &minx, &maxx);
	limit_axis(ct_mpm.mini.y, ct_mpm.maxi.y, &miny, &maxy);
	mpm.mini.x = minx;
	mpm.mini.y = miny;
	mpm.maxi.x = maxx;
	mpm.maxi.y = maxy;
	mpm.weight = group_weight(ct_mpm);
	numkids = CountChildren();
	return mpm;
}

BRect
LayeredGroup::layout(BRect rect)
{
	MoveTo(rect.LeftTop());
	ResizeTo(rect.Width(), rect.Height());
	ActivateLayer(activekid);
	return Frame();
}

void
LayeredGroup::ActivateLayer(int index)
{
	if (index < 0)
		index = 0;
	activekid = index;
	BRect bounds = Bounds();
	for (int32 i = 0; i < CountChildren(); i++) {
		BView* child = ChildAt(i);
		// IsHidden() with no argument is true while the window itself is
		// hidden. The first layout runs from Show() before the window is
		// mapped, so that check never hid the other tool panels and one
		// extra Show() pushed the active panel's show count negative.
		// IsHidden(child) reports only this view's own show count.
		bool covered = child->IsHidden(child);
		if (i == index) {
			if (covered)
				child->Show();
			MView* view = dynamic_cast<MView*>(child);
			if (view != NULL) {
				float width = bounds.Width() + 1.0f;
				float height = bounds.Height() + 1.0f;
				float capW = grow_cap(view, true);
				float capH = grow_cap(view, false);
				if (width > capW)
					width = capW;
				if (height > capH)
					height = capH;
				if (width < 1.0f)
					width = 1.0f;
				if (height < 1.0f)
					height = 1.0f;
				view->layout(BRect(0, 0, width - 1.0f, height - 1.0f));
			}
		} else if (!covered) {
			child->Hide();
		}
	}
}

void
LayeredGroup::MessageReceived(BMessage* message)
{
	if (message->what == M_ACTIVATE_LAYER) {
		int32 index = 0;
		if (message->FindInt32("index", &index) == B_OK
			|| message->FindInt32("layer", &index) == B_OK)
			ActivateLayer(index);
		return;
	}
	BControl::MessageReceived(message);
}

void
LayeredGroup::AttachedToWindow()
{
	BControl::AttachedToWindow();
	if (Parent() != NULL)
		SetViewColor(Parent()->ViewColor());
}

void
LayeredGroup::DetachedFromWindow()
{
	BControl::DetachedFromWindow();
}

void LayeredGroup::_expansionlayeredgroup1() {}
void LayeredGroup::_expansionlayeredgroup2() {}

static float
border_pad(ulong border, ulong spacing, bool top, const char* label)
{
	float pad = (float)spacing;
	if (border != M_NO_BORDER)
		pad += 2.0f;
	if (top && border == M_LABELED_BORDER && label != NULL && label[0] != 0
		&& be_plain_font != NULL)
		pad += be_plain_font->Size() + 2.0f;
	return pad;
}

MBorder::MBorder(ulong border, ulong spacing, char* name, MView* kid)
	:
	BView(BRect(0, 0, 10, 10), name != NULL ? name : "border",
		B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE)
{
	init_group(this);
	bordertype = border;
	extraspacing = spacing;
	extralabelspacing = 0;
	label = NULL;
	truncatedlabel = NULL;
	highlightcolors = NULL;
	highlightmode = 0;
	cycler = -1;
	if (kid != NULL) {
		BView* view = dynamic_cast<BView*>(kid);
		if (view != NULL)
			AddChild(view);
	}
}

MBorder::~MBorder()
{
}

status_t
MBorder::Archive(BMessage* archive, bool deep) const
{
	return BView::Archive(archive, deep);
}

minimax
MBorder::layoutprefs()
{
	float left = border_pad(bordertype, extraspacing, false, Name());
	float top = border_pad(bordertype, extraspacing, true, Name());
	float minx = left + left;
	float miny = top + left;
	float maxx = minx;
	float maxy = miny;
	float weight = ct_mpm.weight;
	if (CountChildren() > 0) {
		MView* child = dynamic_cast<MView*>(ChildAt(0));
		if (child != NULL) {
			minimax one = child->layoutprefs();
			minx = one.mini.x + left + left;
			miny = one.mini.y + top + left;
			maxx = one.maxi.x + left + left;
			maxy = one.maxi.y + top + left;
			weight = one.weight;
		}
	}
	mpm.mini.x = minx;
	mpm.mini.y = miny;
	mpm.maxi.x = maxx < minx ? minx : maxx;
	mpm.maxi.y = maxy < miny ? miny : maxy;
	mpm.weight = weight;
	return mpm;
}

BRect
MBorder::layout(BRect rect)
{
	MoveTo(rect.LeftTop());
	ResizeTo(rect.Width(), rect.Height());
	if (CountChildren() > 0) {
		MView* child = dynamic_cast<MView*>(ChildAt(0));
		if (child != NULL) {
			float left = border_pad(bordertype, extraspacing, false, Name());
			float top = border_pad(bordertype, extraspacing, true, Name());
			BRect inner = Bounds();
			inner.left += left;
			inner.top += top;
			inner.right -= left;
			inner.bottom -= left;
			if (inner.right < inner.left)
				inner.right = inner.left;
			if (inner.bottom < inner.top)
				inner.bottom = inner.top;
			float width = inner.Width() + 1.0f;
			float height = inner.Height() + 1.0f;
			float capW = grow_cap(child, true);
			float capH = grow_cap(child, false);
			if (width > capW)
				width = capW;
			if (height > capH)
				height = capH;
			if (width < 1.0f)
				width = 1.0f;
			if (height < 1.0f)
				height = 1.0f;
			inner.right = inner.left + width - 1.0f;
			inner.bottom = inner.top + height - 1.0f;
			child->layout(inner);
		}
	}
	return Frame();
}

void
MBorder::Draw(BRect update)
{
	BView::Draw(update);
	if (bordertype == M_NO_BORDER)
		return;
	BRect bounds = Bounds();
	rgb_color hi = HI_COLOR;
	rgb_color lo = LOW_COLOR;
	if (bordertype == M_DEPRESSED_BORDER) {
		rgb_color swap = hi;
		hi = lo;
		lo = swap;
	}
	SetHighColor(hi);
	StrokeLine(bounds.LeftTop(), bounds.RightTop());
	StrokeLine(bounds.LeftTop(), bounds.LeftBottom());
	SetHighColor(lo);
	StrokeLine(bounds.RightTop(), bounds.RightBottom());
	StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
	if (bordertype == M_LABELED_BORDER && Name() != NULL) {
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		DrawString(Name(), BPoint(bounds.left + 6, bounds.top + 12));
	}
}

void
MBorder::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (Parent() != NULL)
		SetViewColor(Parent()->ViewColor());
}

void
MBorder::DetachedFromWindow()
{
	BView::DetachedFromWindow();
}

void
MBorder::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
}

void MBorder::_expansionmborder1() {}
void MBorder::_expansionmborder2() {}
