# BColumnListView

- Header: `<ColumnListView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A scrollable list with a title row, one column object per column, and a tree of `BRow` objects. It is a `BView` and a `BInvoker`. The outline and the titles are child views. The vertical scroll bar tracks the outline. The horizontal scroll bar tracks the titles.

The list owns columns it still holds, and deletes them in its destructor. It owns rows until `RemoveRow()` or `RemoveRows()`. `Clear()` and the outline's destructor delete the rows that remain, including nested ones. `RemoveRow()` does not delete the row or its children.

Selection starts as `B_MULTIPLE_SELECTION_LIST`. Sorting is enabled, with no sort columns, so new rows are appended until `SetSortColumn()`. Column interaction starts with move, resize, popup, and remove all allowed. The latch column is 15 pixels. The view forces `B_WILL_DRAW`, `B_FRAME_EVENTS`, and `B_FULL_UPDATE_ON_RESIZE`.

A click on a row, outside the latch, makes it the focus row. Without Control the other rows are cleared first. Control toggles that row. Shift, in multiple mode, selects the range from the anchor. The selection message is sent. A second click that barely moves calls `ItemInvoked()`, which sends the invocation message. A click on a latch toggles `ExpandOrCollapse()` and does not change the selection. Enter sends the invocation message.

## Methods

### Constructor

```cpp
BColumnListView(BRect rect, const char* name, uint32 resizingMode,
	uint32 flags, border_style = B_NO_BORDER,
	bool showHorizontalScrollbar = true);
BColumnListView(const char* name, uint32 flags,
	border_style = B_NO_BORDER, bool showHorizontalScrollbar = true);
```

Both build the title, the outline, and the scroll bars. A non-positive frame is treated as 100 by 100 while laying out those children. The background is transparent. Colors come from the list and control colors. The horizontal bar is hidden when `showHorizontalScrollbar` is false. The frame form does not add `B_SUPPORTS_LAYOUT`. The form without a frame does, because that `BView` constructor does.

`border` is `B_NO_BORDER`, `B_PLAIN_BORDER`, or `B_FANCY_BORDER`. Even `B_NO_BORDER` draws a one-pixel left and top line. Plain and no-border inset the children by one pixel. Fancy insets by two.

Source: `src/kanso/kits/interface/ColumnListView.cpp:863`, `src/kanso/kits/interface/ColumnListView.cpp:880`

### Destructor

```cpp
~BColumnListView();
```

Deletes every column still in the list. Rows are deleted later, when the child outline is destroyed. Remove a row first if the caller must keep it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:895`

### InitiateDrag

```cpp
virtual bool InitiateDrag(BPoint, bool wasSelected);
```

Returns false. The arguments are not read. A subclass can start a drag and return true.

Source: `src/kanso/kits/interface/ColumnListView.cpp:903`

### MessageDropped

```cpp
virtual void MessageDropped(BMessage*, BPoint point);
```

Does nothing. A dropped message on the outline is delivered here, in outline coordinates.

Source: `src/kanso/kits/interface/ColumnListView.cpp:910`

### ExpandOrCollapse

```cpp
virtual void ExpandOrCollapse(BRow* row, bool expand);
```

Sets whether `row` is expanded. `NULL`, or a row already in that state, returns. When the row is on an open branch, the content height grows or shrinks by the open subtree, the outline from that row down is invalidated, and the vertical scroll bar is updated. A collapsed row that held the focus becomes the focus. Keyboard open and close call this on the list, so an override replaces that path.

Source: `src/kanso/kits/interface/ColumnListView.cpp:916`

### Invoke

```cpp
virtual status_t Invoke(BMessage* message = NULL);
```

Sends `message`, or the invocation message when `message` is `NULL`, through `BInvoker::Invoke()`. A missing message returns `B_BAD_VALUE`. The send does not add `when`, `source`, or `be:value`. The status is returned.

Source: `src/kanso/kits/interface/ColumnListView.cpp:923`

### ItemInvoked

```cpp
virtual void ItemInvoked();
```

Calls `Invoke()`. A double-click on a row and the Enter key use this.

Source: `src/kanso/kits/interface/ColumnListView.cpp:933`

### SetInvocationMessage

```cpp
virtual void SetInvocationMessage(BMessage* message);
```

`SetMessage(message)`. The invoker deletes the previous message and owns this one. `NULL` clears it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:940`

### InvocationMessage

```cpp
BMessage* InvocationMessage() const;
```

Returns the invocation message, or `NULL`. The list owns it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:947`

### InvocationCommand

```cpp
uint32 InvocationCommand() const;
```

Returns `what` of the invocation message, or 0 when there is none. This is `BInvoker::Command()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:954`

### FocusRow

```cpp
BRow* FocusRow() const;
```

Returns the focus row, or `NULL`. The focus row is not always a selected row.

Source: `src/kanso/kits/interface/ColumnListView.cpp:961`

### SetFocusRow

```cpp
void SetFocusRow(int32 index, bool select = false);
void SetFocusRow(BRow* row, bool select = false);
```

The index form calls the row form with `RowAt(index)`, which is a root row, not a flat visual index. `NULL` does nothing. When `select` is true the row is added to the selection. If it was already the focus, the method then returns and does not send the selection message. Otherwise it invalidates the old and new focus rectangles and calls `SelectionChanged()`, even when `select` is false.

Source: `src/kanso/kits/interface/ColumnListView.cpp:968`, `src/kanso/kits/interface/ColumnListView.cpp:975`

### SetMouseTrackingEnabled

```cpp
void SetMouseTrackingEnabled(bool);
```

Stores whether the outline tracks the pointer for a drop line. Turning it off erases a drop line that is showing.

Source: `src/kanso/kits/interface/ColumnListView.cpp:982`

### SelectionMode

```cpp
list_view_type SelectionMode() const;
```

Returns the mode. A new list is `B_MULTIPLE_SELECTION_LIST`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:989`

### Deselect

```cpp
void Deselect(BRow* row);
```

Unlinks `row` from the selection and invalidates the outline. `NULL`, and a row that is not selected, do nothing. Does not call `SelectionChanged()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:996`

### AddToSelection

```cpp
void AddToSelection(BRow* row);
```

Links `row` at the front of the selection. `NULL`, and a row already selected, do nothing. In `B_SINGLE_SELECTION_LIST` the previous selection is cleared first, and that clear also does not send the selection message. Invalidates the row when it is on screen. Does not call `SelectionChanged()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1003`

### DeselectAll

```cpp
void DeselectAll();
```

Unlinks every selected row. Invalidates selected rows that are currently in the visible area. Does not call `SelectionChanged()`. `SetSelectionMode()` starts by doing this.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1010`

### CurrentSelection

```cpp
BRow* CurrentSelection(BRow* lastSelected = 0) const;
```

Walks the selection list. `NULL` returns the first selected row, or `NULL` when none are selected. A row returns the selected row after it, or `NULL` at the end. The order is the order rows were linked, not the visual order.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1017`

### SelectionChanged

```cpp
virtual void SelectionChanged();
```

If a selection message is set, `Invoke()` sends that message. Clicks and `SetFocusRow()` call this. `AddToSelection()`, `Deselect()`, and `DeselectAll()` do not.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1024`

### SetSelectionMessage

```cpp
virtual void SetSelectionMessage(BMessage* message);
```

Replaces the selection message. The same pointer returns without deleting. Otherwise the old message is deleted and the list owns the new one. `NULL` clears it. Does not send it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1032`

### SelectionMessage

```cpp
BMessage* SelectionMessage();
```

Returns the selection message, or `NULL`. The list owns it.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1043`

### SelectionCommand

```cpp
uint32 SelectionCommand() const;
```

Returns `what` of the selection message, or 0 when there is none.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1050`

### SetSelectionMode

```cpp
void SetSelectionMode(list_view_type type);
```

Clears the selection, then stores `type`. Does not call `SelectionChanged()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1060`

### SetSortingEnabled

```cpp
void SetSortingEnabled(bool);
```

Stores the flag, empties the sort-column list, and invalidates the titles so the sort arrows disappear. Both true and false clear the columns. It does not sort.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1067`

### SortingEnabled

```cpp
bool SortingEnabled() const;
```

Returns the flag. A new list returns true.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1077`

### SetSortColumn

```cpp
void SetSortColumn(BColumn* column, bool add, bool ascending);
```

Returns immediately when sorting is disabled. When `add` is false, the sort list is emptied first. `column` is appended if it is not already there, and its direction is set from `ascending`. The titles are invalidated and a sort thread is started. The thread does nothing until the view is attached to a window. `AttachedToWindow()` starts it again when sorting is enabled.

The thread sorts every sibling list, including children, down to a stack of 1024. Comparison walks the sort columns in order and calls `CompareFields()` on the fields at each column's logical index. A missing field compares equal for that column. A descending column negates the result. The first non-zero result wins.

If a sort thread is already running, the window is unlocked, the thread is cancelled and joined, and the window is locked again. If that lock fails, no new sort is started.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1084`

### ClearSortColumns

```cpp
void ClearSortColumns();
```

Empties the sort list and invalidates the titles. Does not disable sorting and does not reorder rows.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1102`

### AddStatusView

```cpp
void AddStatusView(BView* view);
```

Puts `view` in the bottom left, no wider than half the list, and shrinks the horizontal scroll bar to match. The view is resized to the scroll-bar height and added as a child. `Window()` is used with no `NULL` check, so the list must already be attached. A second call replaces `fStatusView` without removing the first view.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1111`

### RemoveStatusView

```cpp
BView* RemoveStatusView();
```

Removes the status view, gives its width back to the horizontal scroll bar, and returns it. The caller owns the returned view. `NULL` when there is none. `Window()` is used with no `NULL` check when a view is present.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1141`

### AddColumn

```cpp
void AddColumn(BColumn* column, int32 logicalFieldIndex);
```

Requires a column. Stores the list pointer and `logicalFieldIndex` on it. A column already using that index is removed first, not deleted. The width is clamped to the column's minimum and maximum. The column is appended and the title view is told. The list owns it. The index is the field index on each row, not the on-screen position. On-screen order is the order of `AddColumn()` and `MoveColumn()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1159`

### MoveColumn

```cpp
void MoveColumn(BColumn* column, int32 index);
```

Requires a column. Removes it from the column list and inserts it at `index`. `-1` appends. This is the on-screen order. The logical field index does not change.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1186`

### RemoveColumn

```cpp
void RemoveColumn(BColumn* column);
```

If `column` is in the list, hides it, updates the window when there is one, and removes it from the list. Does not delete it and does not clear its list pointer. The caller owns it again. A column that is not in the list is left alone.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1194`

### CountColumns

```cpp
int32 CountColumns() const;
```

Returns how many columns are in the list, hidden ones included.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1206`

### ColumnAt

```cpp
BColumn* ColumnAt(int32 index) const;
BColumn* ColumnAt(BPoint point) const;
```

The index form returns the column at that on-screen slot, or `NULL`. Hidden columns occupy a slot. The point form walks visible columns from the latch margin and returns the one whose horizontal span contains `point.x`, or `NULL`. `point.y` is not read.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1213`, `src/kanso/kits/interface/ColumnListView.cpp:1220`

### SetColumnVisible

```cpp
void SetColumnVisible(BColumn* column, bool isVisible);
void SetColumnVisible(int32, bool);
```

The column form tells the title view. A `NULL` column is not checked. The title view stores the flag and invalidates the title and the outline from that column to the right, and updates the horizontal scroll bar. The same flag returns immediately. The index form calls `BColumn::SetVisible()` on `ColumnAt`. An empty slot does nothing. `SetVisible()` only forwards when the column is in a list and the flag would change.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1240`, `src/kanso/kits/interface/ColumnListView.cpp:1247`

### IsColumnVisible

```cpp
bool IsColumnVisible(int32) const;
```

Returns whether the column at that on-screen index is visible. An empty slot returns false.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1256`

### SetColumnFlags

```cpp
void SetColumnFlags(column_flags flags);
```

Replaces the title-interaction flags. The default is move, resize, popup, and remove together.

`B_ALLOW_COLUMN_POPUP`: a secondary click opens a menu of column names and toggles visibility. `B_ALLOW_COLUMN_RESIZE`: a drag at a heading's right edge resizes that column when its maximum is greater than its minimum. A double-click or a tertiary click there sizes it to the preferred width. `B_ALLOW_COLUMN_MOVE`: dragging a heading inside the title moves the column. `B_ALLOW_COLUMN_REMOVE`: dragging a heading out of the title hides the column. A column with `ShowHeading()` false is not resized or dragged.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1267`

### ResizeColumnToPreferred

```cpp
void ResizeColumnToPreferred(int32 index);
```

An empty slot returns. Otherwise the width becomes the preferred width: the widest `GetPreferredWidth()` of the rows on open branches, plus outline indent, and at least the column name, clamped to the column's minimum and maximum. The title and the outline are invalidated.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1274`

### ResizeAllColumnsToPreferred

```cpp
void ResizeAllColumnsToPreferred();
```

Calls `ResizeColumnToPreferred()` for every on-screen index, hidden columns included.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1293`

### RowAt

```cpp
const BRow* RowAt(int32 index, BRow* parent = 0) const;
BRow* RowAt(int32 index, BRow* parent = 0);
const BRow* RowAt(BPoint) const;
BRow* RowAt(BPoint);
```

The index forms return child `index` of `parent`, or a root row when `parent` is `NULL`. A parent with no children, or a bad index, returns `NULL`. Collapsed children are still returned. This index is not a flat visual index.

The point forms use `y` only, in the outline view. They walk rows on open branches from the top of the content and return the row whose vertical span contains `y`, or `NULL`. Both out-parameters inside that walk are always passed, so the walk runs.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1302`, `src/kanso/kits/interface/ColumnListView.cpp:1312`, `src/kanso/kits/interface/ColumnListView.cpp:1322`, `src/kanso/kits/interface/ColumnListView.cpp:1331`

### GetRowRect

```cpp
bool GetRowRect(const BRow* row, BRect* _rect) const;
```

Writes the row's content rectangle and returns true when the row is on an open branch. The rectangle uses the outline's current visible left and right, and the row's stacked top and height. A row under a collapsed parent returns false and does not write `_rect`. `_rect` is not checked for `NULL`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1340`

### FindParent

```cpp
bool FindParent(BRow* row, BRow** _parent, bool* _isVisible) const;
```

Returns false when `row` or `_parent` is `NULL`. Otherwise writes the parent pointer. The return is true only when that parent is not `NULL`, so a root row returns false with a `NULL` parent. When `_isVisible` is not `NULL`, it is set true unless some ancestor is collapsed. That is the open-branch test, not whether the row is inside the viewport.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1347`

### IndexOf

```cpp
int32 IndexOf(BRow* row);
```

Returns the index of `row` among its siblings. A root is indexed in the root list. `NULL` returns `B_ERROR`. A child whose parent has no child list hits an assert. A missing row returns the list's "not found" index, which is -1.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1354`

### CountRows

```cpp
int32 CountRows(BRow* parent = 0) const;
```

Returns the number of root rows, or the number of direct children of `parent`. A parent with no children returns 0. Grandchildren are not included. Collapsed children are included.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1361`

### AddRow

```cpp
void AddRow(BRow* row, BRow* parent = NULL);
void AddRow(BRow* row, int32 index, BRow* parent = NULL);
```

The first form appends by calling the second with index -1. `NULL` returns. Before insertion the row's child pointer is set to `NULL`, so children it already had are not deleted and are no longer reached. The row's list pointer is set and its fields are checked.

When sorting is enabled and at least one sort column is set, `index` is ignored and the row is inserted by the sort comparison. Otherwise a negative index, or an index past the end, appends. The parent's child list is created if needed. The content height grows when the parent is `NULL` or expanded. The outline scrolls its bits and invalidates the new row when it is on an open branch. The first child of a parent invalidates the parent so the latch appears.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1373`, `src/kanso/kits/interface/ColumnListView.cpp:1380`

### AddRows

```cpp
void AddRows(BList* rows, int32 index, BRow* parent = NULL);
```

Sets each row's list pointer, clears its child pointer, and checks its fields, from last to first. Then inserts them at `index` under `parent`. An empty list returns. If `parent` is not `NULL` and it has no child list yet, the child pointer is dereferenced before any row is added. The rows in `rows` are not deleted. The list does not take the `BList` object.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1390`

### ScrollTo

```cpp
void ScrollTo(const BRow* Row);
void ScrollTo(BPoint point);
```

The row form, when the row is on an open branch, scrolls the outline so the row meets the top or the bottom of the view. A row that is already fully visible, or not found, does not scroll. The point form scrolls the outline to `point`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1488`, `src/kanso/kits/interface/ColumnListView.cpp:1495`

### RemoveRow

```cpp
void RemoveRow(BRow* row);
```

Takes `row` out of its parent, or out of the root list. Does not delete the row or its children. `NULL` returns. Adjusts the content height and the scroll bar when the row was on an open branch, and invalidates from the row to the bottom. The last child of a parent deletes that parent's child list and drops the latch. If the focus row disappeared, the focus moves to the parent. A selected row is unlinked and `SelectionChanged()` runs. The row's list pointer is then cleared.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1404`

### RemoveRows

```cpp
void RemoveRows(BList* rows);
```

Removes every row in `rows`. Does not delete them. An empty list returns. Every row must have the same parent. A mix calls `debugger()` and returns without removing any. The same height, latch, focus, and selection updates as `RemoveRow()` are done for the group. Each row's list pointer is cleared.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1415`

### UpdateRow

```cpp
void UpdateRow(BRow* row);
```

`NULL` does nothing. If the row is out of order with its previous or next sibling under the current sort, the whole sibling list is sorted again. Otherwise, when the row is on an open branch, its rectangle is invalidated.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1427`

### SwapRows

```cpp
bool SwapRows(int32 index1, int32 index2, BRow* parentRow1 = NULL,
	BRow* parentRow2 = NULL);
```

Returns false when either parent list is missing or either index does not hold a row. A `NULL` parent means the root list. On success it replaces index `index2` in the first list with the first row, then index `index1` in the second list with the second row, invalidates the union of the two row rectangles, and returns true. When both parents are the same list, that pair of replaces swaps the two slots. When the parents differ, index `index2` is applied to the first list and index `index1` to the second, and neither row is removed from its original slot first.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1434`

### Clear

```cpp
void Clear();
```

Clears the selection, drops the focus, and deletes every row. Child lists are deleted with their rows. The root container is kept. The scroll bar is reset and the outline is invalidated.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1502`

### InvalidateRow

```cpp
void InvalidateRow(BRow* row);
```

Asks `GetRowRect()` for `row` and, when that rectangle intersects the visible area, invalidates it. The bool from `GetRowRect()` is ignored. If the row is not found, the rectangle was not written.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1509`

### GetFont

```cpp
void GetFont(BFont* font) const;
void GetFont(ColumnListViewFont fontIndex, BFont* font) const;
```

The one-argument form is `BView::GetFont()`, inline in the header. The index form copies the outline font for `B_FONT_ROW` and the title font for `B_FONT_HEADER`. Any other index asserts. `font` is not checked.

Source: `src/kanso/libs/include/kanso/interface/ColumnListView.h:344`, `src/kanso/kits/interface/ColumnListView.cpp:1549`

### SetFont

```cpp
virtual void SetFont(const BFont* font, uint32 mask = B_FONT_ALL);
void SetFont(ColumnListViewFont fontIndex, const BFont* font,
	uint32 mask = B_FONT_ALL);
```

The virtual form sets the same font on the outline and the title. The comment in the source marks that form deprecated. The index form sets `B_FONT_ROW` on the outline or `B_FONT_HEADER` on the title. Any other index asserts.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1521`, `src/kanso/kits/interface/ColumnListView.cpp:1529`

### SetHighColor

```cpp
virtual void SetHighColor(rgb_color);
```

Calls `BView::SetHighColor()`. Does not invalidate. A redraw was removed because it refreshed without stopping.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1612`

### SetSelectionColor

```cpp
void SetSelectionColor(rgb_color);
```

Stores the color as `B_COLOR_SELECTION` and marks the palette custom, so later system color changes do not replace it. Does not invalidate.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1623`

### SetBackgroundColor

```cpp
void SetBackgroundColor(rgb_color);
```

Stores the color as `B_COLOR_BACKGROUND`, marks the palette custom, and invalidates the outline.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1631`

### SetEditColor

```cpp
void SetEditColor(rgb_color);
```

Stores the color as `B_COLOR_EDIT_BACKGROUND` and marks the palette custom. Does not invalidate.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1641`

### SelectionColor

```cpp
const rgb_color SelectionColor() const;
```

Returns the selection color stored in the palette.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1649`

### BackgroundColor

```cpp
const rgb_color BackgroundColor() const;
```

Returns the background color stored in the palette.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1656`

### EditColor

```cpp
const rgb_color EditColor() const;
```

Returns the edit background color stored in the palette.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1663`

### SetColor

```cpp
void SetColor(ColumnListViewColor colorIndex, rgb_color color);
```

Stores `color` at `colorIndex` and marks the palette custom. An index below 0 is treated as 0. An index at or above `B_COLOR_TOTAL` is treated as the last slot. Both of those cases assert. Does not invalidate.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1568`

### ResetColors

```cpp
void ResetColors();
```

Clears the custom-palette flag, reloads the colors below, and invalidates the list.

`B_COLOR_BACKGROUND` and `B_COLOR_TEXT` are the list background and item text. `B_COLOR_SELECTION` and `B_COLOR_SELECTION_TEXT` are the selected list colors. `B_COLOR_NON_FOCUS_SELECTION` is the same selected background. `B_COLOR_ROW_DIVIDER` is that background darkened. `B_COLOR_EDIT_BACKGROUND` is the selected background darkened, with alpha 180. `B_COLOR_EDIT_TEXT` is the selected item text. Header background and text are the control background and panel text. Separator line and border are the list item text. While the palette is custom, this reload is skipped, including from `B_COLORS_UPDATED`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1586`

### Color

```cpp
rgb_color Color(ColumnListViewColor colorIndex) const;
```

Returns the stored color. The same out-of-range handling as `SetColor()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1595`

### SuggestTextPosition

```cpp
BPoint SuggestTextPosition(const BRow* row, const BColumn* column = NULL) const;
```

A point inside `GetFieldRect()`, eight pixels in from the left, on the text baseline of the outline font. `column` `NULL` uses the whole row rectangle from `GetFieldRect()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1670`

### GetFieldRect

```cpp
BRect GetFieldRect(const BRow* row, const BColumn* column) const;
```

Starts from the row rectangle. When `column` is not `NULL`, walks visible columns from the latch margin and, on a match, sets left and right to that column. A column that is not found leaves the row rectangle unchanged. Hidden columns are skipped and do not take space.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1684`

### SetLatchWidth

```cpp
void SetLatchWidth(float width);
```

Stores the latch width and invalidates the list. The column geometry uses the greater of this width and 15.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1710`

### LatchWidth

```cpp
float LatchWidth() const;
```

Returns the latch width. A new list returns 15.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1718`

### DrawLatch

```cpp
virtual void DrawLatch(BView* view, BRect frame, LatchType type, BRow* row);
```

Draws the disclosure box into `view`. The box is inset inside `frame`. `B_OPEN_LATCH` is a rectangle and a horizontal stroke. `B_CLOSED_LATCH` adds a vertical stroke. `B_PRESSED_LATCH` is the open mark, plus the vertical stroke, inverted. `B_NO_LATCH` draws nothing. The stroke is black on a light high color and white otherwise. The high color is restored. `row` is not read.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1724`

### MakeFocus

```cpp
virtual void MakeFocus(bool isfocus = true);
```

When the border is not `B_NO_BORDER`, invalidates the list and sets the scroll-bar border highlight to `isfocus`. Then calls `BView::MakeFocus()`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1810`

### SaveState

```cpp
void SaveState(BMessage* archive);
```

Empties `archive`, then writes each column's logical id (`"ID"`), width (`"width"`), and visibility (`"visible"`), in on-screen order. Writes `"sortingenabled"`. When sorting is enabled, also writes each sort column's id (`"sortID"`) and direction (`"sortascending"`). `archive` is not checked.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2031`

### LoadState

```cpp
void LoadState(BMessage* archive);
```

For each stored `"ID"`, the matching column is moved to that on-screen index, then its width and visibility are applied when those fields exist. When `"sortingenabled"` exists, `SetSortingEnabled()` is called, which clears the current sort, and each stored sort id is passed to `SetSortColumn()` with `add` true. Columns that are not in the message stay where they are. `archive` is not checked.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2054`

### ScrollView

```cpp
BView* ScrollView() const;
```

Returns the outline child, inline in the header. That is the view the vertical scroll bar targets.

Source: `src/kanso/libs/include/kanso/interface/ColumnListView.h:381`

### SetEditMode

```cpp
void SetEditMode(bool state);
```

Stores `state` on the outline and the title. While it is true, a selected row is filled with `B_COLOR_EDIT_BACKGROUND` instead of the selection color, and the focus rectangle is not stroked. The title ignores mouse down, move, and up. The outline still delivers field mouse events, and it skips latch and selection handling.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2090`

### Refresh

```cpp
void Refresh();
```

If the looper locks, invalidates the list and the outline, updates the vertical scroll bar, draws pending changes, and unlocks. If the lock fails, does nothing.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2098`

### MinSize

```cpp
virtual BSize MinSize();
```

Width 100. Height is the title height, at least 16 or the ceiling of the plain font size times 1.4, plus four horizontal scroll-bar heights. If the horizontal bar is showing, its height plus one is added. An explicit minimum replaces either side that is set. The border is not included.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2111`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Starts from `MinSize()` and adds twenty plain-font sizes of height. With at least one column, the width is the current column widths, including hidden columns, plus the title margins and the space the border and vertical bar take in the current bounds. No columns keeps the minimum width. An explicit preferred size replaces either side that is set.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2127`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Unlimited on both axes, unless an explicit maximum sets a side.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2161`

### MessageReceived

```cpp
virtual void MessageReceived(BMessage* message);
```

A mouse-wheel message that does not already contain `"be:clvhandled"` gets that bool set to true and is given to the outline, then returns. `B_COLORS_UPDATED` reloads the palette when it is not custom. Everything else, including a wheel message already marked, goes to `BView`.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1824`

### KeyDown

```cpp
virtual void KeyDown(const char* bytes, int32 numBytes);
```

Reads `bytes[0]`. `numBytes` is not read. Left and right with Shift scroll the horizontal bar by its small step. Without Shift, left collapses the focus row or, if it is already closed, focuses and selects its parent. Right expands it or, if it is already open, moves the focus to the next row and selects it. Up and down move the focus. Control keeps the selection from following. Shift extends the range when the mode is multiple. Page up and page down scroll the vertical bar by its large step. Option also moves the focus into the new visible area. Enter calls `Invoke()`. Space toggles the focus row, or selects a range when Shift is down. `+` toggles the focus row open. Any other byte goes to `BView::KeyDown()`. A missing focus row makes left and right with no Shift do nothing.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1846`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

If the invoker has no target, the target becomes the window. If sorting is enabled, starts the sort thread.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1962`

### WindowActivated

```cpp
virtual void WindowActivated(bool active);
```

Invalidates the outline and the list, then calls `BView::WindowActivated()`. Selection and focus drawing depend on the window being active. `active` is not read here.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1972`

### Draw

```cpp
virtual void Draw(BRect updateRect);
```

Draws the scroll-view frame. When the list is focused and `Window()` is active, the frame is focused. `B_NO_BORDER` still strokes the left and top edges in a darkened panel color, and those strokes are not marked focused. A status view gets a second frame clipped around it. `Window()` is not checked.

Source: `src/kanso/kits/interface/ColumnListView.cpp:1984`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants = false);
```

Does nothing. `descendants` is not read.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2169`

### DoLayout

```cpp
virtual void DoLayout();
```

Returns immediately unless `B_SUPPORTS_LAYOUT` is set. Otherwise moves and resizes the title, the outline, and both scroll bars from the current bounds. A status view is kept to the scroll-bar height and at most half the width, and the horizontal bar starts after it. The vertical scroll range is updated.

Source: `src/kanso/kits/interface/ColumnListView.cpp:2175`
