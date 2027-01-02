# BAbstractSpinner

- Header: `<AbstractSpinner.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The base of `BSpinner` and `BDecimalSpinner`. It is a `BControl` with a label, a text view, and two buttons. `Increment()`, `Decrement()`, and `SetValueFromText()` are pure virtual. The buttons call `Increment()` or `Decrement()` on mouse down and, while the mouse stays down, again every 200000 microseconds. Enter or space in the text view calls `SetValueFromText()`. So does leaving the text view. Up and down arrows change the value unless the button style is horizontal arrows. With horizontal arrows, control-left decrements and control-right increments.

The frame and name constructors force `B_WILL_DRAW | B_FRAME_EVENTS` on. The text view starts navigable and the control itself clears `B_NAVIGABLE` when that flag was set, so key focus goes to the text view.

## Methods

### Constructor

```cpp
BAbstractSpinner(BRect frame, const char* name, const char* label,
	BMessage* message, uint32 resizingMode = B_FOLLOW_LEFT_TOP,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BAbstractSpinner(const char* name, const char* label, BMessage* message,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BAbstractSpinner(BMessage* data);
```

The first two construct the `BControl` with `B_WILL_DRAW | B_FRAME_EVENTS` added to `flags`, then `_InitObject()`. That sets alignment to `B_ALIGN_LEFT`, the button style to `SPINNER_BUTTON_PLUS_MINUS`, and the divider to the label width plus the control look's label spacing, or 0 when the label is `NULL`. It enables the control, sets the control value to 0, and adds the text view and the two buttons as children.

The archive constructor sets the button style to plus/minus, calls `_InitObject()`, then reads `"_align"`, `"_button_style"`, and `"_divider"` with the `int32`-returning `FindInt32`. When the result is not `B_OK` (0), it writes the default for that field. `"_divider"` was archived with `AddFloat`. The body of that `FindInt32` overload is not in this tree.

Unknown: the `int32` that `FindInt32(const char*)` returns for a missing field and for a stored field.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:919`

### Destructor

```cpp
virtual ~BAbstractSpinner();
```

Deletes `fLayoutData` and sets that pointer to `NULL`. `LayoutData` has no destructor of its own, so the label and text-view layout items are not deleted here. The text view and the buttons are children and are destroyed with the view.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:956`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* data);
```

Returns `NULL`. The comment in the function says an abstract spinner cannot be instantiated. `data` is not read. `Archive()` still writes the class name `"Spinner"`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:964`

### Archive

```cpp
virtual status_t Archive(BMessage* data, bool deep = true) const;
```

Archives the control, then adds the class name `"Spinner"` even when that archive failed. On success it adds `"_align"` as an `int32`. The `"_button_style"` `AddInt32` result is not stored in `status`. On success it adds `"_divider"` as a float and returns that result. It does not check `data` for `NULL`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:972`

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* message);
```

Adds `"suite/vnd.Kanso-spinner"` and a property table for `Align`, `ButtonStyle`, `Divider`, `Enabled`, `Label`, and `Message`, then returns `BControl::GetSupportedSuites()`. It does not check `message` for `NULL`. `ResolveSpecifier()` does not match this table.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:991`

### ResolveSpecifier

```cpp
virtual BHandler* ResolveSpecifier(BMessage* message, int32 index,
	BMessage* specifier, int32 form, const char* property);
```

Forwards every argument to `BControl::ResolveSpecifier()`. That method matches `Enabled`, `Label`, and `Value` against the control's property list and returns this control for those. Anything else goes to `BView`. `Align`, `ButtonStyle`, `Divider`, and `Message` from this class's suite table are not in that match.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1003`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

If `Messenger()` is not valid, it sets the target to `Window()`. It then calls `BControl::SetValue(Value())`, which writes the control's `int32` when `Value()` differs and invalidates. The call is qualified, so a subclass `SetValue` does not run. It adopts the parent colors, updates the text colors from `IsEnabled()`, makes the text editable to match, and calls `BControl::AttachedToWindow()`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1012`

### Draw

```cpp
virtual void Draw(BRect updateRect);
```

Draws the label and the text-view frame for `updateRect`, then invalidates both buttons so they repaint.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1029`

### FrameResized

```cpp
virtual void FrameResized(float width, float height);
```

Calls `BControl::FrameResized()`, then invalidates the strip between the old and new right edge and, when the height changes, the strip between the old and new bottom edge plus the label area out to the divider. It stores the new `Bounds()` width and height. `width` and `height` are not read. The arguments are the sizes passed by the view system.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1039`

### ValueChanged

```cpp
virtual void ValueChanged();
```

Does nothing. A subclass, or `BSpinner` and `BDecimalSpinner`, calls this after the value changes and before `Invoke()`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1091`

### MessageReceived

```cpp
virtual void MessageReceived(BMessage* message);
```

On `B_COLORS_UPDATED`, updates the text-view colors from `IsEnabled()`. Every message, including that one, is then passed to `BControl::MessageReceived()`. The control handles scripting gets and sets of `Label`, `Value`, and `Enabled`. A `Value` set calls the virtual `SetValue(int32)`. A `Value` get replies with `BControl`'s `int32`, not a subclass field.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1098`

### Decrement

```cpp
virtual void Decrement();
```

Pure virtual. The decrement button and the down-arrow key path call it. There is no base body.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:64`

### Increment

```cpp
virtual void Increment();
```

Pure virtual. The increment button and the up-arrow key path call it. There is no base body.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:65`

### MakeFocus

```cpp
virtual void MakeFocus(bool focus = true);
```

Forwards `focus` to the text view. It does not call `BControl::MakeFocus()`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1108`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `BControl::ResizeToPreferred()`. If `Label()` is not `NULL`, it sets the divider to `ceilf` of the label width plus the default label spacing. A `NULL` label sets the divider to 0. It then lays out the text view and the buttons.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1115`

### SetFlags

```cpp
virtual void SetFlags(uint32 flags);
```

Gives `B_NAVIGABLE` to the text view when `flags` has it, and clears it on the text view when `flags` does not. It then clears `B_NAVIGABLE` on `flags` and calls `BControl::SetFlags()`, so the spinner view itself is not navigable.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1131`

### WindowActivated

```cpp
virtual void WindowActivated(bool active);
```

Redraws the text-view frame. `active` is not read, so activation and deactivation take the same path.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1151`

### Alignment

```cpp
alignment Alignment() const;
```

Returns the stored alignment. The default from `_InitObject()` is `B_ALIGN_LEFT`.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:71`

### SetAlignment

```cpp
virtual void SetAlignment(alignment align);
```

Stores `align`. It does not redraw and it does not move the label.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1158`

### ButtonStyle

```cpp
spinner_button_style ButtonStyle() const;
```

Returns the stored style. The default is `SPINNER_BUTTON_PLUS_MINUS`. The text view reads it to decide which arrow keys change the value.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:74`

### SetButtonStyle

```cpp
virtual void SetButtonStyle(spinner_button_style buttonStyle);
```

Stores `buttonStyle`. It does not invalidate the buttons. The next draw of a button reads the style: horizontal arrows, vertical arrows, or a plus and a minus.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1165`

### Divider

```cpp
float Divider() const;
```

Returns the stored divider, in pixels from the left of the control to the text view.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:77`

### SetDivider

```cpp
virtual void SetDivider(float position);
```

Rounds `position` with `roundf`. If that equals the stored divider, it returns. Otherwise it stores it. When `B_SUPPORTS_LAYOUT` is set it calls `Relayout()`. Otherwise it lays out the text view and the buttons and invalidates.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1172`

### SetEnabled

```cpp
virtual void SetEnabled(bool enable);
```

Returns when `IsEnabled()` is already `enable`. Otherwise it calls `BControl::SetEnabled()`, makes the text editable to match, and sets or clears `B_NAVIGABLE` on the text view. It updates the text colors, invalidates the text view, lays out, invalidates the control, and calls `Window()->UpdateIfNeeded()` when a window is attached.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1194`

### SetLabel

```cpp
virtual void SetLabel(const char* label);
```

Calls `BControl::SetLabel()` and, when a window is attached, `UpdateIfNeeded()`. It does not recompute the divider.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1218`

### SetValueFromText

```cpp
virtual void SetValueFromText();
```

Pure virtual. The text view calls it on enter, on space, and when focus leaves the field. There is no base body.

Source: `src/kanso/libs/include/kanso/interface/AbstractSpinner.h:84`

### IsDecrementEnabled

```cpp
bool IsDecrementEnabled() const;
```

Returns whether the decrement button is enabled.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1228`

### SetDecrementEnabled

```cpp
virtual void SetDecrementEnabled(bool enable);
```

Returns when the button is already in that state. Otherwise it enables or disables the decrement button and invalidates it. A disabled button ignores mouse down, so it does not call `Decrement()`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1235`

### IsIncrementEnabled

```cpp
bool IsIncrementEnabled() const;
```

Returns whether the increment button is enabled.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1246`

### SetIncrementEnabled

```cpp
virtual void SetIncrementEnabled(bool enable);
```

Returns when the button is already in that state. Otherwise it enables or disables the increment button and invalidates it.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1253`

### MinSize

```cpp
virtual BSize MinSize();
```

Rebuilds the cached minimum when it is stale, then returns `ComposeSize` of `ExplicitMinSize()` and that cache. The cache width is the width of the string `"99999"` plus two text-view heights, plus the divider when the label is not empty. The height is the larger of the text line height plus 4 and the label height.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1264`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Rebuilds the cached minimum, then uses that height with a width of `B_SIZE_UNLIMITED`, and returns `ComposeSize` of `ExplicitMaxSize()` and that size.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1272`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Rebuilds the cached minimum and returns `ComposeSize` of `ExplicitPreferredSize()` and that same minimum. The preferred size is not larger than the minimum unless the explicit preferred size says so.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1284`

### LayoutAlignment

```cpp
virtual BAlignment LayoutAlignment();
```

Rebuilds the layout cache and returns `ComposeAlignment` of `ExplicitAlignment()` and `BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER)`.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1293`

### CreateLabelLayoutItem

```cpp
BLayoutItem* CreateLabelLayoutItem();
```

Returns the label layout item, creating it on the first call and returning the same pointer after that. The spinner does not delete it in its destructor. `AllArchived()` archives it only when an archiver already has it.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1302`

### CreateTextViewLayoutItem

```cpp
BLayoutItem* CreateTextViewLayoutItem();
```

Returns the text-view layout item, creating it on the first call and returning the same pointer after that. The spinner does not delete it in its destructor.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1312`

### TextView

```cpp
BTextView* TextView() const;
```

Returns `fTextView` cast to `BTextView`. The object is a `SpinnerTextView`, which is a `BTextView`, so the cast succeeds while the child exists. The spinner owns it as a child.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1322`

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* into) const;
```

Calls `BControl::AllArchived()`. When that succeeds, it adds the text-view layout item under `"BAbstractSpinner:textViewItem"` if the archiver already archived that object, then does the same for the label item under `"BAbstractSpinner:labelItem"`. A failure is returned without adding the remaining item.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1332`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Calls `BControl::AllUnarchived()`. When the unarchiver has `"BAbstractSpinner:textViewItem"`, it finds that object without assuming ownership, and on success sets its parent to this spinner. The label field `"BAbstractSpinner:labelItem"` is handled the same way. A failed find is returned immediately.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1356`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

When `fLayoutData` is not `NULL`, marks the cached minimum stale. `descendants` is not read. The next `MinSize()`, `MaxSize()`, `PreferredSize()`, or `LayoutAlignment()` rebuilds the cache.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1435`

### DoLayout

```cpp
virtual void DoLayout();
```

Returns immediately when `B_SUPPORTS_LAYOUT` is not set. If a layout is installed, it calls `BControl::DoLayout()` and returns. Otherwise it raises the size to the cached minimum, sets the divider from the label and text-view layout items when both frames are valid, or from the label width plus the default label spacing, lays out the text view and buttons, and invalidates the union of the old and new text, increment, and decrement frames.

Source: `src/kanso/kits/interface/AbstractSpinner.cpp:1390`
