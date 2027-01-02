# BColumn

- Header: `<ColumnListView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One column of a `BColumnListView`. It knows its width, whether it is visible, and how to draw and compare the `BField` at its logical index. The base drawing and comparison do nothing, so a real column is a subclass (`BStringColumn` and the other types in `ColumnTypes.h`).

`AddColumn()` takes ownership. `RemoveColumn()` gives the object back without deleting it. The list deletes columns it still holds. The column destructor itself does nothing.

## Methods

### Constructor

```cpp
BColumn(float width, float minWidth, float maxWidth,
	alignment align = B_ALIGN_LEFT);
```

Stores the width, the limits, and `align`. The column starts visible and with a heading. It does not initialize the logical field index, the sort direction, or whether it wants field mouse events. Those are indeterminate until `AddColumn()`, `SetSortColumn()`, and `SetWantsEvents()`. `minWidth` and `maxWidth` are not applied here. `AddColumn()` clamps the width.

Source: `src/kanso/kits/interface/ColumnListView.cpp:710`

### Destructor

```cpp
~BColumn();
```

Does nothing. It does not unregister from a list. Destroying a column that is still in a list leaves the list holding the pointer.

Source: `src/kanso/kits/interface/ColumnListView.cpp:723`

### Width

```cpp
float Width() const;
```

Returns the stored width, in pixels.

Source: `src/kanso/kits/interface/ColumnListView.cpp:729`

### SetWidth

```cpp
void SetWidth(float width);
```

Stores `width` and nothing else. It does not clamp to the minimum or maximum, and it does not tell the list to redraw. `ResizeColumnToPreferred()` and the title view's resize path are what update the display.

Source: `src/kanso/kits/interface/ColumnListView.cpp:736`

### MinWidth

```cpp
float MinWidth() const;
```

Returns the minimum width stored by the constructor.

Source: `src/kanso/kits/interface/ColumnListView.cpp:743`

### MaxWidth

```cpp
float MaxWidth() const;
```

Returns the maximum width stored by the constructor.

Source: `src/kanso/kits/interface/ColumnListView.cpp:750`

### DrawTitle

```cpp
virtual void DrawTitle(BRect rect, BView* targetView);
```

Does nothing. A subclass paints the heading into `targetView` inside `rect`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:757`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* targetView);
```

Does nothing. A subclass paints `field` into `targetView` inside `rect`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:763`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Returns 0. A subclass returns less than zero when `field1` sorts before `field2`, and greater than zero the other way. The list uses this for `SetSortColumn()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:769`

### MouseMoved

```cpp
virtual void MouseMoved(BColumnListView* parent, BRow* row, BField* field,
	BRect fieldRect, BPoint point, uint32 buttons, int32 code);
```

Does nothing. The list calls it only when `WantsEvents()` is true, for a pointer moving over this column's field.

Source: `src/kanso/kits/interface/ColumnListView.cpp:533`

### MouseDown

```cpp
virtual void MouseDown(BColumnListView* parent, BRow* row, BField* field,
	BRect fieldRect, BPoint point, uint32 buttons);
```

Does nothing. The list calls it only when `WantsEvents()` is true.

Source: `src/kanso/kits/interface/ColumnListView.cpp:541`

### MouseUp

```cpp
virtual void MouseUp(BColumnListView* parent, BRow* row, BField* field);
```

Does nothing. The list calls it on mouse-up when a field mouse-down for this column was delivered.

Source: `src/kanso/kits/interface/ColumnListView.cpp:549`

### GetColumnName

```cpp
virtual void GetColumnName(BString* into) const;
```

Sets `into` to `"(Unnamed)"`. `into` is not checked for `NULL`. The column menu and the preferred-width measure use this string.

Source: `src/kanso/kits/interface/ColumnListView.cpp:776`

### GetPreferredWidth

```cpp
virtual float GetPreferredWidth(BField* field, BView* parent) const;
```

Returns the current `Width()`. `field` and `parent` are not read. `ResizeColumnToPreferred()` asks this for every visible row, adds the outline indent, and also measures the column name.

Source: `src/kanso/kits/interface/ColumnListView.cpp:783`

### IsVisible

```cpp
bool IsVisible() const;
```

Returns the visibility flag. A new column is visible.

Source: `src/kanso/kits/interface/ColumnListView.cpp:790`

### SetVisible

```cpp
void SetVisible(bool);
```

If the column has been added to a list and the flag would change, calls `BColumnListView::SetColumnVisible()` for this column. That is what stores the flag and redraws. If the column is not in a list, this method does not store `visible`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:797`

### WantsEvents

```cpp
bool WantsEvents() const;
```

Returns the flag set by `SetWantsEvents()`. The constructor does not set it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:833`

### SetWantsEvents

```cpp
void SetWantsEvents(bool);
```

Stores whether the list should deliver field mouse events to this column. Does not redraw.

Source: `src/kanso/kits/interface/ColumnListView.cpp:840`

### ShowHeading

```cpp
bool ShowHeading() const;
```

Returns whether the title view treats this column as having a heading. A new column does. A heading is what the user clicks to resize or drag.

Source: `src/kanso/kits/interface/ColumnListView.cpp:805`

### SetShowHeading

```cpp
void SetShowHeading(bool);
```

Stores the flag. Does not redraw.

Source: `src/kanso/kits/interface/ColumnListView.cpp:812`

### Alignment

```cpp
alignment Alignment() const;
```

Returns the alignment stored by the constructor or `SetAlignment()`. The base class does not use it when drawing.

Source: `src/kanso/kits/interface/ColumnListView.cpp:819`

### SetAlignment

```cpp
void SetAlignment(alignment);
```

Stores the alignment. Does not redraw.

Source: `src/kanso/kits/interface/ColumnListView.cpp:826`

### LogicalFieldNum

```cpp
int32 LogicalFieldNum() const;
```

Returns the logical field index. `AddColumn()` is what stores it. Before that, the constructor has not set it. Rows use this index in `GetField()` and `SetField()`, not the column's position on screen.

Source: `src/kanso/kits/interface/ColumnListView.cpp:847`

### AcceptsField

```cpp
virtual bool AcceptsField(const BField* field) const;
```

Returns true. `field` is not read. `BRow::SetField()` calls this when the row is already in a list. A subclass that returns false causes `debugger()` with the column type, the field type, and the index. Do not call this base from that override if a rejected field should fail: the base accepts everything.

Source: `src/kanso/kits/interface/ColumnListView.cpp:854`
