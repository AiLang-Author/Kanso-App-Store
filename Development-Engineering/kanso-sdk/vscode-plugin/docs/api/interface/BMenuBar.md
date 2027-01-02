# BMenuBar

- Header: `<MenuBar.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BMenuBar` leaves out.
A menu bar is a `BMenu` that lives in its parent window. `Show()` and
`Hide()` show and hide that view. They do not open a menu window.
`StartMenuBar()` is what opens the menus.

## Methods

### DetachedFromWindow

```cpp
virtual void DetachedFromWindow();
```

Calls `BMenu::DetachedFromWindow()`. A menu bar has no super item, so
that uninstalls every item's shortcut. The window's key menu bar pointer
is cleared later by the view detach path, not by this hook.

Source: `src/kanso/kits/interface/MenuBar.cpp:152`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `BMenu::ResizeToPreferred()`, which resizes to `GetPreferredSize()`.
That is the cached item size, not `PreferredSize()`, and it ignores an
installed `BLayout`.

Source: `src/kanso/kits/interface/MenuBar.cpp:190`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

Calls `BMenu::GetPreferredSize()`. The cached item size is written. A
`NULL` pointer is skipped. An installed layout and an explicit preferred
size are not applied.

Source: `src/kanso/kits/interface/MenuBar.cpp:197`

### MinSize

```cpp
virtual BSize MinSize();
```

Returns `BMenu::MinSize()`, including an explicit minimum and any installed layout.

Source: `src/kanso/kits/interface/MenuBar.cpp:204`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Takes `BMenu::MaxSize()` and then composes the explicit maximum with a
width of `B_SIZE_UNLIMITED` and that height. An axis of the explicit
maximum that was set is kept. An unset width is therefore unlimited,
even when `BMenu::MaxSize()` had computed a finite width. An unset
height stays the menu's maximum height.

Source: `src/kanso/kits/interface/MenuBar.cpp:211`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Returns `BMenu::PreferredSize()`, including an explicit preferred size and any installed layout.

Source: `src/kanso/kits/interface/MenuBar.cpp:220`

### Show

```cpp
virtual void Show();
```

Calls `BView::Show()`. It does not call `BMenu::Show()`, so it does not
open a menu window.

Source: `src/kanso/kits/interface/MenuBar.cpp:260`

### Hide

```cpp
virtual void Hide();
```

Calls `BView::Hide()`. It does not call `BMenu::Hide()`.

Source: `src/kanso/kits/interface/MenuBar.cpp:267`

### MessageReceived

```cpp
virtual void MessageReceived(BMessage* message);
```

Calls `BMenu::MessageReceived()`. A message that still has specifiers is
handled as a menu scripting message. `B_MOUSE_WHEEL_CHANGED` scrolls a
`BMenuWindow` and is dropped for any other window, including the window
a menu bar lives in: it is not passed on to `BView`.
`B_MODIFIERS_CHANGED` is forwarded to a super menu that is open. A menu
bar has no super menu, so the message stops here.
`B_MENU_INFO_UPDATED` applies the system menu font when this bar is
still following it, forwards the message to submenus that have no
window yet, and then calls `BView::MessageReceived()`. Every other
message goes to `BView::MessageReceived()`.

Source: `src/kanso/kits/interface/MenuBar.cpp:299`

### ResolveSpecifier

```cpp
virtual BHandler* ResolveSpecifier(BMessage* message, int32 index, BMessage* specifier, int32 form, const char* property);
```

Returns whatever `BMenu::ResolveSpecifier()` returns. The menu suite is
`Enabled`, `Label`, `Mark`, `Menu`, and `MenuItem`. Anything else is
resolved by `BView`.

Source: `src/kanso/kits/interface/MenuBar.cpp:341`

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* data);
```

Returns whatever `BMenu::GetSupportedSuites()` returns. That is
`B_BAD_VALUE` when `data` is `NULL`, and otherwise the
`suite/vnd.Be-menu` suite plus `BView`'s suites.

Source: `src/kanso/kits/interface/MenuBar.cpp:349`

### SetBorders

```cpp
void SetBorders(uint32 borders);
```

Stores `borders` in the bar. The next `Draw()` passes that value to
`DrawMenuBarBackground()`. This method does not invalidate the view, so
the pixels change only when something else redraws the bar. The value
set from `_InitData()` before the first draw is
`BControlLook::B_ALL_BORDERS`.

Source: `src/kanso/kits/interface/MenuBar.cpp:373`

### Borders

```cpp
uint32 Borders() const;
```

Returns the value stored by `SetBorders()`, or
`BControlLook::B_ALL_BORDERS` when nothing has replaced it.

Source: `src/kanso/kits/interface/MenuBar.cpp:380`

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

Binary-compatibility entry for the layout hooks. `data` is cast and is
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

Any other code goes to `BMenu::Perform()`, which answers those same
codes with `BMenu`'s methods and then `BView::Perform()`.

Source: `src/kanso/kits/interface/MenuBar.cpp:390`

### StartMenuBar

```cpp
void StartMenuBar(int32 menuIndex, bool sticky = …, bool showMenu = …, BRect* special_rect = …);
```

Starts tracking. If a tracking thread is already running, this returns
and the new arguments are ignored.

`Window()` must not be `NULL`. A `NULL` window calls `debugger()` with
the message that the bar must be added to a window first.
`debugger()` returns when it has been disabled, and the next line then
locks that `NULL` window.

The window is locked. If the lock fails, this returns without tracking.
On the window's thread it calls `MenusBeginning()`, marks the bar as
tracking, and creates a semaphore stored as the window's menu
semaphore. It spawns `menu_tracking` at `B_DISPLAY_PRIORITY`. The thread
receives `menuIndex`, `sticky`, `showMenu`, and a copy of `special_rect`
when that pointer is not `NULL`. This call returns once those arguments
have been queued. It does not wait until the menu closes.

`menuIndex` of -1 selects nothing at the start. Any other index selects
that item and opens its submenu. `sticky` is the tracking mode. While
tracking, a non-`NULL` `special_rect` is the click-to-open rectangle:
closing a submenu with the mouse still inside it, and moved by less
than 3 pixels, turns sticky mode on. `showMenu` is passed into the
tracking function and never read.

When tracking ends, the thread posts `_MENUS_DONE_` to the window,
clears the menu semaphore, and deletes it. If `spawn_thread()` fails,
tracking is cleared and the semaphore is deleted, but `MenusBeginning()`
has already run and `_MENUS_DONE_` is not posted.

The return value of `send_data()` is ignored. If that send fails, the
tracking thread stays blocked in `receive_data()` and `fTracking` stays
true, so a later `StartMenuBar()` returns immediately.

Source: `src/kanso/kits/interface/MenuBar.cpp:473`

### Overrides

- `AllAttached`: calls `BMenu::AllAttached()`.
- `AllDetached`: calls `BMenu::AllDetached()`.
- `WindowActivated`: calls `BView::WindowActivated()`.
- `MakeFocus`: calls `BMenu::MakeFocus()`.
- `FrameMoved`: calls `BMenu::FrameMoved()`.
- `MouseUp`: calls `BView::MouseUp()`. Tracking reads the mouse itself
  and does not use this hook.

Source: `src/kanso/kits/interface/MenuBar.cpp:159`, `src/kanso/kits/interface/MenuBar.cpp:166`, `src/kanso/kits/interface/MenuBar.cpp:173`, `src/kanso/kits/interface/MenuBar.cpp:180`, `src/kanso/kits/interface/MenuBar.cpp:227`, `src/kanso/kits/interface/MenuBar.cpp:331`
