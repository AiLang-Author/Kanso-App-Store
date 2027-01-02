# BIntegerColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A titled column that prints a `BIntegerField` with the column's `BNumberFormat` and middle-truncates it to the cell. Sorting subtracts the two `int32` values.

This class does not override `AcceptsField()`, so `BColumn::AcceptsField()` accepts every field. `DrawField()` and `CompareFields()` then cast to `BIntegerField`.

## Methods

### Constructor

```cpp
BIntegerColumn(const char* title, float width, float minWidth,
	float maxWidth, alignment align = B_ALIGN_LEFT);
```

Forwards every argument to `BTitledColumn`. The number formatter is the base class member, default-constructed, and `DrawField()` does not change its precision.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:519`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* parent);
```

Casts `field` to `BIntegerField`, formats `Value()` into a `BString`, middle-truncates that string to `rect.Width() - 16 + 2`, and draws it with `DrawString()`. It does not check `field` or `parent` for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:528`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Casts both arguments to `BIntegerField` and returns `Value()` of the first minus `Value()` of the second. It does not check either pointer for `NULL`.

Unknown: the result when that subtraction overflows a signed `int`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:540`
