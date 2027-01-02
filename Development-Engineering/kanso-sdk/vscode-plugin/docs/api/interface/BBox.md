# BBox

- Header: `<Box.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BBox` leaves out.
Most of them forward to `BView`. The layout hooks below are the ones
with their own body.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Binary-compatibility entry. `arg` is cast and is not checked for `NULL`.
Each matching code calls this class's method, not a subclass override,
and returns `B_OK`: minimum, maximum, and preferred size, layout
alignment, height-for-width, set-layout, layout-invalidated, and
do-layout (codes 1000 through 1008). Any other code goes to
`BView::Perform()`.

Source: `src/kanso/kits/interface/Box.cpp:458`

### LayoutAlignment

```cpp
virtual BAlignment LayoutAlignment();
```

Uses the installed layout's alignment when there is one, and the cached
box alignment otherwise. The cache is rebuilt when it has been
invalidated. An explicit alignment replaces each axis that was set.

Source: `src/kanso/kits/interface/Box.cpp:547`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

Marks the cached sizes invalid so the next size or alignment query
computes them again. `descendants` is not read. The cache object is
allocated in the constructor and is not checked here.

Source: `src/kanso/kits/interface/Box.cpp:558`

### Overrides

- `DetachedFromWindow`: calls `BView::DetachedFromWindow()`.
- `AllAttached`: calls `BView::AllAttached()`.
- `AllDetached`: calls `BView::AllDetached()`.
- `MessageReceived`: calls `BView::MessageReceived()`.
- `MouseDown`: calls `BView::MouseDown()`.
- `MouseUp`: calls `BView::MouseUp()`.
- `WindowActivated`: calls `BView::WindowActivated()`.
- `MouseMoved`: calls `BView::MouseMoved()`.
- `FrameMoved`: calls `BView::FrameMoved()`.
- `ResolveSpecifier`: returns `BView::ResolveSpecifier()`.
- `MakeFocus`: calls `BView::MakeFocus()`.
- `GetSupportedSuites`: returns `BView::GetSupportedSuites()`.

Source: `src/kanso/kits/interface/Box.cpp:298`, `src/kanso/kits/interface/Box.cpp:305`, `src/kanso/kits/interface/Box.cpp:312`, `src/kanso/kits/interface/Box.cpp:366`, `src/kanso/kits/interface/Box.cpp:373`, `src/kanso/kits/interface/Box.cpp:380`, `src/kanso/kits/interface/Box.cpp:387`, `src/kanso/kits/interface/Box.cpp:394`, `src/kanso/kits/interface/Box.cpp:401`, `src/kanso/kits/interface/Box.cpp:408`, `src/kanso/kits/interface/Box.cpp:444`, `src/kanso/kits/interface/Box.cpp:451`
