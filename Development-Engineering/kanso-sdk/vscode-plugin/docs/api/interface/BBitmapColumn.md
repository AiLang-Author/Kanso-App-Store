# BBitmapColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A titled column that draws the `BBitmap` from a `BBitmapField`. A `NULL` bitmap draws nothing. Sorting always reports the two fields as equal. The column does not own the bitmap. The field does not own it either.

## Methods

### Constructor

```cpp
BBitmapColumn(const char* title, float width, float minWidth,
	float maxWidth, alignment align = B_ALIGN_LEFT);
```

Forwards every argument to `BTitledColumn`. Alignment is read later by `DrawField()` to place the bitmap.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:619`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* parent);
```

Casts `field` to `BBitmapField`. If `Bitmap()` is `NULL`, it returns without drawing. Otherwise it vertically centers the bitmap in `rect`. Left alignment and the default indent by 8 pixels, center uses the middle of the full rectangle, and right places it 8 pixels in from the right. For `B_RGBA32` or `B_RGBA32_BIG` it sets `B_OP_ALPHA` and blending `B_PIXEL_ALPHA` / `B_ALPHA_OVERLAY`. Any other color space sets `B_OP_OVER` and leaves the blending mode as it was. It draws the bitmap at that point, then restores the previous drawing mode only. The blending mode set for an alpha bitmap is left in place. It does not check `field` or `parent` for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:628`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Returns 0. Both arguments are unused, so two bitmap fields always compare equal, including when one pointer is `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:671`

### AcceptsField

```cpp
virtual bool AcceptsField(const BField* field) const;
```

Returns true when `dynamic_cast` to `const BBitmapField` succeeds, and false for `NULL` or any other field type.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:679`
