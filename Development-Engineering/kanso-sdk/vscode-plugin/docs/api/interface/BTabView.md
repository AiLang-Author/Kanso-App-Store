# BTabView

- Header: `<TabView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BTabView` leaves
out.

## Methods

### SetTabSide

```cpp
virtual void SetTabSide(tab_side tabSide);
```

Returns immediately when `fTabSide` already equals `tabSide`. Otherwise
stores `tabSide` and calls `_LayoutContainerView` with true when
`Flags()` includes `B_SUPPORTS_LAYOUT`. When that argument is true and
`GetLayout()` is a `BGroupLayout`, the insets leave room for the tab
strip on `kTopSide`, `kBottomSide`, `kLeftSide`, or `kRightSide`. When
the argument is false, it moves and resizes `fContainerView` to the
bounds after `TabHeight()` is taken off that side and the border is
inset.

Source: `src/kanso/kits/interface/TabView.cpp:1354`

### TabSide

```cpp
tab_side TabSide() const;
```

Returns the side last stored by `SetTabSide`.

Source: `src/kanso/kits/interface/TabView.cpp:1365`
