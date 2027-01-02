# BAbstractLayout

- Header: `<AbstractLayout.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BAbstractLayout` leaves
out. Until the layout has an owner view, explicit size, alignment, frame,
and visibility live in a private data object. After `OwnerChanged()` from
no owner to a view, those values are the view's.

## Methods

### SetExplicitMinSize

```cpp
virtual void SetExplicitMinSize(BSize size);
```

Stores `size` as the explicit minimum. With an owner, that is
`BView::SetExplicitMinSize()`, which also invalidates the view's layout.
With no owner, only the private copy changes. Nothing is invalidated then.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:324`

### SetExplicitMaxSize

```cpp
virtual void SetExplicitMaxSize(BSize size);
```

Stores `size` as the explicit maximum. With an owner, that is
`BView::SetExplicitMaxSize()`, which invalidates the view's layout. With
no owner, only the private copy changes.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:331`

### SetExplicitPreferredSize

```cpp
virtual void SetExplicitPreferredSize(BSize size);
```

Stores `size` as the explicit preferred size. With an owner, that is
`BView::SetExplicitPreferredSize()`, which invalidates the view's layout.
With no owner, only the private copy changes.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:338`

### SetExplicitAlignment

```cpp
virtual void SetExplicitAlignment(BAlignment alignment);
```

Stores `alignment`. With an owner, that is `BView::SetExplicitAlignment()`,
which invalidates the view's layout. With no owner, only the private copy
changes.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:345`

### Frame

```cpp
virtual BRect Frame();
```

Returns the stored frame. With an owner, that is `BView::Frame()`. With
no owner, the private frame starts as `BRect(-1, -1, 0, 0)`.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:380`

### SetFrame

```cpp
virtual void SetFrame(BRect frame);
```

Does nothing when `frame` equals the current frame. Otherwise stores it.
With an owner, the view is moved to the frame's left-top and resized to
the frame's width and height, and this method does not call `Relayout()`.
With no owner, the private frame is stored and `Relayout()` is called.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:387`

### IsVisible

```cpp
virtual bool IsVisible();
```

With no owner, returns the stored visibility flag, which starts as true.
With an owner, reads the view's show level. Ancestors that are visible
count the view as visible when the show level is 0 or less. Ancestors
that are hidden subtract one from that test, so a view hidden only
because an ancestor is hidden still counts as visible itself.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:398`

### SetVisible

```cpp
virtual void SetVisible(bool visible);
```

Does nothing when `visible` already equals `IsVisible()`. Otherwise stores
the flag. With an owner, that calls `BView::Show()` or `BView::Hide()`.
If this layout itself has a parent layout, that parent is invalidated
without its children. `VisibilityChanged(visible)` runs either way.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:405`

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Builds a `BArchiver` on `into`, calls `BLayout::Archive()`, and returns
`Finish()` of that call. `into` is not checked for `NULL`.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:417`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Restores the explicit minimum, maximum, preferred size, alignment, frame,
and visibility from `from` when the private data object is still the one
used with no owner. The view proxy used once there is an owner ignores
the message and returns `B_OK`. A failed restore is returned as-is.
Otherwise the result is `BLayout::AllUnarchived()`.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:434`

### OwnerChanged

```cpp
virtual void OwnerChanged(BView* was);
```

`was` is the previous owner. When it is `NULL`, the private data object
is deleted and replaced with a proxy of the new owner. When it is not
`NULL`, the existing proxy is pointed at the current owner, which is
`NULL` when the layout is being removed from its view. The proxy is not
replaced on that path.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:482`

### AncestorVisibilityChanged

```cpp
virtual void AncestorVisibilityChanged(bool shown);
```

Returns when `AncestorsVisible()` is already `shown`. Otherwise, if there
is an owner, shows it when `shown` is true and hides it when `shown` is
false. Then calls `BLayout::AncestorVisibilityChanged()`, which stores
the flag and notifies items when this layout has no owner.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:509`

### Overrides

- `Perform`: calls `BLayout::Perform()`.
- `AllArchived`: calls `BLayout::AllArchived()`.
- `ItemArchived`: calls `BLayout::ItemArchived()`.
- `ItemUnarchived`: calls `BLayout::ItemUnarchived()`.
- `ItemAdded`: returns `BLayout::ItemAdded()`, which returns true.
- `ItemRemoved`: calls `BLayout::ItemRemoved()`, which does nothing.
- `LayoutInvalidated`: calls `BLayout::LayoutInvalidated()`, which does nothing.
- `AttachedToLayout`: calls `BLayout::AttachedToLayout()`.
- `DetachedFromLayout`: calls `BLayout::DetachedFromLayout()`.

Source: `src/kanso/kits/interface/AbstractLayout.cpp:528`, `src/kanso/kits/interface/AbstractLayout.cpp:427`, `src/kanso/kits/interface/AbstractLayout.cpp:445`, `src/kanso/kits/interface/AbstractLayout.cpp:453`, `src/kanso/kits/interface/AbstractLayout.cpp:461`, `src/kanso/kits/interface/AbstractLayout.cpp:468`, `src/kanso/kits/interface/AbstractLayout.cpp:475`, `src/kanso/kits/interface/AbstractLayout.cpp:495`, `src/kanso/kits/interface/AbstractLayout.cpp:502`
