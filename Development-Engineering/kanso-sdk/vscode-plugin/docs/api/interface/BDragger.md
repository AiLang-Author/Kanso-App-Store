# BDragger

- Header: `<Dragger.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BDragger` leaves
out. The dragger owns its popup menu. `Perform` names layout methods
on this class, then forwards to `BView`.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

`PERFORM_CODE_MIN_SIZE` through `PERFORM_CODE_DO_LAYOUT` (1000–1008)
call the `BDragger::` method and return `B_OK`. This class does not
define `MinSize`, `MaxSize`, `PreferredSize`, `LayoutAlignment`,
`HasHeightForWidth`, `GetHeightForWidth`, `SetLayout`,
`LayoutInvalidated`, or `DoLayout`, so those calls run the `BView`
versions and a subclass override is skipped. `data` is not checked
for `NULL`. Every other code returns `BView::Perform(code, data)`.

Source: `src/kanso/kits/interface/Dragger.cpp:454`

### SetPopUp

```cpp
status_t SetPopUp(BPopUpMenu* contextMenu);
```

Returns `B_ERROR` when `contextMenu` is `NULL` or is already the menu
stored here, and leaves that menu in place. Otherwise deletes the
previous menu, stores `contextMenu`, marks the popup as custom, and
returns `B_OK`. The dragger owns the stored menu and deletes it in its
destructor. This method does not set the menu's item target.

Source: `src/kanso/kits/interface/Dragger.cpp:545`

### PopUp

```cpp
BPopUpMenu* PopUp() const;
```

Returns the stored menu. When that pointer is `NULL` and the target
view is not `NULL`, builds a default menu on this object and returns
it. The default is a column `BPopUpMenu` named Shelf, with an About
item and a Remove replicant item. The About label is the catalog
string that contains `%app`, then `BString::ReplaceFirst` is called
with the target's name. A `NULL` name makes `ReplaceFirst` return
without editing, so `%app` stays in the label. When the menu and the
target are both `NULL`, returns `NULL` and builds nothing. The caller
does not own the returned menu.

Source: `src/kanso/kits/interface/Dragger.cpp:558`

### InShelf

```cpp
bool InShelf() const;
```

Returns true when a shelf pointer is stored on this dragger, and false
when that pointer is `NULL`.

Source: `src/kanso/kits/interface/Dragger.cpp:568`

### Target

```cpp
BView* Target() const;
```

Returns the target view pointer kept by this dragger. The frame and
view constructors store the pointer they are given, which may be
`NULL`. The archive constructor starts from `NULL`.

Source: `src/kanso/kits/interface/Dragger.cpp:575`

### DragBitmap

```cpp
virtual BBitmap* DragBitmap(BPoint* offset, drawing_mode* mode);
```

Returns `NULL`. `offset` and `mode` are not written. A subclass that
overrides this method is what supplies a bitmap for a drag.

Source: `src/kanso/kits/interface/Dragger.cpp:582`

### IsVisibilityChanging

```cpp
bool IsVisibilityChanging() const;
```

Returns `fTransition`. Each constructor stores false, and no function
in this tree assigns true, including the show and hide path for
`_SHOW_DRAG_HANDLES_`. A dragger created here therefore returns false.

Source: `src/kanso/kits/interface/Dragger.cpp:589`

### Overrides

- `MouseUp`: calls `BView::MouseUp()`.
- `MouseMoved`: calls `BView::MouseMoved()`.
- `FrameMoved`: calls `BView::FrameMoved()`.
- `FrameResized`: calls `BView::FrameResized()`.
- `ResolveSpecifier`: returns `BView::ResolveSpecifier()`.
- `GetSupportedSuites`: returns `BView::GetSupportedSuites()`.
- `ResizeToPreferred`: calls `BView::ResizeToPreferred()`.
- `GetPreferredSize`: calls `BView::GetPreferredSize()`.
- `MakeFocus`: calls `BView::MakeFocus()`.
- `AllAttached`: calls `BView::AllAttached()`.
- `AllDetached`: calls `BView::AllDetached()`.

Source: `src/kanso/kits/interface/Dragger.cpp:283`, `src/kanso/kits/interface/Dragger.cpp:290`, `src/kanso/kits/interface/Dragger.cpp:365`, `src/kanso/kits/interface/Dragger.cpp:372`, `src/kanso/kits/interface/Dragger.cpp:439`, `src/kanso/kits/interface/Dragger.cpp:447`, `src/kanso/kits/interface/Dragger.cpp:510`, `src/kanso/kits/interface/Dragger.cpp:517`, `src/kanso/kits/interface/Dragger.cpp:524`, `src/kanso/kits/interface/Dragger.cpp:531`, `src/kanso/kits/interface/Dragger.cpp:538`
