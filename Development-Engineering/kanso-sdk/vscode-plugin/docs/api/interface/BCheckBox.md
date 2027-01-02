# BCheckBox

- Header: `<CheckBox.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BCheckBox` leaves
out. Size methods share one cached preferred size. Partial-on clicks
consult a flag the setter only stores.

## Methods

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `BControl::ResizeToPreferred()`, which calls
`BView::ResizeToPreferred()`. That calls `GetPreferredSize()` on this
view and `ResizeTo()` with the two floats. `BCheckBox::GetPreferredSize()`
fills them from the cache in `_ValidatePreferredSize()`. This path does
not call `PreferredSize()`, so an explicit preferred size is not applied
here.

Source: `src/kanso/kits/interface/CheckBox.cpp:302`

### MinSize

```cpp
virtual BSize MinSize();
```

Returns `BLayoutUtils::ComposeSize(ExplicitMinSize(), _ValidatePreferredSize())`.
An unset axis of the explicit minimum is replaced by that cached size.
`_ValidatePreferredSize()` builds the cache from the checkbox frame, the
inactive icon bitmap when one is set, and the label width, then calls
`ResetLayoutInvalidation()`.

Source: `src/kanso/kits/interface/CheckBox.cpp:309`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Returns `BLayoutUtils::ComposeSize(ExplicitMaxSize(), _ValidatePreferredSize())`.
With no explicit maximum, both axes are the cached preferred size. The
maximum is not unlimited unless an explicit maximum says so.

Source: `src/kanso/kits/interface/CheckBox.cpp:317`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Returns `BLayoutUtils::ComposeSize(ExplicitPreferredSize(), _ValidatePreferredSize())`.
The cache is the checkbox rectangle from the font ascent, plus
`DefaultLabelSpacing()` and the inactive icon's width when
`IconBitmap(B_INACTIVE_ICON_BITMAP)` is set, plus the label's
`StringWidth()` when `Label()` is set. The height is the larger of the
checkbox, the icon, and the label line.

Source: `src/kanso/kits/interface/CheckBox.cpp:325`

### LayoutAlignment

```cpp
virtual BAlignment LayoutAlignment();
```

Returns `ComposeAlignment(ExplicitAlignment(), BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER))`.
An axis left unset on the view uses left or vertical center.

Source: `src/kanso/kits/interface/CheckBox.cpp:333`

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

`PERFORM_CODE_MIN_SIZE` through `PERFORM_CODE_DO_LAYOUT` (1000–1008) and
`PERFORM_CODE_SET_ICON` (1011) call the `BCheckBox::` method and return
`B_OK`, or `SetIcon`'s status for 1011. Those qualified calls skip a
subclass override. `HasHeightForWidth`, `GetHeightForWidth`, `SetLayout`,
and `DoLayout` are not defined on `BCheckBox`, so those four use
`BView`. `data` is not checked for `NULL`. `PERFORM_CODE_GET_TOOL_TIP_AT`
(1009), `PERFORM_CODE_LAYOUT_CHANGED` (1010), and every other code return
`BControl::Perform(code, data)`.

Source: `src/kanso/kits/interface/CheckBox.cpp:395`

### SetIcon

```cpp
virtual status_t SetIcon(const BBitmap* icon, uint32 flags = …);
```

Returns `BControl::SetIcon(icon, flags | B_CREATE_DISABLED_ICON_BITMAPS)`.
`BControl::SetIcon` calls `BIcon::UpdateIcon`. A `NULL` icon deletes the
current icon and returns `B_OK`. A non-NULL icon builds a new `BIcon`.
On `B_OK` the control invalidates its layout and itself. The disabled
flag makes `BIcon::_MakeBitmaps` also allocate a disabled bitmap.
`UpdateIcon` assigns the new icon over `fIcon` without deleting the
previous one.

Source: `src/kanso/kits/interface/CheckBox.cpp:456`

### IsPartialStateToOff

```cpp
bool IsPartialStateToOff() const;
```

Returns `fPartialToOff`. Each constructor initializes that flag to
`false`.

Source: `src/kanso/kits/interface/CheckBox.cpp:471`

### SetPartialStateToOff

```cpp
void SetPartialStateToOff(bool partialToOff);
```

Stores `partialToOff` in `fPartialToOff`. It does not invalidate.
`_NextState()` is the reader: off goes to on, on goes to off, and
partially on goes to off when the flag is set and to on when it is not.

Source: `src/kanso/kits/interface/CheckBox.cpp:478`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants = …);
```

Sets the cached preferred size to unset width and height.
`descendants` is not read. The next size call rebuilds the cache.

Source: `src/kanso/kits/interface/CheckBox.cpp:463`

### Overrides

- `MakeFocus`: calls `BControl::MakeFocus(focused)`.
- `Invoke`: returns `BControl::Invoke(message)`.

Source: `src/kanso/kits/interface/CheckBox.cpp:344`, `src/kanso/kits/interface/CheckBox.cpp:372`
