# BGridLayout

- Header: `<GridLayout.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BGridLayout` leaves
out. Row and column info is archived beside the two-dimensional layout.
`ItemAdded` allocates layout data and does not place the item in the
grid.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Builds a `BArchiver` and calls `BTwoDimensionalLayout::Archive`. While
that status stays `B_OK`, each row adds `"BGridLayout:rowweight"` and
then two `"BGridLayout:rowsizes"` floats, the minimum and the maximum.
Each column adds `"BGridLayout:columnweight"` and two
`"BGridLayout:columnsizes"` floats the same way. It returns `Finish()`
of the last status.

Source: `src/kanso/kits/interface/GridLayout.cpp:479`

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* into) const;
```

Returns the status from `BTwoDimensionalLayout::AllArchived(into)`.

Source: `src/kanso/kits/interface/GridLayout.cpp:505`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Returns the status from `BTwoDimensionalLayout::AllUnarchived(from)`.

Source: `src/kanso/kits/interface/GridLayout.cpp:512`

### ItemArchived

```cpp
virtual status_t ItemArchived(BMessage* into, BLayoutItem* item, int32 index) const;
```

Adds four `"BGridLayout:item:dimensions"` int32s: `x`, `y`, `width`,
`height`. `index` is not read. The layout data pointer is not checked
before those fields are read.

Source: `src/kanso/kits/interface/GridLayout.cpp:528`

### ItemUnarchived

```cpp
virtual status_t ItemUnarchived(const BMessage* from, BLayoutItem* item, int32 index);
```

Multiplies `index` by 4 and reads four `"BGridLayout:item:dimensions"`
int32s into `x`, `y`, `width`, and `height`. A failed find is returned.
The layout data is not checked. If those cells are not empty, the
result is `B_BAD_DATA`. `_InsertItemIntoGrid` failure returns
`B_NO_MEMORY`. A width above 1 increments `fMultiColumnItems`. A height
above 1 increments `fMultiRowItems`.

Source: `src/kanso/kits/interface/GridLayout.cpp:547`

### ItemAdded

```cpp
virtual bool ItemAdded(BLayoutItem* item, int32 atIndex);
```

`SetLayoutData(new(nothrow) ItemLayoutData)` and returns whether
`LayoutData()` is not `NULL`. A new `ItemLayoutData` starts at cell
`(0, 0)` with span `1` by `1`. This method does not write `fGrid`.
`atIndex` is not read.

Source: `src/kanso/kits/interface/GridLayout.cpp:588`

### ItemRemoved

```cpp
virtual void ItemRemoved(BLayoutItem* item, int32 fromIndex);
```

Reads the item's dimensions with no `NULL` check on the layout data,
clears the layout data, and deletes it. A span above 1 decrements
`fMultiColumnItems` or `fMultiRowItems`. Every cell of that rectangle
in `fGrid` is set to `NULL`. When the rectangle touched the last column
or the last row, empty columns and rows at the high end are dropped
with `_ResizeGrid`. `fromIndex` is not read.

Source: `src/kanso/kits/interface/GridLayout.cpp:596`

### HasMultiColumnItems

```cpp
virtual bool HasMultiColumnItems();
```

Returns whether `fMultiColumnItems` is greater than 0.

Source: `src/kanso/kits/interface/GridLayout.cpp:649`

### HasMultiRowItems

```cpp
virtual bool HasMultiRowItems();
```

Returns whether `fMultiRowItems` is greater than 0.

Source: `src/kanso/kits/interface/GridLayout.cpp:656`

### InternalCountColumns

```cpp
virtual int32 InternalCountColumns();
```

Returns the stored column count `fColumnCount`.

Source: `src/kanso/kits/interface/GridLayout.cpp:663`

### InternalCountRows

```cpp
virtual int32 InternalCountRows();
```

Returns the stored row count `fRowCount`.

Source: `src/kanso/kits/interface/GridLayout.cpp:670`

### GetColumnRowConstraints

```cpp
virtual void GetColumnRowConstraints(orientation orientation, int32 index, ColumnRowConstraints* constraints);
```

For `B_HORIZONTAL`, copies `MinColumnWidth`, `MaxColumnWidth`, and
`ColumnWeight` at `index`. Any other orientation copies
`MinRowHeight`, `MaxRowHeight`, and `RowWeight`. This function does not
test `index` or `constraints`.

Source: `src/kanso/kits/interface/GridLayout.cpp:677`

### GetItemDimensions

```cpp
virtual void GetItemDimensions(BLayoutItem* item, Dimensions* dimensions);
```

When the item has layout data, copies `data->dimensions` into
`dimensions`. With no data, `dimensions` is left unchanged.

Source: `src/kanso/kits/interface/GridLayout.cpp:693`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Returns the status from `BTwoDimensionalLayout::Perform(d, arg)`.

Source: `src/kanso/kits/interface/GridLayout.cpp:820`
