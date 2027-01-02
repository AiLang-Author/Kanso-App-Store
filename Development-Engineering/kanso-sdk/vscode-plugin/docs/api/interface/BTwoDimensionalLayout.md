# BTwoDimensionalLayout

- Header: `<TwoDimensionalLayout.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of
`BTwoDimensionalLayout` leaves out. Sizes come from the local layouter
plus the insets. `DoLayout` frames each visible item.

## Methods

### BaseMinSize

```cpp
virtual BSize BaseMinSize();
```

Calls `_ValidateMinMax()` and returns `AddInsets` of the local
layouter's `MinSize()`. The inset add is left plus right minus 1 on the
width, and top plus bottom minus 1 on the height, through
`BLayoutUtils::AddDistances`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:349`

### BaseMaxSize

```cpp
virtual BSize BaseMaxSize();
```

Calls `_ValidateMinMax()` and returns `AddInsets` of the local
layouter's `MaxSize()`, with the same inset formula as `BaseMinSize`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:357`

### BasePreferredSize

```cpp
virtual BSize BasePreferredSize();
```

Calls `_ValidateMinMax()` and returns `AddInsets` of the local
layouter's `PreferredSize()`, with the same inset formula as
`BaseMinSize`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:365`

### BaseAlignment

```cpp
virtual BAlignment BaseAlignment();
```

Returns the alignment from `BAbstractLayout::BaseAlignment()`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:373`

### HasHeightForWidth

```cpp
virtual bool HasHeightForWidth();
```

Calls `_ValidateMinMax()` and returns the local layouter's
`HasHeightForWidth()`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:380`

### GetHeightForWidth

```cpp
virtual void GetHeightForWidth(float width, float* min, float* max, float* preferred);
```

When `HasHeightForWidth()` is false, returns without writing `min`,
`max`, or `preferred`. Otherwise it subtracts `fLeftInset + fRightInset
- 1` from `width`, asks the local layouter for the three heights, and
adds `fTopInset + fBottomInset - 1` to each pointer that is not `NULL`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:388`

### SetFrame

```cpp
virtual void SetFrame(BRect frame);
```

Calls `BAbstractLayout::SetFrame(frame)` and adds no inset change of its own.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:402`

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Builds a `BArchiver` and calls `BAbstractLayout::Archive`. On `B_OK` it
adds `"BTwoDimensionalLayout:insets"` as a rect of left, top, right,
and bottom insets, then two `"BTwoDimensionalLayout:spacing"` floats,
`fHSpacing` and then `fVSpacing`. It returns `Finish()` of the last
status.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:409`

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* into) const;
```

Builds a `BArchiver` and calls `BLayout::AllArchived(into)`. On `B_OK`
it calls `fLocalLayouter->AddAlignedLayoutsToArchive`. `Finish()` is
not called.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:430`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Calls `BLayout::AllUnarchived(from)` and returns that status when it is
not `B_OK`. Otherwise it aligns layouts from the archive horizontally
and, on `B_OK`, vertically.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:442`

### ItemArchived

```cpp
virtual status_t ItemArchived(BMessage* into, BLayoutItem* item, int32 index) const;
```

Returns the status from `BAbstractLayout::ItemArchived(into, item, index)`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:458`

### ItemUnarchived

```cpp
virtual status_t ItemUnarchived(const BMessage* from, BLayoutItem* item, int32 index);
```

Returns the status from `BAbstractLayout::ItemUnarchived(from, item, index)`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:466`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool children = …);
```

Calls `fLocalLayouter->InvalidateLayout()`. `children` is not read.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:476`

### DoLayout

```cpp
virtual void DoLayout();
```

Calls `_ValidateMinMax()`, then `fLocalLayouter->Layout` with the
layout-area size after insets are subtracted. For each item,
`IsVisible()` false is skipped. A visible item gets
`GetItemDimensions`, then `ItemFrame`. Left and top insets are added to
all four edges of that frame, the frame is offset by the layout area's
left-top, and `AlignInFrame` is called. `ItemAt` is not checked for
`NULL`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:483`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Returns `BAbstractLayout::Perform(d, arg)`, which returns
`BLayout::Perform`. That chain ends at `BArchivable::Perform`.

Source: `src/kanso/kits/interface/TwoDimensionalLayout.cpp:1424`
