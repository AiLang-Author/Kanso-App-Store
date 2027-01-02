# BMenu

- Header: `<Menu.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BMenu` leaves out.
They are the layout hooks, the scripting suite, and the calls that open
and close the menu's own window.

A menu that is tracking runs on the window thread. None of these methods
lock that window themselves, except where the text says so.

## Methods

### DetachedFromWindow

```cpp
virtual void DetachedFromWindow();
```

Calls `BView::DetachedFromWindow()`. When this menu has no super item, it
then uninstalls every item, which removes the shortcuts those items
installed on the window.

Source: `src/kanso/kits/interface/Menu.cpp:451`

### SetFont

```cpp
virtual void SetFont(const BFont* font, uint32 mask = …);
```

Stops this menu from following the system menu font, then calls
`BView::SetFont()` and invalidates the layout so the items are measured
again.

`BView::SetFont()` returns without changing the font when `font` is
`NULL` or `mask` is 0. This method has already cleared the menu-font flag
and still invalidates the layout in that case. A later
`B_MENU_INFO_UPDATED` message updates the font only while that flag is
set, so after `SetFont()` the system menu font is left alone.

Source: `src/kanso/kits/interface/Menu.cpp:691`

### MinSize

```cpp
virtual BSize MinSize();
```

Computes the preferred size of the items when it is not already cached.
If a `BLayout` is installed, that layout's minimum is used instead of the
item size. An explicit minimum replaces each axis that was set.

The item size is the laid-out column, row, or matrix of items. When the
resizing mode follows both left and right, the width is the parent's
frame width, or the window's frame width when there is no parent, or the
current bounds when there is no window. A menu field's private bar uses
its own bounds minus the right item margin.

Source: `src/kanso/kits/interface/Menu.cpp:701`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Same as `MinSize()`, except an installed layout contributes its maximum,
and an explicit maximum replaces each axis that was set. With no layout
and no explicit maximum, the maximum equals the preferred item size.

Source: `src/kanso/kits/interface/Menu.cpp:713`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Same computation as `MinSize()`, using an installed layout's preferred
size when there is one, then the explicit preferred size on each axis
that was set.

Source: `src/kanso/kits/interface/Menu.cpp:725`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

Computes the preferred item size when the cached width is unset or the
resizing mode has changed. Writes that cached size. A `NULL` pointer is
skipped.

This is not `PreferredSize()`. An installed `BLayout` is ignored, and an
explicit preferred size is not applied.

Source: `src/kanso/kits/interface/Menu.cpp:737`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `BView::ResizeToPreferred()`, which uses this class's
`GetPreferredSize()` and then `ResizeTo()`. The size is the cached item
size from `GetPreferredSize()`, not `PreferredSize()`.

Source: `src/kanso/kits/interface/Menu.cpp:750`

### DoLayout

```cpp
virtual void DoLayout();
```

When a `BLayout` is installed, calls `BView::DoLayout()` and returns.
Otherwise lays the items out when the cached layout is stale, and
invalidates the view if it did.

Source: `src/kanso/kits/interface/Menu.cpp:757`

### InvalidateLayout

```cpp
void InvalidateLayout();
```

Drops the cached item layout and calls `BView::InvalidateLayout(false)`,
so child layouts are not invalidated by this call. There is no
`descendants` argument. The method exists so older callers can drop the
menu's own cache. The view call is in addition to that.

Source: `src/kanso/kits/interface/Menu.cpp:786`

### ResolveSpecifier

```cpp
virtual BHandler* ResolveSpecifier(BMessage* message, int32 index, BMessage* specifier, int32 form, const char* property);
```

Returns this menu when `property` is one of `Enabled`, `Label`, `Mark`,
`Menu`, or `MenuItem` as published by `GetSupportedSuites()`. Otherwise
returns whatever `BView::ResolveSpecifier()` returns. The work of the
scripting message is done in `MessageReceived()`, which is not on this
page.

Source: `src/kanso/kits/interface/Menu.cpp:1271`

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* data);
```

Returns `B_BAD_VALUE` when `data` is `NULL`. Adds the suite name
`suite/vnd.Be-menu` and the property info for `Enabled`, `Label`,
`Mark`, `Menu`, and `MenuItem`, then adds `BView`'s suites. If adding
the name fails, nothing else is added. If adding the property info
fails, `BView` is not asked.

Source: `src/kanso/kits/interface/Menu.cpp:1290`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Binary-compatibility entry for the layout hooks. `arg` is cast and is
not checked for `NULL`. Each matching code calls this class's method,
not a subclass override, and returns `B_OK`:

- `PERFORM_CODE_MIN_SIZE` (1000) stores `MinSize()`.
- `PERFORM_CODE_MAX_SIZE` (1001) stores `MaxSize()`.
- `PERFORM_CODE_PREFERRED_SIZE` (1002) stores `PreferredSize()`.
- `PERFORM_CODE_LAYOUT_ALIGNMENT` (1003) stores `LayoutAlignment()`.
- `PERFORM_CODE_HAS_HEIGHT_FOR_WIDTH` (1004) stores `HasHeightForWidth()`.
- `PERFORM_CODE_GET_HEIGHT_FOR_WIDTH` (1005) calls `GetHeightForWidth()`.
- `PERFORM_CODE_SET_LAYOUT` (1006) calls `SetLayout()`.
- `PERFORM_CODE_LAYOUT_INVALIDATED` (1007) calls `LayoutInvalidated()`.
- `PERFORM_CODE_DO_LAYOUT` (1008) calls `DoLayout()`.

Any other code goes to `BView::Perform()`.

Source: `src/kanso/kits/interface/Menu.cpp:1311`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

Returns when the layout data has not been allocated. Otherwise drops the
cached item layout and sets the cached preferred size to unset, so the
next size query lays the items out again. `descendants` is not read.

Source: `src/kanso/kits/interface/Menu.cpp:2829`

### ScreenLocation

```cpp
virtual BPoint ScreenLocation();
```

The place, in screen coordinates, where this menu's window should open.
The super menu is assumed to be locked, because the point is converted
with `ConvertToScreen()`.

For a column super menu the point is one pixel to the right of the super
item's top-right corner. For a row super menu it is one pixel below the
super item's bottom-left corner.

When there is no super menu or no super item, this calls `debugger()`.
`debugger()` returns when it has been disabled, and the following use of
the missing menu or item is then a null dereference.

Source: `src/kanso/kits/interface/Menu.cpp:2841`

### Show

```cpp
virtual void Show();
void Show(bool selectFirstItem);
```

`Show()` calls `Show(false)`. `Show(bool)` opens this menu in a menu
window.

If this menu already has a window, it does nothing. A menu added as an
ordinary view is in that state, and `Show()` does not call
`BView::Show()`.

Otherwise it reuses the super menu's menu window when there is one, or
allocates a `BMenuWindow` named with this menu's name. The new window is
quit again when adding dynamic items aborts or when the menu aborts
while attaching. On success the menu is attached, the window is shown,
and `selectFirstItem` selects the first item without opening its
submenu. The bool result of that work is not returned: both overloads
are `void`.

Source: `src/kanso/kits/interface/Menu.cpp:1446`, `src/kanso/kits/interface/Menu.cpp:1453`

### Hide

```cpp
void Hide();
```

Hides the menu window this menu is attached to. If the window is not a
`BMenuWindow`, or it cannot be locked, this returns without calling
`BView::Hide()`. A selected item is deselected first. The menu is then
detached. A menu with no super menu quits that window. A submenu unlocks
it and leaves it for the super menu. The window cached for this menu's
own submenus is deleted.

Source: `src/kanso/kits/interface/Menu.cpp:1460`

### DrawItems

```cpp
void DrawItems(BRect updateRect);
```

Draws every item whose frame intersects `updateRect`, in index order.
An item with no frame intersection is skipped. `updateRect` is not
clipped further here. The item's own `Draw()` paints it.

Source: `src/kanso/kits/interface/Menu.cpp:2944`

### Overrides

- `AllAttached`: calls `BView::AllAttached()`.
- `AllDetached`: calls `BView::AllDetached()`.
- `FrameMoved`: calls `BView::FrameMoved()`.
- `FrameResized`: calls `BView::FrameResized()`.
- `MakeFocus`: calls `BView::MakeFocus()`.

Source: `src/kanso/kits/interface/Menu.cpp:461`, `src/kanso/kits/interface/Menu.cpp:468`, `src/kanso/kits/interface/Menu.cpp:772`, `src/kanso/kits/interface/Menu.cpp:779`, `src/kanso/kits/interface/Menu.cpp:797`
