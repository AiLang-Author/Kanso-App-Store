# BMenuField

- Header: `<MenuField.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BMenuField` leaves
out. Preferred size is one cached minimum. `Perform` calls this
class's methods by name, then `BView`.

## Methods

### MouseUp

```cpp
virtual void MouseUp(BPoint where);
```

Removes `fMouseDownFilter` from the window, then calls
`BView::MouseUp(where)`. That filter drops `B_MOUSE_DOWN` and
dispatches every other message. `MouseDown` installs it while the
menu task is running. `where` is only passed on.

Source: `src/kanso/kits/interface/MenuField.cpp:547`

### DetachedFromWindow

```cpp
virtual void DetachedFromWindow();
```

Removes `fMouseDownFilter` from the window, then calls
`BView::DetachedFromWindow()`. `_Detach` runs this hook while the
window pointer is still set.

Source: `src/kanso/kits/interface/MenuField.cpp:555`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `fMenuBar->ResizeToPreferred()` with no `NULL` check, then
`BView::ResizeToPreferred()`, then `Invalidate()`.
`BView::ResizeToPreferred()` calls `GetPreferredSize()` on this field.
That reads the cached minimum. When the cache is already valid, the
menu bar resize is not measured again, so the field is resized to the
old minimum. When the cache is invalid, the new minimum comes from
`fMenuBar->MinSize()`, not from the frame just applied.

Source: `src/kanso/kits/interface/MenuField.cpp:764`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* width, float* height);
```

Calls `_ValidateLayoutData()`, then writes `fLayoutData->min` into
each non-`NULL` pointer. An explicit minimum, maximum, or preferred
size is not applied here. A valid cache is returned as stored. An
invalid cache rebuilds it: label width is the ceiling of
`StringWidth` and label height is the ceiling of ascent plus descent,
or both are 0 when `Label()` is `NULL`. A positive label width adds
`be_control_look->DefaultLabelSpacing()`. Without
`B_SUPPORTS_LAYOUT`, the stored divider replaces that sum when it is
larger. The menu bar contribution is `fMenuBar->MinSize()` with no
`NULL` check. Each side then adds `kVMargin` (2), a positive divider
is added to the width, and the height is raised to the label height.
The cache is marked valid and `ResetLayoutInvalidation()` runs.

Source: `src/kanso/kits/interface/MenuField.cpp:783`

### MinSize

```cpp
virtual BSize MinSize();
```

Calls `_ValidateLayoutData()` and returns
`BLayoutUtils::ComposeSize(ExplicitMinSize(), fLayoutData->min)`.
An unset axis of the explicit minimum is replaced by that cached size.

Source: `src/kanso/kits/interface/MenuField.cpp:798`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Calls `_ValidateLayoutData()`. The size passed to `ComposeSize` has
the cached minimum height and `B_SIZE_UNLIMITED` for the width, then
`ExplicitMaxSize()` replaces either axis that is set. With no explicit
maximum, the field does not grow taller than its minimum.

Source: `src/kanso/kits/interface/MenuField.cpp:808`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Calls `_ValidateLayoutData()` and returns
`BLayoutUtils::ComposeSize(ExplicitPreferredSize(), fLayoutData->min)`.
An unset axis of the explicit preferred size is replaced by that
cached minimum, so the preferred size matches `MinSize()` until an
explicit preferred size is set.

Source: `src/kanso/kits/interface/MenuField.cpp:822`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

`PERFORM_CODE_MIN_SIZE` through `PERFORM_CODE_DO_LAYOUT` (1000–1008)
and `PERFORM_CODE_ALL_ARCHIVED` / `PERFORM_CODE_ALL_UNARCHIVED`
(2000–2001) call the `BMenuField::` method and return `B_OK`. This
class defines `MinSize`, `MaxSize`, `PreferredSize`,
`LayoutInvalidated`, `DoLayout`, `AllArchived`, and `AllUnarchived`,
so those run and a subclass override is skipped. It does not define
`LayoutAlignment`, `HasHeightForWidth`, `GetHeightForWidth`, or
`SetLayout`, so those four run the `BView` versions. `arg` is not
checked for `NULL`. Every other code returns `BView::Perform(d, arg)`.

Source: `src/kanso/kits/interface/MenuField.cpp:856`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

Sets `fLayoutData->valid` to false so the next size query rebuilds
the cache. `descendants` is not read. `BView::LayoutInvalidated()` is
not called.

Source: `src/kanso/kits/interface/MenuField.cpp:936`

### DoLayout

```cpp
virtual void DoLayout();
```

Returns immediately when `B_SUPPORTS_LAYOUT` is clear. When
`GetLayout()` is not `NULL`, calls `BView::DoLayout()` and returns.
Otherwise rebuilds the cache, then takes `Bounds()` and raises either
axis that is below the cached minimum. That local size is not passed
to `ResizeTo()`. The divider is the absolute distance between the
label and menu-bar layout items when both exist and both frames are
valid. Otherwise a positive label width uses that width plus
`DefaultLabelSpacing()`, and no label leaves the divider at 0. The
menu bar is placed with `BLayoutUtils::AlignInFrame` in the rectangle
inset by `kVMargin` (2) from that local size, `fDivider` is stored,
and the union of the old and new menu frames, outset by 2, is
invalidated. `fMenuBar` is not checked for `NULL`.

Source: `src/kanso/kits/interface/MenuField.cpp:945`

### Overrides

- `MessageReceived`: calls `BView::MessageReceived()`.
- `MouseMoved`: calls `BView::MouseMoved()`.
- `AllDetached`: calls `BView::AllDetached()`.
- `FrameMoved`: calls `BView::FrameMoved()`.
- `ResolveSpecifier`: returns `BView::ResolveSpecifier()`.
- `GetSupportedSuites`: returns `BView::GetSupportedSuites()`.

Source: `src/kanso/kits/interface/MenuField.cpp:523`, `src/kanso/kits/interface/MenuField.cpp:540`, `src/kanso/kits/interface/MenuField.cpp:563`, `src/kanso/kits/interface/MenuField.cpp:570`, `src/kanso/kits/interface/MenuField.cpp:749`, `src/kanso/kits/interface/MenuField.cpp:757`
