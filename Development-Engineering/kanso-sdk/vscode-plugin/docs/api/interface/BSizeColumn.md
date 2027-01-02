# BSizeColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A titled column that prints a `BSizeField` as a byte count. Values under 1024 use a byte or bytes catalog string. Larger values are divided by 1024 until they fit in KiB, MiB, GiB, or TiB. The catalog context for those strings is `"StringForSize"`.

This class does not override `AcceptsField()`, so `BColumn::AcceptsField()` accepts every field. `DrawField()` and `CompareFields()` then cast to `BSizeField`.

## Methods

### Constructor

```cpp
BSizeColumn(const char* title, float width, float minWidth,
	float maxWidth, alignment align = B_ALIGN_LEFT);
```

Forwards every argument to `BTitledColumn`. It does not set a number format. `DrawField()` sets the precision on the base class formatter when it paints.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:405`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* parent);
```

Casts `field` to `BSizeField` and reads `Size()` as a `double`. While the value is at least 1024 and a larger unit remains, it divides by 1024 and steps from bytes through KiB, MiB, GiB, and TiB. Bytes are formatted with precision 0. If that string is wider than `rect.Width()` minus 16, it tries the narrow catalog string `"%s B"`. Other units start at precision 2 and drop precision until the string fits or precision would go below 0. The string is then middle-truncated to `width + 2` and drawn with `DrawString()`. It does not check `field` or `parent` for `NULL`. Changing precision writes the shared `fNumberFormat` on the column.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:418`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Casts both arguments to `BSizeField`, subtracts their `Size()` values as `off_t`, and returns 1, -1, or 0. The difference itself is not returned, so a large `off_t` gap does not pass through an `int`. It does not check either pointer for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:481`
