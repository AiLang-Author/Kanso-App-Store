# BGroupLayout

- Header: `<GroupLayout.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BGroupLayout` leaves
out. A horizontal group is one row of visible items. A vertical group
is one column.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Builds a `BArchiver` on `into` and calls
`BTwoDimensionalLayout::Archive(into, deep)`. On `B_OK` it adds
`"BGroupLayout:vertical"` as true when `fOrientation` is `B_VERTICAL`.
It returns `Finish()` of that status.

Source: `src/kanso/kits/interface/GroupLayout.cpp:190`

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* into) const;
```

Returns the status from `BTwoDimensionalLayout::AllArchived(into)`.

Source: `src/kanso/kits/interface/GroupLayout.cpp:203`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Returns the status from `BTwoDimensionalLayout::AllUnarchived(from)`.

Source: `src/kanso/kits/interface/GroupLayout.cpp:210`

### ItemArchived

```cpp
virtual status_t ItemArchived(BMessage* into, BLayoutItem* item, int32 index) const;
```

Adds `"BGroupLayout:item:weight"` with the item's layout-data weight.
`index` is not read. A `NULL` item or missing layout data is not
checked before the weight is read.

Source: `src/kanso/kits/interface/GroupLayout.cpp:226`

### ItemUnarchived

```cpp
virtual status_t ItemUnarchived(const BMessage* from, BLayoutItem* item, int32 index);
```

`FindFloat("BGroupLayout:item:weight", index, &weight)`. On `B_OK` that
weight is stored on the item's layout data. The find status is
returned. A missing layout data is not checked.

Source: `src/kanso/kits/interface/GroupLayout.cpp:234`

### ItemAdded

```cpp
virtual bool ItemAdded(BLayoutItem* item, int32 atIndex);
```

`SetLayoutData(new(nothrow) ItemLayoutData)` and returns whether
`LayoutData()` is not `NULL`. `atIndex` is not read.

Source: `src/kanso/kits/interface/GroupLayout.cpp:248`

### ItemRemoved

```cpp
virtual void ItemRemoved(BLayoutItem* item, int32 fromIndex);
```

When the item has `ItemLayoutData`, sets the item's layout data to
`NULL` and deletes that data. `fromIndex` is not read.

Source: `src/kanso/kits/interface/GroupLayout.cpp:256`

### PrepareItems

```cpp
virtual void PrepareItems(orientation orientation);
```

Empties `fVisibleItems` and appends every `ItemAt(i)` for which
`IsVisible()` is true. `orientation` is not read. `ItemAt` is not
checked for `NULL`.

Source: `src/kanso/kits/interface/GroupLayout.cpp:266`

### InternalCountColumns

```cpp
virtual int32 InternalCountColumns();
```

Returns `fVisibleItems.CountItems()` when `fOrientation` is
`B_HORIZONTAL`, and `1` otherwise.

Source: `src/kanso/kits/interface/GroupLayout.cpp:280`

### InternalCountRows

```cpp
virtual int32 InternalCountRows();
```

Returns `fVisibleItems.CountItems()` when `fOrientation` is
`B_VERTICAL`, and `1` otherwise.

Source: `src/kanso/kits/interface/GroupLayout.cpp:287`

### GetColumnRowConstraints

```cpp
virtual void GetColumnRowConstraints(orientation orientation, int32 index, ColumnRowConstraints* constraints);
```

When `index` is inside `fVisibleItems`, sets `min` to `-1`, `max` to
`B_SIZE_UNLIMITED`, and `weight` from that item's layout data, or `1`
when the data is missing. `orientation` is not read. An index outside
the visible list leaves `constraints` unchanged.

Source: `src/kanso/kits/interface/GroupLayout.cpp:294`

### GetItemDimensions

```cpp
virtual void GetItemDimensions(BLayoutItem* item, Dimensions* dimensions);
```

Looks up `item` in `fVisibleItems`. A missing item returns without
writing `dimensions`. A horizontal group sets `x` to that index, `y` to
`0`, and both spans to `1`. A vertical group sets `y` to that index,
`x` to `0`, and both spans to `1`.

Source: `src/kanso/kits/interface/GroupLayout.cpp:310`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Returns the status from `BTwoDimensionalLayout::Perform(d, arg)`.

Source: `src/kanso/kits/interface/GroupLayout.cpp:338`
