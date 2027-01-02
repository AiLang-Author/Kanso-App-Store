# BTextView

- Header: `<TextView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BTextView` leaves out.
They cover scripting, the layout size hooks, styled-run memory, and the
protected editing and drag hooks.

The window is not locked by any of these methods. They read and write the
text buffer, the style runs, and the selection.

## Methods

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* data);
```

Returns `B_BAD_VALUE` when `data` is `NULL`. Otherwise adds the suite name
`suite/vnd.Be-text-view` and a `BPropertyInfo` for that suite, then adds
`BView`'s suites.

The properties are `selection` (get and set), `Text` (count, get, and set
over a range), and `text_run_array` (get and set over a range). If adding
the suite name fails, the property info is not added and `BView` is not
asked. The same happens when adding the property info fails.

Source: `src/kanso/kits/interface/TextView.cpp:1068`

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

Binary-compatibility entry for the layout hooks. `data` is cast and is not
checked for `NULL`. Each matching code calls this class's method, not a
subclass override, and returns `B_OK`:

- `PERFORM_CODE_MIN_SIZE` (1000) stores `MinSize()`.
- `PERFORM_CODE_MAX_SIZE` (1001) stores `MaxSize()`.
- `PERFORM_CODE_PREFERRED_SIZE` (1002) stores `PreferredSize()`.
- `PERFORM_CODE_LAYOUT_ALIGNMENT` (1003) stores `LayoutAlignment()`.
- `PERFORM_CODE_HAS_HEIGHT_FOR_WIDTH` (1004) stores `HasHeightForWidth()`.
- `PERFORM_CODE_GET_HEIGHT_FOR_WIDTH` (1005) calls `GetHeightForWidth()`
  with the width in `data` and writes `min`, `max`, and `preferred` back.
- `PERFORM_CODE_SET_LAYOUT` (1006) calls `SetLayout()`.
- `PERFORM_CODE_LAYOUT_INVALIDATED` (1007) calls `LayoutInvalidated()`
  with `descendants` from `data`.
- `PERFORM_CODE_DO_LAYOUT` (1008) calls `DoLayout()`.

Any other code goes to `BView::Perform()`, which answers the same layout
codes with `BView`'s own methods, plus tool-tip and archive codes.

Source: `src/kanso/kits/interface/TextView.cpp:1087`

### SetRunArray

```cpp
void SetRunArray(int32 startOffset, int32 endOffset, const text_run_array* runs);
```

Cancels an in-progress input method, replaces styles, and redraws from
`startOffset` through `endOffset`.

`runs` must not be `NULL`. When the view is not stylable, the offsets are
ignored: the first run is applied to the whole text, and a `count` of 0
returns without changing anything. When it is stylable, each offset is
pinned to `0 .. TextLength()`. A run's `offset` is added to `startOffset`.
The run extends to the next run, or to `endOffset`.

Source: `src/kanso/kits/interface/TextView.cpp:1698`

### GetTextRegion

```cpp
void GetTextRegion(int32 startOffset, int32 endOffset, BRegion* outRegion) const;
```

Does nothing when `outRegion` is `NULL`. Otherwise empties `outRegion` and
pins both offsets to `0 .. TextLength()`. The region stays empty when the
pinned start is not before the pinned end.

The rectangles are in view coordinates, from `PointAt()`. A range on one
line is a single rectangle from the start point to one pixel before the end
point, and one line tall. A range that crosses lines takes the first line
from the start point to the right of the text rectangle (or of the view,
minus the right inset), the middle lines across that same width, and the
last line from the left of the text rectangle (or of the view, plus the
left inset) to one pixel before the end point.

Source: `src/kanso/kits/interface/TextView.cpp:2110`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `BView::ResizeToPreferred()`, which asks this view for
`GetPreferredSize()` and then `ResizeTo()` that. See `GetPreferredSize()`
for which size that actually is. It is not `PreferredSize()`.

Source: `src/kanso/kits/interface/TextView.cpp:2677`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

Rebuilds the cached sizes when they have been invalidated. A `NULL` pointer
is left alone.

Each side starts as the current bounds. It is replaced with the cached
minimum when the bounds are smaller than that minimum, or when
`B_SUPPORTS_LAYOUT` is set. The cached minimum is one line tall and three
line-heights wide, plus insets. With word wrap off, the minimum is also
raised to the widest line.

This does not return `PreferredSize()`. A layout-managed view is reported
at its minimum, not at the height of all of its text.

Source: `src/kanso/kits/interface/TextView.cpp:2684`

### AllocRunArray

```cpp
static text_run_array* AllocRunArray(int32 entryCount, int32* outSize = …);
```

Allocates a zeroed `text_run_array` of `entryCount` runs with `calloc()` and
sets `count`. Each run's `BFont` is constructed in place. The caller owns
the block and releases it with `FreeRunArray()`.

On success, `outSize` receives the byte size when it is not `NULL`. On
failure it is set to 0 and the result is `NULL`.

`entryCount` of 0 still returns a block whose `count` is 0, with no font
constructed. A negative `entryCount` makes the size calculation negative.
That value is passed to `calloc()` as a `size_t`, so the request is huge.

Source: `src/kanso/kits/interface/TextView.cpp:2896`

### CopyRunArray

```cpp
static text_run_array* CopyRunArray(const text_run_array* orig, int32 countDelta = …);
```

Allocates `countDelta` runs with `AllocRunArray()` and copies that many
entries from `orig` (offset, font, and color). `countDelta` is the number
of runs to copy, not an amount added to `orig->count`. The default is 0,
so `CopyRunArray(orig)` returns an array whose `count` is 0 and does not
read `orig`.

`orig` must not be `NULL` when `countDelta` is greater than 0, and
`countDelta` must not be greater than `orig->count`. A negative
`countDelta` follows `AllocRunArray()`. Returns `NULL` when the allocation
fails. The caller owns the result and releases it with `FreeRunArray()`.

Source: `src/kanso/kits/interface/TextView.cpp:2924`

### FreeRunArray

```cpp
static void FreeRunArray(text_run_array* array);
```

Returns immediately when `array` is `NULL`. Otherwise destroys each run's
`BFont` and `free()`s the block. The pointer must come from
`AllocRunArray()`, `CopyRunArray()`, or `UnflattenRunArray()`.

Source: `src/kanso/kits/interface/TextView.cpp:2940`

### FlattenRunArray

```cpp
static void* FlattenRunArray(const text_run_array* runArray, int32* _size = …);
```

`runArray` must not be `NULL`. Allocates a flat block with `malloc()` and
writes a big-endian magic, version, and run count. Each run stores its
offset, family name, style name, size, shear, and face, plus the red, green,
and blue of its color. The alpha byte in the block is always 255, not
`color.alpha`.

Returns `NULL` when `malloc()` fails, and then sets `*_size` to 0 when
`_size` is not `NULL`. On success `*_size` is the block's byte size. The
caller owns the pointer and releases it with `free()`, not
`FreeRunArray()`.

Source: `src/kanso/kits/interface/TextView.cpp:2955`

### UnflattenRunArray

```cpp
static text_run_array* UnflattenRunArray(const void* data, int32* _size = …);
```

`data` must not be `NULL`. The block's magic and version are read
big-endian. A mismatch returns `NULL` and, when `_size` is not `NULL`,
sets it to 0.

Otherwise allocates `count` runs. Family and style are applied in two
calls, so a missing family does not drop the style name. `SetFace()` is
called only when the stored face is not `B_REGULAR_FACE`. Color, including
alpha, is copied from the block. `FlattenRunArray()` always wrote 255 for
alpha.

On success `*_size` is the size of the new `text_run_array`, not the
number of input bytes read. The caller owns the result and releases it
with `FreeRunArray()`. Allocation failure returns `NULL` and sets `*_size`
to 0.

Source: `src/kanso/kits/interface/TextView.cpp:2999`

### InsertText

```cpp
virtual void InsertText(const char* text, int32 length, int32 offset, const text_run_array* runs);
```

Pins a negative `length` to 0 and pins `offset` to `0 .. TextLength()`.
A positive `length` inserts those bytes, shifts the line starts below
`offset`, and shifts the style runs after the run that contains
`offset - 1`. When `offset` is at or before `fSelEnd`, the selection is
collapsed to a caret at the old selection start plus `length`. An insert
after `fSelEnd` leaves the selection where it is.

When the view is stylable and `runs` is not `NULL`, those runs are applied
at the inserted range. `runs` of `NULL`, or a view that is not stylable,
applies the null style instead. A non-stylable view applies that style to
the whole text, not only the inserted range. This hook does not look at
`MaxBytes()`. It does not cancel an input method and it does not redraw.
The public `Insert()` does both of those around this hook, and it drops
the insert when the new length would pass `MaxBytes()`.

Source: `src/kanso/kits/interface/TextView.cpp:3050`

### DeleteText

```cpp
virtual void DeleteText(int32 fromOffset, int32 toOffset);
```

Pins both offsets to `0 .. TextLength()` and returns when the pinned
`fromOffset` is not before `toOffset`. Syncs the null style from
`fromOffset`, removes that byte range, and removes the line starts and
style runs inside it.

The selection is then shifted or clipped to the hole: a selection entirely
after the range moves back by the deleted length; one entirely inside
becomes a caret at `fromOffset`; one that starts inside and ends after
keeps the tail; one that starts before and ends inside ends at
`fromOffset`; one that covers the range keeps its start and loses the
deleted length. `fCaretOffset` is not changed.

The public `Delete()` calls this and then replaces the selection with a
caret derived from `fCaretOffset`, so the adjustment above is not what
`Delete()` leaves behind.

Source: `src/kanso/kits/interface/TextView.cpp:3090`

### Undo

```cpp
virtual void Undo(BClipboard* clipboard);
```

Does nothing when no undo buffer has been recorded. Otherwise asks that
buffer to undo or, if the last call already undid it, to redo, and flips
which of the two the next call will do.

`clipboard` is passed through. Redoing a cut locks it, clears it, and
writes the cut text and its run array back. That path does not check
`clipboard` for `NULL`. Typing, paste, and clear do not use it.

Source: `src/kanso/kits/interface/TextView.cpp:3149`

### UndoState

```cpp
undo_state UndoState(bool* isRedo) const;
```

Returns `B_UNDO_UNAVAILABLE` and does not write `isRedo` when `fUndo` is
`NULL`, which is the case until `SetDoesUndo(true)` and again after
`SetDoesUndo(false)`. When a buffer exists, writes `*isRedo` and returns
that buffer's state. Enabling undo installs a buffer whose state is
`B_UNDO_UNAVAILABLE` until a cut, paste, clear, drop, or typing replaces
it with `B_UNDO_CUT`, `B_UNDO_PASTE`, `B_UNDO_CLEAR`, `B_UNDO_DROP`, or
`B_UNDO_TYPING`. `isRedo` must not be `NULL` while a buffer exists: it is
stored with no check.

Source: `src/kanso/kits/interface/TextView.cpp:3157`

### GetDragParameters

```cpp
virtual void GetDragParameters(BMessage* drag, BBitmap** _bitmap, BPoint* point, BHandler** _handler);
```

Returns immediately when `drag` is `NULL`, and then does not write
`_bitmap`, `point`, or `_handler`. Otherwise adds `be:originator` pointing
at this view and `be_actions` set to `B_TRASH_TARGET`. The current
selection is added as `text/plain`. When `RunArray()` can describe that
selection, the raw `text_run_array` is added as
`application/x-vnd.Be-text_run_array` and then freed.

`point` is never written. When `_bitmap` is not `NULL` it is set to
`NULL`, and when `_handler` is not `NULL` it is set to `NULL`. The drag
started by the view therefore has no bitmap and uses the selection's
rectangle.

Source: `src/kanso/kits/interface/TextView.cpp:3167`

### LayoutInvalidated

```cpp
virtual void LayoutInvalidated(bool descendants);
```

Marks the cached minimum and preferred size invalid, so the next size
query computes them again. `descendants` is not read.

Source: `src/kanso/kits/interface/TextView.cpp:2801`

### DoLayout

```cpp
virtual void DoLayout();
```

Returns without doing anything when `B_SUPPORTS_LAYOUT` is not set. When a
`BLayout` is installed, calls `BView::DoLayout()` and returns. Otherwise
refreshes the cached sizes and resets the text rectangle to the current
bounds minus the insets, which rewraps the text and invalidates the area
that the text rectangle no longer covers. It does not resize the view.

Source: `src/kanso/kits/interface/TextView.cpp:2810`

### MinSize

```cpp
virtual BSize MinSize();
```

Refreshes the cached sizes. The cached minimum is one line tall and three
line-heights wide, plus the insets. With word wrap off it is the preferred
size instead, which is at least as wide as the longest line. An explicit
minimum set on the view replaces an axis of that result when that axis
was set.

Source: `src/kanso/kits/interface/TextView.cpp:2711`

### MaxSize

```cpp
virtual BSize MaxSize();
```

Returns the explicit maximum where one was set, and
`B_SIZE_UNLIMITED` on each axis that was not. It does not look at the
text.

Source: `src/kanso/kits/interface/TextView.cpp:2721`

### PreferredSize

```cpp
virtual BSize PreferredSize();
```

Refreshes the cached sizes. The cached height is the height of the text.
With word wrap on, the cached width is the minimum width plus five line
heights. With word wrap off, it is the widest line plus insets, and the
cached minimum is set to that same size. An explicit preferred size
replaces an axis that was set.

Source: `src/kanso/kits/interface/TextView.cpp:2731`

### HasHeightForWidth

```cpp
virtual bool HasHeightForWidth();
```

When the view is editable, returns whatever `BView::HasHeightForWidth()`
returns: true only when an installed `BLayout` says so, and false when
there is no layout. Word wrap is not consulted. When the view is not
editable, returns true.

Source: `src/kanso/kits/interface/TextView.cpp:2742`

### GetHeightForWidth

```cpp
virtual void GetHeightForWidth(float width, float* min, float* max, float* preferred);
```

When the view is editable, calls `BView::GetHeightForWidth()` and returns.
That writes the three out-parameters only when a `BLayout` is installed.
With no layout they are left untouched.

When the view is not editable, the text rectangle's width is temporarily
set to `width`, minus the left and right insets when insets were set
explicitly. Line breaks are recalculated for that width. `min` and
`preferred` are set to the resulting text-rectangle height, and `max` to
`B_SIZE_UNLIMITED`. A `NULL` pointer is skipped. The text rectangle is
then restored. The recalculated line breaks are not restored.

Source: `src/kanso/kits/interface/TextView.cpp:2753`
