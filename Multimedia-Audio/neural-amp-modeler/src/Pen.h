// Draws in the dots of a window of the first size, however large the window is.

#pragma once

#include <Font.h>
#include <GradientLinear.h>
#include <View.h>

#include <cmath>
#include <string>
#include <vector>

class Pen {
public:
	Pen(BView* view, float scale)
		:
		fView(view),
		fScale(scale)
	{
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	}

	void Color(rgb_color color) { fView->SetHighColor(color); }
	void Size(float size) { fView->SetPenSize(size * fScale); }

	void Fill(BRect box, float round = 0)
	{
		if (round > 0)
			fView->FillRoundRect(To(box), round * fScale, round * fScale);
		else
			fView->FillRect(To(box));
	}
	void Stroke(BRect box, float round = 0)
	{
		fView->StrokeRoundRect(To(box), round * fScale, round * fScale);
	}
	void Line(float x1, float y1, float x2, float y2)
	{
		// Straight ones between two pixels would get soft edges.
		fView->StrokeLine(Whole(BPoint(x1, y1)), Whole(BPoint(x2, y2)));
	}
	void Disc(BPoint at, float radius)
	{
		fView->FillEllipse(To(at), radius * fScale, radius * fScale);
	}
	void Disc(BPoint at, float radius, rgb_color top, rgb_color bottom)
	{
		BGradientLinear shade(To(BPoint(at.x, at.y - radius)),
			To(BPoint(at.x, at.y + radius)));
		shade.AddColor(top, 0);
		shade.AddColor(bottom, 255);
		fView->FillEllipse(To(at), radius * fScale, radius * fScale, shade);
	}
	void Ring(BPoint at, float radius)
	{
		fView->StrokeEllipse(To(at), radius * fScale, radius * fScale);
	}
	void Arc(BPoint at, float radius, float from, float span)
	{
		fView->StrokeArc(To(at), radius * fScale, radius * fScale, from, span);
	}
	void Triangle(BPoint a, BPoint b, BPoint c)
	{
		fView->FillTriangle(To(a), To(b), To(c));
	}
	void Shape(std::vector<BPoint> points, bool fill)
	{
		for (BPoint& point : points)
			point = To(point);
		if (fill)
			fView->FillPolygon(points.data(), (int32)points.size());
		else
			fView->StrokePolygon(points.data(), (int32)points.size(), false);
	}

	// Smaller when it does not fit in the width.
	void Text(const std::string& text, float x, float y, float size, rgb_color color,
		alignment side = B_ALIGN_CENTER, float width = 2000, bool bold = false)
	{
		SetFont(size, bold);
		float wide = fView->StringWidth(text.c_str());
		if (wide > width * fScale) {
			SetFont(size * width * fScale / wide, bold);
			wide = fView->StringWidth(text.c_str());
		}
		x *= fScale;
		if (side == B_ALIGN_CENTER)
			x -= wide / 2;
		else if (side == B_ALIGN_RIGHT)
			x -= wide;
		fView->SetHighColor(color);
		fView->DrawString(text.c_str(), BPoint(roundf(x), roundf(y * fScale)));
	}

private:
	BPoint To(BPoint at) const { return BPoint(at.x * fScale, at.y * fScale); }
	BPoint Whole(BPoint at) const
	{
		return BPoint(roundf(at.x * fScale), roundf(at.y * fScale));
	}
	BRect To(BRect box) const
	{
		return BRect(Whole(box.LeftTop()), Whole(box.RightBottom()));
	}
	void SetFont(float size, bool bold)
	{
		BFont font(bold ? be_bold_font : be_plain_font);
		font.SetSize(size * fScale);
		fView->SetFont(&font);
	}

	BView*	fView;
	float	fScale;
};
