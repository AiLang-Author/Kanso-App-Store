# BScrollView

- Header: `<ScrollView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BScrollView` leaves
out.

## Methods

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* archive);
```

Calls `BView::AllUnarchived(archive)` and returns that status when it is
not `B_OK`. Then walks `ChildAt`. The first child that is not a
`BScrollBar` becomes `fTarget` when `fTarget` is still `NULL` and
`FindBool("_no_target_")` is false. That convenience find returns the
bool, or `false` when the field is missing, so a missing field adopts
the child. `Archive` adds `_no_target_` as true only when `fTarget` is
`NULL`. A horizontal bar is stored as `fHorizontalScrollBar` and a
vertical bar as `fVerticalScrollBar`. Each bar then `SetTarget(fTarget)`.
If `fTarget` is set, it gets `TargetedByScrollView(this)`.
`fPreviousWidth` and `fPreviousHeight` are taken from `Bounds()`. The
function returns `B_OK` and does not require both orientations.

Source: `src/kanso/kits/interface/ScrollView.cpp:139`

### SetBorders

```cpp
void SetBorders(uint32 borders);
```

If `fBorders` already equals `borders`, or `Flags()` does not include
`B_SUPPORTS_LAYOUT`, returns without storing `borders`. Otherwise stores
it, calls `DoLayout()`, and `Invalidate()`.

Source: `src/kanso/kits/interface/ScrollView.cpp:534`

### Borders

```cpp
uint32 Borders() const;
```

Returns the border mask last stored by `SetBorders`.

Source: `src/kanso/kits/interface/ScrollView.cpp:546`
