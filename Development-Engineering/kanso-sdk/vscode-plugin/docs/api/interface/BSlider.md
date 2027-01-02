# BSlider

- Header: `<Slider.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A slider is a `BControl` whose value is an integer in a range. The thumb sits on a bar. A horizontal slider grows to the right as the value rises. A vertical slider grows upward: the minimum is at the bottom.

The message passed to a constructor is the control's invocation message. The control deletes it. Dragging and the arrow keys send a separate modification message while the value is changing, then the invocation message once when the gesture ends, if the thumb moved. `SetValue()` does not send either message.

## Methods

### Constructor

```cpp
BSlider(BRect frame, const char* name, const char* label,
	BMessage* message, int32 minValue, int32 maxValue,
	thumb_style thumbType = B_BLOCK_THUMB,
	uint32 resizingMode = B_FOLLOW_LEFT_TOP,
	uint32 flags = B_NAVIGABLE | B_WILL_DRAW | B_FRAME_EVENTS);
BSlider(BRect frame, const char* name, const char* label,
	BMessage* message, int32 minValue, int32 maxValue,
	orientation posture, thumb_style thumbType = B_BLOCK_THUMB,
	uint32 resizingMode = B_FOLLOW_LEFT_TOP,
	uint32 flags = B_NAVIGABLE | B_WILL_DRAW | B_FRAME_EVENTS);
BSlider(const char* name, const char* label, BMessage* message,
	int32 minValue, int32 maxValue, orientation posture,
	thumb_style thumbType = B_BLOCK_THUMB,
	uint32 flags = B_NAVIGABLE | B_WILL_DRAW | B_FRAME_EVENTS);
BSlider(BMessage* archive);
```

The first form is horizontal. The second takes `posture` (`B_HORIZONTAL` or `B_VERTICAL`). The third is the same without a frame, for a layout. All three start the value at 0, clamped into the range, so a range that does not contain 0 starts on the nearer limit. The bar is 6 pixels thick. There are no hash marks, no limit labels, and no fill color. The bar color comes from the control look. The key step is 1. The snooze between samples in a synchronous drag is 20000 microseconds. `label` may be `NULL`.

The archive form restores what `Archive()` wrote. A missing hash-mark count becomes 11, not 0. A missing bar thickness becomes 6. A missing orientation is horizontal. A missing style is a block thumb. The control value itself is restored by `BControl` and is not clamped to the limits until `AttachedToWindow()`.

Source: `src/kanso/kits/interface/Slider.cpp:35`, `src/kanso/kits/interface/Slider.cpp:66`, `src/kanso/kits/interface/Slider.cpp:96`, `src/kanso/kits/interface/Slider.cpp:126`

### Destructor

```cpp
~BSlider();
```

Deletes the modification message and the copies of the limit labels and the status text. It does not delete the invocation message; `BControl` does that.

Source: `src/kanso/kits/interface/Slider.cpp:204`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* archive);
```

Returns a new slider when `archive` has class name `"BSlider"`. Otherwise `NULL`.

Source: `src/kanso/kits/interface/Slider.cpp:246`

### Archive

```cpp
virtual status_t Archive(BMessage* archive, bool deep = true) const;
```

Writes the control's own fields, then the modification message (if any), snooze, bar color, fill color (only when a fill is in use), limit labels, limits, key step, hash-mark count and place, thumb style, orientation, and bar thickness. The current value is included only when it is not 0, because that is what `BControl::Archive()` does. Returns the first error, or `B_OK`.

Source: `src/kanso/kits/interface/Slider.cpp:256`

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

For the layout size, alignment, height-for-width, layout, and icon codes, calls `BSlider`'s own method and ignores a subclass override of that method. Any other code goes to `BControl::Perform()`.

Source: `src/kanso/kits/interface/Slider.cpp:307`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

Calls the base, adopts the system colors, and resizes to the preferred size. Then clamps the value into the limits, places the thumb for that value, and refreshes the status text.

Source: `src/kanso/kits/interface/Slider.cpp:382`

### AllAttached

```cpp
virtual void AllAttached();
```

Calls the base. If the slider has no parent, sets the view color to `B_PANEL_BACKGROUND_COLOR`. A slider in a layout can be in that situation.

Source: `src/kanso/kits/interface/Slider.cpp:419`

### FrameResized

```cpp
virtual void FrameResized(float width, float height);
```

Calls the base, then invalidates the view. If the bounds' right or bottom is less than or equal to 0, it does not invalidate.

Source: `src/kanso/kits/interface/Slider.cpp:466`

### KeyDown

```cpp
virtual void KeyDown(const char* bytes, int32 numBytes);
```

Does nothing when the slider is disabled or hidden, and does not pass the key on. Left and down subtract `KeyIncrementValue()`. Right and up add it. Home jumps to the minimum, End to the maximum. The direction does not depend on orientation. The result is clamped. Other keys go to `BControl::KeyDown()`. A value that actually changes sends the modification message (see `SetModificationMessage()`). `numBytes` is not read.

Source: `src/kanso/kits/interface/Slider.cpp:492`

### KeyUp

```cpp
virtual void KeyUp(const char* bytes, int32 numBytes);
```

If the thumb's stored location differs from the location saved at the last `KeyDown` or at a click in the bar, calls `Invoke()`. It does not look at `bytes`, and it does not check `IsEnabled()`. After a drag the two locations stay different, so a later key-up invokes the control again.

Source: `src/kanso/kits/interface/Slider.cpp:537`

### MouseDown

```cpp
virtual void MouseDown(BPoint point);
```

Returns immediately when the slider is disabled. A click whose point lies in the bar or the thumb stores the current thumb location. The value is then taken from the mouse position `GetMouse()` reports, not only from `point`, and not only when the click hit the bar. A change of location sends the modification message.

When the window has `B_ASYNCHRONOUS_CONTROLS`, the slider starts tracking and asks for pointer events. Otherwise this method loops until the buttons are up. Each pass sleeps for `SnoozeAmount()` microseconds, on the thread that delivered the mouse-down, and sends the modification message when the value changes. If the location changed, it then calls `Invoke()`. `Window()` is used with no `NULL` check.

Source: `src/kanso/kits/interface/Slider.cpp:583`

### MouseUp

```cpp
virtual void MouseUp(BPoint point);
```

If the slider is tracking (the asynchronous path), calls `Invoke()` when the thumb location changed, then clears tracking. Otherwise calls `BControl::MouseUp()`. The synchronous path does not come here for the final invoke; `MouseDown()` already did it.

Source: `src/kanso/kits/interface/Slider.cpp:629`

### MouseMoved

```cpp
virtual void MouseMoved(BPoint point, uint32 transit,
	const BMessage* dragMessage);
```

While tracking, moves the value when the relevant coordinate changed and sends the modification message. Otherwise calls `BControl::MouseMoved()`.

Source: `src/kanso/kits/interface/Slider.cpp:642`

### SetLimitLabels

```cpp
virtual void SetLimitLabels(const char* minLabel, const char* maxLabel);
```

Copies the two strings and frees the previous copies. `NULL` clears a label. Invalidates the layout and the view. If `B_SUPPORTS_LAYOUT` is not set, also resizes to the preferred size.

Source: `src/kanso/kits/interface/Slider.cpp:672`

### MinLimitLabel

```cpp
const char* MinLimitLabel() const;
```

Returns the minimum label, or `NULL`. The slider owns the string.

Source: `src/kanso/kits/interface/Slider.cpp:693`

### MaxLimitLabel

```cpp
const char* MaxLimitLabel() const;
```

Returns the maximum label, or `NULL`. The slider owns the string.

Source: `src/kanso/kits/interface/Slider.cpp:700`

### SetValue

```cpp
virtual void SetValue(int32 value);
```

Clamps `value` to the limits. If it equals the current value, returns without moving the thumb or drawing. Otherwise stores it with `BControl::SetValueNoUpdate()`, so `BControl::SetValue()` is not used, and invalidates the old and new thumb (and the bar up to the thumb on the cross axis). A triangle thumb also invalidates a one-pixel rim and, when focused, the focus stroke. Then updates the status text. Sends no message.

Source: `src/kanso/kits/interface/Slider.cpp:707`

### ValueForPoint

```cpp
virtual int32 ValueForPoint(BPoint point) const;
```

Maps a view coordinate onto the range. Horizontal uses `point.x`. Vertical uses `point.y`, with the maximum at the top. The coordinate is clamped to the bar, inset by one pixel on each end. The result is rounded. If those two ends are the same coordinate, the formula divides by zero.

Source: `src/kanso/kits/interface/Slider.cpp:754`

### SetPosition

```cpp
virtual void SetPosition(float);
```

`position` of 0 or less is the minimum, 1 or more is the maximum. Between those, the value is `position` times the span, plus the minimum, truncated toward zero, then passed to `SetValue()`.

Source: `src/kanso/kits/interface/Slider.cpp:781`

### Position

```cpp
float Position() const;
```

Returns where the value sits in the range, from 0 at the minimum to 1 at the maximum. A range of 0 returns 0.

Source: `src/kanso/kits/interface/Slider.cpp:793`

### GetLimits

```cpp
void GetLimits(int32* minimum, int32* maximum) const;
```

Writes the limits. A `NULL` pointer is skipped.

Source: `src/kanso/kits/interface/Slider.cpp:811`

### Draw

```cpp
virtual void Draw(BRect updateRect);
```

Fills `updateRect`, except the bar, with the low color. Skips that fill when the view is transparent or the parent has `B_DRAW_ON_CHILDREN`. Then calls `DrawSlider()`.

Source: `src/kanso/kits/interface/Slider.cpp:825`

### DrawSlider

```cpp
virtual void DrawSlider();
```

Locks the looper and draws the bar, hash marks, thumb, focus mark, and status text, in that order. If the lock fails, including when the slider has no looper, nothing is drawn. Drawing from the window thread locks again on the same thread, which `BLooper::Lock()` allows.

Source: `src/kanso/kits/interface/Slider.cpp:856`

### DrawBar

```cpp
virtual void DrawBar();
```

Asks the control look to paint the bar. The color on the minimum side of the thumb is the fill color when one is in use, otherwise the bar color. The color on the maximum side is the bar color. The default look splits the bar that way. `OffscreenView()` is the view it draws into.

Source: `src/kanso/kits/interface/Slider.cpp:881`

### DrawHashMarks

```cpp
virtual void DrawHashMarks();
```

Returns at once when the place is `B_HASH_MARKS_NONE`. Otherwise asks the control look to draw `HashMarkCount()` marks in the hash-mark frame. The default look draws at least two marks.

Source: `src/kanso/kits/interface/Slider.cpp:896`

### DrawThumb

```cpp
virtual void DrawThumb();
```

Draws a block or a triangle, from `Style()`, into `OffscreenView()` at `ThumbFrame()`.

Source: `src/kanso/kits/interface/Slider.cpp:912`

### DrawFocusMark

```cpp
virtual void DrawFocusMark();
```

Does nothing when the slider is not focused. A block thumb gets a rectangle inset inside the thumb, in the keyboard-navigation color. A triangle gets a short stroke just outside the thumb, under it when horizontal and to its left when vertical.

Source: `src/kanso/kits/interface/Slider.cpp:922`

### DrawText

```cpp
virtual void DrawText();
```

Draws the control label, the status text from the last `UpdateTextChanged()`, and the limit labels. Horizontal: label and status share the top, minimum at the bottom left, maximum at the bottom right. Vertical: label, then maximum, centered at the top; minimum, then status, centered at the bottom.

Source: `src/kanso/kits/interface/Slider.cpp:954`

### UpdateText

```cpp
virtual const char* UpdateText() const;
```

Returns `NULL`. A subclass can return a status string for the current value. The base class copies that string in `UpdateTextChanged()` and does not keep this pointer. `NULL` means no status text.

Source: `src/kanso/kits/interface/Slider.cpp:1027`

### UpdateTextChanged

```cpp
void UpdateTextChanged();
```

Calls `UpdateText()`, replaces the stored status string, and invalidates the area of the old and new text. Also measures the status string at the maximum value. If that width changed, invalidates the layout.

Source: `src/kanso/kits/interface/Slider.cpp:1034`

### BarFrame

```cpp
virtual BRect BarFrame() const;
```

The bar rectangle. A block thumb insets the long axis by 8 pixels, a triangle by 7. The thickness is `BarThickness()`. Labels and the status text eat space on the cross axis, so the bar sits clear of them.

Source: `src/kanso/kits/interface/Slider.cpp:1086`

### HashMarksFrame

```cpp
virtual BRect HashMarksFrame() const;
```

`BarFrame()` expanded by 6 pixels on both sides of the cross axis.

Source: `src/kanso/kits/interface/Slider.cpp:1136`

### ThumbFrame

```cpp
virtual BRect ThumbFrame() const;
```

The thumb rectangle for the current `Position()`, not for the stored drag location. A horizontal block sets `right` to `left + 17` and `bottom` to `top + BarThickness() + 7`. A horizontal triangle sets `right` to `left + 12` and `bottom` to `top + 8`. The vertical styles swap those roles. `SetLimits()` can change `Position()` without invalidating, so this rectangle is only redrawn when something else draws the view.

Source: `src/kanso/kits/interface/Slider.cpp:1153`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

Fills the pointers from `PreferredSize()`. A `NULL` pointer is skipped. A horizontal slider reports a width no smaller than its current bounds. A vertical slider reports a height no smaller than its current bounds.

Source: `src/kanso/kits/interface/Slider.cpp:1215`

### SetModificationMessage

```cpp
virtual void SetModificationMessage(BMessage* message);
```

Replaces the message sent on each change while the user drags or holds a key. The slider deletes the previous message and takes ownership of this one. `NULL` clears it. Do not pass the pointer this method already holds.

When the message is `NULL`, `InvokeNotify()` still sends a message: `BInvoker::Invoke()` falls through to the invocation message. That send does not add `when`, `source`, `be:value`, or `be:sender`. The gesture then ends in `BControl::Invoke()`, which copies the invocation message and adds those fields. When a modification message is set, each change sends that message the same way, and the final `Invoke()` sends the invocation message.

Source: `src/kanso/kits/interface/Slider.cpp:1274`

### ModificationMessage

```cpp
BMessage* ModificationMessage() const;
```

Returns the modification message, or `NULL`. The slider owns it.

Source: `src/kanso/kits/interface/Slider.cpp:1282`

### SetSnoozeAmount

```cpp
virtual void SetSnoozeAmount(int32 microSeconds);
```

How long the synchronous drag sleeps between samples. Values below 10000 become 10000. Values above 1000000 become 1000000. The asynchronous path does not sleep here.

Source: `src/kanso/kits/interface/Slider.cpp:1289`

### SnoozeAmount

```cpp
int32 SnoozeAmount() const;
```

Returns the synchronous-drag sleep, in microseconds.

Source: `src/kanso/kits/interface/Slider.cpp:1301`

### SetKeyIncrementValue

```cpp
virtual void SetKeyIncrementValue(int32 value);
```

Sets the arrow-key step. The value is stored as given, including 0 or a negative number. It is not used for mouse drags.

Source: `src/kanso/kits/interface/Slider.cpp:1308`

### KeyIncrementValue

```cpp
int32 KeyIncrementValue() const;
```

Returns the arrow-key step stored by `SetKeyIncrementValue()`.

Source: `src/kanso/kits/interface/Slider.cpp:1315`

### SetHashMarkCount

```cpp
virtual void SetHashMarkCount(int32 count);
```

Stores `count` and invalidates. Does not change the place, and does not reject a count below 2. Marks are drawn only when `SetHashMarks()` is not `B_HASH_MARKS_NONE`. The default look then draws at least two.

Source: `src/kanso/kits/interface/Slider.cpp:1322`

### HashMarkCount

```cpp
int32 HashMarkCount() const;
```

Returns the stored count. A new slider has 0. One restored from an archive that omitted the count has 11.

Source: `src/kanso/kits/interface/Slider.cpp:1330`

### SetHashMarks

```cpp
virtual void SetHashMarks(hash_mark_location where);
```

`B_HASH_MARKS_NONE`, `B_HASH_MARKS_TOP` (also `B_HASH_MARKS_LEFT`), `B_HASH_MARKS_BOTTOM` (also `B_HASH_MARKS_RIGHT`), or `B_HASH_MARKS_BOTH`. Invalidates. Does not invalidate the layout, so the preferred size ignores the marks.

Source: `src/kanso/kits/interface/Slider.cpp:1337`

### HashMarks

```cpp
hash_mark_location HashMarks() const;
```

Returns where the hash marks are drawn.

Source: `src/kanso/kits/interface/Slider.cpp:1347`

### SetStyle

```cpp
virtual void SetStyle(thumb_style style);
```

`B_BLOCK_THUMB` or `B_TRIANGLE_THUMB`. Invalidates the layout and the view.

Source: `src/kanso/kits/interface/Slider.cpp:1354`

### Style

```cpp
thumb_style Style() const;
```

Returns the thumb style stored by the constructor or `SetStyle()`.

Source: `src/kanso/kits/interface/Slider.cpp:1363`

### SetBarColor

```cpp
virtual void SetBarColor(rgb_color color);
```

Sets the bar color and invalidates the bar. Does not invalidate the thumb.

Source: `src/kanso/kits/interface/Slider.cpp:1370`

### BarColor

```cpp
rgb_color BarColor() const;
```

Returns the bar color stored by the constructor or `SetBarColor()`.

Source: `src/kanso/kits/interface/Slider.cpp:1378`

### UseFillColor

```cpp
virtual void UseFillColor(bool useFill, const rgb_color* color = NULL);
```

Turns the separate minimum-side color on or off. When `useFill` is true and `color` is not `NULL`, that color is stored. When `useFill` is true and `color` is `NULL`, the previous fill color is kept. Turning it off does not forget the color. Invalidates the bar.

Source: `src/kanso/kits/interface/Slider.cpp:1385`

### FillColor

```cpp
bool FillColor(rgb_color* color) const;
```

Returns whether the fill color is in use. When it is, and `color` is not `NULL`, writes the color. Does not write `color` when the fill is off.

Source: `src/kanso/kits/interface/Slider.cpp:1397`

### OffscreenView

```cpp
BView* OffscreenView() const;
```

Returns this slider. The off-screen bitmap path is compiled out (`USE_OFF_SCREEN_VIEW` is 0), so drawing helpers paint the slider itself. It does not return `NULL`.

Source: `src/kanso/kits/interface/Slider.cpp:1407`

### Orientation

```cpp
orientation Orientation() const;
```

Returns `B_HORIZONTAL` or `B_VERTICAL`, whichever the slider is using.

Source: `src/kanso/kits/interface/Slider.cpp:1418`

### SetOrientation

```cpp
virtual void SetOrientation(orientation);
```

Changes orientation. If it is already `posture`, returns. Otherwise invalidates the layout and the view. Does not swap the limits.

Source: `src/kanso/kits/interface/Slider.cpp:1425`

### BarThickness

```cpp
float BarThickness() const;
```

Returns the bar thickness in pixels.

Source: `src/kanso/kits/interface/Slider.cpp:1437`

### SetBarThickness

```cpp
virtual void SetBarThickness(float thickness);
```

Thickness below 1 becomes 1. Any other value is rounded to the nearest integer. If the thickness changed, invalidates the old and new bar, expanded by 6 pixels on the cross axis, together with the thumb, and invalidates the layout.

Source: `src/kanso/kits/interface/Slider.cpp:1444`

### SetFont

```cpp
virtual void SetFont(const BFont* font, uint32 properties = B_FONT_ALL);
```

Passes the font to `BControl`, then invalidates the layout so the label sizes are measured again.

Source: `src/kanso/kits/interface/Slider.cpp:1472`

### SetLimits

```cpp
virtual void SetLimits(int32 minimum, int32 maximum);
```

If `minimum` is greater than `maximum`, does nothing. Otherwise stores the limits and, if the current value lies outside them, `SetValue()` clamps it. If the value is already inside the new range, the stored thumb location is not recomputed and the view is not invalidated.

Source: `src/kanso/kits/interface/Slider.cpp:1488`

### MaxUpdateTextWidth

```cpp
virtual float MaxUpdateTextWidth();
```

Not const. Temporarily sets the value to the maximum with `SetValueNoUpdate()`, calls `UpdateText()`, and measures that string. Restores the value the same way and calls `UpdateText()` again. A `NULL` string measures as 0. Assumes the widest status text is the one at the maximum. Sends no message.

Source: `src/kanso/kits/interface/Slider.cpp:1505`

### MinSize

```cpp
virtual BSize MinSize();
```

The computed minimum, with an explicit minimum size replacing either side that is set. Horizontal: at least 32 pixels wide, bar thickness plus 12, plus room for the label, status text, and limit labels. Vertical: at least 32 pixels tall, and wide enough for the thickest label or the bar.

Source: `src/kanso/kits/interface/Slider.cpp:1526`

### MaxSize

```cpp
virtual BSize MaxSize();
```

The minimum size, except the horizontal width or the vertical height is unlimited. An explicit maximum replaces either side that is set.

Source: `src/kanso/kits/interface/Slider.cpp:1533`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

The minimum size, but the horizontal width or the vertical height is at least 100. An explicit preferred size replaces either side that is set.

Source: `src/kanso/kits/interface/Slider.cpp:1546`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

Forgets the cached minimum size. `descendants` is not read.

Source: `src/kanso/kits/interface/Slider.cpp:1566`

### Overrides

These call the `BControl` method of the same name and add nothing of their own. `DetachedFromWindow` would delete an off-screen bitmap, but that path is compiled out.

- `WindowActivated`: calls `BControl::WindowActivated()`.
- `AllDetached`: calls `BControl::AllDetached()`.
- `DetachedFromWindow`: calls `BControl::DetachedFromWindow()`.
- `MessageReceived`: calls `BControl::MessageReceived()`.
- `FrameMoved`: calls `BControl::FrameMoved()`.
- `Pulse`: calls `BControl::Pulse()`.
- `SetLabel`: calls `BControl::SetLabel()`, which copies the label and invalidates.
- `SetEnabled`: calls `BControl::SetEnabled()`.
- `SetFlags`: calls `BControl::SetFlags()`.
- `SetResizingMode`: calls `BControl::SetResizingMode()`.
- `ResizeToPreferred`: calls `BControl::ResizeToPreferred()`.
- `Invoke`: calls `BControl::Invoke()`.
- `ResolveSpecifier`: calls `BControl::ResolveSpecifier()`.
- `GetSupportedSuites`: calls `BControl::GetSupportedSuites()`.
- `SetIcon`: calls `BControl::SetIcon()`.

Source: `src/kanso/kits/interface/Slider.cpp:375`
