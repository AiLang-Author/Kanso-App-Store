# BTitledColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BColumn` that stores a title string and paints it. `BStringColumn`, `BDateColumn`, `BSizeColumn`, `BIntegerColumn`, and `BBitmapColumn` all start from this class. Text inside a cell is drawn with an 8-pixel margin on the left and the right (`kTEXT_MARGIN` in `ColumnTypes.cpp`).

## Methods

### Constructor

```cpp
BTitledColumn(const char* title, float width, float minWidth,
	float maxWidth, alignment align = B_ALIGN_LEFT);
```

Forwards the width, the limits, and `align` to `BColumn`, and copies `title` into the stored title. It then reads `be_plain_font` and stores `descent + leading` as the font height. It does not read the parent's font, and it does not clamp the width. A `NULL` title is stored as an empty string, because `BString` turns a `NULL` pointer into `""`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:34`

### DrawTitle

```cpp
virtual void DrawTitle(BRect rect, BView* parent);
```

Copies the title, truncates that copy at the end to `rect.Width() - 2 * 8 + 2` pixels in `parent`, and draws the result with `DrawString()`. `parent` is used as the view that truncates and draws. The method does not check `parent` for `NULL`.

Unknown: what `TruncateString()` does when `rect` is narrower than the 16 pixels of margin, because the width passed to it is then negative.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:48`

### GetColumnName

```cpp
virtual void GetColumnName(BString* into) const;
```

Assigns the stored title to `*into`. It does not check `into` for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:59`

### DrawString

```cpp
void DrawString(const char*, BView*, BRect);
```

Draws the first argument in the view (second argument) inside the rectangle (third). The baseline is vertically centered from the view's current font. Horizontal placement follows `Alignment()`: left and the default put the pen at the left plus 8 pixels, the center case centers the string in the area inside the margins, and right puts the pen at the right minus 8 pixels minus the string width. It then calls `DrawString()` on the view. It does not check the view or the string for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:66`

### SetTitle

```cpp
void SetTitle(const char* title);
```

Replaces the stored title. It does not redraw, and it does not tell a column list that the heading changed. A `NULL` title is stored as an empty string.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:100`

### Title

```cpp
void Title(BString* forTitle) const;
```

If `forTitle` is not `NULL`, copies the stored title into it. A `NULL` argument is ignored.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:107`

### FontHeight

```cpp
float FontHeight() const;
```

Returns the `descent + leading` of `be_plain_font` that the constructor stored. It is not the full font height, and it does not follow a later font change.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:115`

### GetPreferredWidth

```cpp
virtual float GetPreferredWidth(BField* field, BView* parent) const;
```

Returns `parent->StringWidth()` of the title plus 16. `field` is not read. It does not check `parent` for `NULL`, and it does not clamp the result to the column's minimum or maximum.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:122`
