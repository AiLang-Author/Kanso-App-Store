# BColorMenuItem

- Header: `<ColorMenuItem.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BMenuItem` that draws a color swatch before the label. The swatch width is `floor(max(14, font size + 2) * 1.61803398874989484820)`. The padding after it is `floor(max(14, font size + 2) / 2)`. The font is `be_plain_font`, not the menu's. Marking the item can copy its color onto the first item of the top menu when that menu sits in a `BMenuField`.

## Methods

### Constructor

```cpp
BColorMenuItem(const char* label, BMessage* message, rgb_color color,
	char shortcut = 0, uint32 modifiers = 0);
BColorMenuItem(BMenu* menu, rgb_color color, BMessage* message = NULL);
BColorMenuItem(BMessage* data);
```

The label constructor forwards the label, message, shortcut, and modifiers to `BMenuItem` and stores `color`. The submenu constructor forwards the menu and the message to `BMenuItem` and stores `color`. The archive constructor forwards `data` to `BMenuItem`. If `data` has `"_color"`, it stores `GetColor` of that field, whose default is black `{0, 0, 0}`. If the field is absent, it stores black. It does not check `data` for `NULL`.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:32`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* archive);
```

Returns a new item when `validate_instantiation` accepts the class name `"BColorMenuItem"`. Otherwise it returns `NULL`. The caller owns the new item.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:65`

### Archive

```cpp
virtual status_t Archive(BMessage* archive, bool deep = true) const;
```

Archives the base item. When that returns `B_OK`, it adds `"_color"` and returns that result. A base failure is returned as-is and the color is not added.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:75`

### DrawContent

```cpp
virtual void DrawContent();
```

Builds a rectangle inset 2 pixels from the item frame, then sets both horizontal edges from the menu's left item margin and adds the swatch width. It fills that rectangle with the stored color, strokes it in `B_CONTROL_BORDER_COLOR`, moves the pen by the swatch width plus the padding, restores the menu's previous high color, and calls `BMenuItem::DrawContent()`. It sets `B_OP_OVER` and does not restore the previous drawing mode. It does not check `Menu()` for `NULL`.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:87`

### GetContentSize

```cpp
virtual void GetContentSize(float* _width, float* _height);
```

Asks `BMenuItem::GetContentSize()` for the label size. When `_width` is not `NULL`, it writes the left margin plus the swatch width plus the padding plus the label width. When `_height` is not `NULL`, it writes the label height. A `NULL` pointer is left alone.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:117`

### SetMarked

```cpp
virtual void SetMarked(bool mark);
```

Calls `BMenuItem::SetMarked()`. If `mark` is false, it returns. If the item has no menu, it returns. Otherwise it walks `Supermenu()` to the top menu. If that menu has a parent that is a `BMenuField`, and item 0 is a `BColorMenuItem`, it copies this item's color onto that item with `SetColor()` and invalidates the top menu. Unmarking does not copy a color.

Source: `src/kanso/kits/interface/ColorMenuItem.cpp:132`

### Color

```cpp
rgb_color Color() const;
```

Returns the stored color. The archive constructor uses black when `"_color"` is missing.

Source: `src/kanso/libs/include/kanso/interface/ColorMenuItem.h:35`

### SetColor

```cpp
virtual void SetColor(rgb_color color);
```

Stores `color` and does not invalidate. `SetMarked(true)` invalidates the top menu after it uses this to update item 0. A caller that changes an item already on screen has to invalidate the menu itself.

Source: `src/kanso/libs/include/kanso/interface/ColorMenuItem.h:36`
