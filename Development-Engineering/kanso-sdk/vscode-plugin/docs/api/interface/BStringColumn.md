# BStringColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A titled column that draws `BStringField` cells. The constructor records a truncation mode (`B_TRUNCATE_END`, `B_TRUNCATE_BEGINNING`, `B_TRUNCATE_MIDDLE`, or `B_TRUNCATE_SMART`) used when the string is wider than the cell. The field itself caches the clipped string.

## Methods

### Constructor

```cpp
BStringColumn(const char* title, float width, float minWidth,
	float maxWidth, uint32 truncate, alignment align = B_ALIGN_LEFT);
```

Forwards the title, the widths, and `align` to `BTitledColumn`, and stores `truncate` as the mode passed to `TruncateString()`. The mode is not checked against the truncation constants.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:194`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* parent);
```

Casts `field` to `BStringField` with `static_cast`. The usable width is `rect.Width()` minus 16. When that differs from `field->Width()`, it measures `String()` in `parent`. If the string is wider, it truncates a copy with the stored mode to `width + 2` and saves that as the clipped string. Otherwise it clears the clipped string. It then stores the usable width on the field and draws either the clipped string or the full string through `DrawString()`. It does not check `field` or `parent` for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:204`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Casts both arguments to `BStringField` and returns `ICompare` of their `String()` values, which is `strcasecmp` of the two byte strings. A negative result means the first sorts first. It does not check either pointer for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:237`

### GetPreferredWidth

```cpp
virtual float GetPreferredWidth(BField* field, BView* parent) const;
```

Casts `field` to `BStringField` and returns the width of its full string in `parent`, plus 16. It does not use the column title, and it does not check either pointer for `NULL`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:229`

### AcceptsField

```cpp
virtual bool AcceptsField(const BField* field) const;
```

Returns true when `dynamic_cast` to `const BStringField` succeeds, and false for `NULL` or any other field type. `BRow::ValidateField()` calls this before a row is shown.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:245`
