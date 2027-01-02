# BLayoutUtils

- Header: `<LayoutUtils.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Static helpers for adding and subtracting layout sizes, clamping a preferred size into a min/max pair, and placing a rectangle inside a frame. `B_SIZE_UNLIMITED` is the float `1024 * 1024 * 1024`. There is no public constructor. `AddSizesFloat` and `SubtractSizesFloat` are commented out in the header and are not methods.

## Methods

### AddDistances

```cpp
static float AddDistances(float a, float b);
static float AddDistances(float a, float b, float c);
```

The two-argument form returns `a + b + 1`, or `B_SIZE_UNLIMITED` when that sum is greater than or equal to `B_SIZE_UNLIMITED`. The three-argument form returns `AddDistances(AddDistances(a, b), c)`.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:62`

### AddSizesInt32

```cpp
static int32 AddSizesInt32(int32 a, int32 b);
static int32 AddSizesInt32(int32 a, int32 b, int32 c);
```

The two-argument form returns `(int32)B_SIZE_UNLIMITED` when `a >= (int32)B_SIZE_UNLIMITED - b`. Otherwise it returns `a + b`. The three-argument form adds `a` and `b`, then adds `c`, using that same rule.

Unknown: the result when `b` is negative enough that `(int32)B_SIZE_UNLIMITED - b` overflows a signed `int32`.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:44`

### SubtractSizesInt32

```cpp
static int32 SubtractSizesInt32(int32 a, int32 b);
```

Returns 0 when `a < b`. Otherwise it returns `a - b`. It does not saturate at `B_SIZE_UNLIMITED`.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:92`

### SubtractDistances

```cpp
static float SubtractDistances(float a, float b);
```

Returns -1 when `a < b`. Otherwise it returns `a - b - 1`.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:102`

### FixSizeConstraints

```cpp
static void FixSizeConstraints(float& min, float& max, float& preferred);
static void FixSizeConstraints(BSize& min, BSize& max, BSize& preferred);
```

The float form raises `max` to `min` when `max` is smaller, then clamps `preferred` up to `min` or down to `max`. The `BSize` form does that for width and for height separately.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:112`

### ComposeSize

```cpp
static BSize ComposeSize(BSize size, BSize layoutSize);
```

Returns `size`, after copying `layoutSize.width` into any width that `IsWidthSet()` says is unset, and `layoutSize.height` into any height that `IsHeightSet()` says is unset. A side that is already set is left alone.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:134`

### ComposeAlignment

```cpp
static BAlignment ComposeAlignment(BAlignment alignment,
	BAlignment layoutAlignment);
```

Returns `alignment`, after copying `layoutAlignment.horizontal` when `IsHorizontalSet()` is false, and `layoutAlignment.vertical` when `IsVerticalSet()` is false.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:147`

### AlignInFrame

```cpp
static BRect AlignInFrame(BRect frame, BSize maxSize, BAlignment alignment);
static void AlignInFrame(BView* view, BRect frame);
```

The rectangle form leaves `frame` unchanged when `maxSize` is at least as large as that side, and when that side's alignment is `B_ALIGN_USE_FULL_WIDTH` or `B_ALIGN_USE_FULL_HEIGHT`. Otherwise it adds `(int)((frame side - max side) * relative alignment)` to the left or top, which truncates the offset toward zero, and sets the opposite edge so the side equals `maxSize`. It returns that rectangle.

The view form reads `MaxSize()` and `LayoutAlignment()`. When `HasHeightForWidth()` is true, it shrinks the width the same way, using `floorf` instead of a cast to `int`, forces the horizontal alignment to `B_ALIGN_USE_FULL_WIDTH`, asks the view for a height for that width, sets the frame bottom to the top plus the larger of the frame height and that minimum height, and sets the max height to that minimum. It then calls the rectangle form, `MoveTo` of the frame's left top, and `ResizeTo` of the frame's size. It does not check `view` for `NULL`.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:162`

### AlignOnRect

```cpp
static BRect AlignOnRect(BRect rect, BSize size, BAlignment alignment);
```

Moves `rect.left` by `(int)((rect.Width() - size.width) * RelativeHorizontal())` and `rect.top` by `(int)((rect.Height() - size.height) * RelativeVertical())`, then sets the right and bottom so the rectangle's size is `size`. The result can be larger than `rect` was. The cast truncates toward zero.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:216`

### MoveIntoFrame

```cpp
static BRect MoveIntoFrame(BRect rect, BSize frameSize);
```

Keeps `rect`'s size. The frame's left top is `(0, 0)` and its size is `frameSize`. If `rect.right` is past the frame width, the left moves left by the overflow. If the left is then below 0, it becomes 0. The same rule is applied to the bottom and the top. A rectangle larger than the frame stays large and sits on the left and top edges. The method returns `rect.OffsetToSelf` of that point, so the caller's rectangle is also moved.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:241`

### GetLayoutTreeDump

```cpp
static BString GetLayoutTreeDump(BView* view);
static BString GetLayoutTreeDump(BLayoutItem* item);
```

Returns a string of indented lines. A `NULL` view produces `"<null view>\n"`. A view line has the pointer, `class_name`, `Name()`, the frame, and the min, max, and preferred sizes. If the view has a layout, the dump continues with that layout and does not also walk the view's children. Otherwise it walks each child. A `NULL` item produces `"<null item>\n"`. An item that is a `BViewLayoutItem` dumps that item's view. Any other item dumps its pointer, class, frame, and sizes, and a `BLayout` item then dumps its children.

Source: `src/kanso/kits/interface/LayoutUtils.cpp:262`
