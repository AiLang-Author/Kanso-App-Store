# BRow

- Header: `<ColumnListView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One line in a `BColumnListView`, and the parent of any child rows hung under it. Fields are stored by logical column index. The list owns a row from `AddRow()` until `RemoveRow()`. `Clear()`, and destroying the list, delete the rows that are still in it. `RemoveRow()` does not.

The destructor deletes every field. It does not delete child rows. `AddRow()` on the list clears this row's child pointer before inserting it, so children must be added after the row is in the list.

## Methods

### Constructor

```cpp
BRow();
BRow(float height);
```

No parent, no children, not expanded, not selected. The first form sets the height to at least 16, or the ceiling of the plain font size times 1.4, whichever is larger. The second form stores `height` as given, including a value below 16.

Source: `src/kanso/kits/interface/ColumnListView.cpp:557`, `src/kanso/kits/interface/ColumnListView.cpp:571`

### Destructor

```cpp
~BRow();
```

Deletes every field stored on the row. Does not delete child rows, and does not remove itself from a list.

Source: `src/kanso/kits/interface/ColumnListView.cpp:584`

### HasLatch

```cpp
virtual bool HasLatch() const;
```

Returns true when the row has a child list. That is independent of `IsExpanded()`. The list draws a latch for a true result. An empty child list is dropped, so a row with no remaining children returns false.

Source: `src/kanso/kits/interface/ColumnListView.cpp:597`

### CountFields

```cpp
int32 CountFields() const;
```

Returns how many field slots the row has stored. A logical index that was never set does not count. An index past this value is not a stored field.

Source: `src/kanso/kits/interface/ColumnListView.cpp:604`

### GetField

```cpp
BField* GetField(int32 logicalFieldIndex);
const BField* GetField(int32 logicalFieldIndex) const;
```

Returns the field at `logicalFieldIndex`, or `NULL` when that slot is empty or the index is out of range. The row owns the field.

Source: `src/kanso/kits/interface/ColumnListView.cpp:611`, `src/kanso/kits/interface/ColumnListView.cpp:618`

### SetField

```cpp
void SetField(BField* field, int32 logicalFieldIndex);
```

If a field is already stored at `logicalFieldIndex`, deletes it. When the row is in a list, checks `field` with `BColumn::AcceptsField()` and invalidates the row. Then inserts `field` at that index. The row owns `field` when the insert succeeds.

An index greater than `CountFields()`, or a negative index, is rejected by the list and `field` is not stored and not deleted. When the row is in a list and no column has this logical index, the check still runs `AcceptsField()` on the last column. A false result enters the debugger. A true result, which the base column always returns, stores the field anyway.

Source: `src/kanso/kits/interface/ColumnListView.cpp:625`

### Height

```cpp
float Height() const;
```

Returns the height in pixels. Nothing in this class changes it after construction.

Source: `src/kanso/kits/interface/ColumnListView.cpp:640`

### IsExpanded

```cpp
bool IsExpanded() const;
```

Returns whether the child rows are open. A new row is not expanded. `BColumnListView::ExpandOrCollapse()` changes it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:647`

### IsSelected

```cpp
bool IsSelected() const;
```

Returns true when the row is linked into the list's selection. A selected row's previous-selection pointer is the selection sentinel or another selected row, so it is not `NULL`. A row that is not selected, including one not in a list, returns false.

Source: `src/kanso/kits/interface/ColumnListView.cpp:654`

### Invalidate

```cpp
void Invalidate();
```

If the row is in a list, asks that list to invalidate the row's rectangle. Otherwise does nothing.

Source: `src/kanso/kits/interface/ColumnListView.cpp:661`
