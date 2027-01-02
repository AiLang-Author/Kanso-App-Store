# BDateColumn

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A titled column that formats `BDateField` values as a date and a time. It owns a `BDateTimeFormat` and a `BDateFormat`. The constructor also copies the title into its own `fTitle`, which no method of this class reads. The heading that is drawn is the base class title.

This class does not override `AcceptsField()`, so `BColumn::AcceptsField()` accepts every field. `DrawField()` and `CompareFields()` then cast to `BDateField`.

## Methods

### Constructor

```cpp
BDateColumn(const char* title, float width, float minWidth,
	float maxWidth, alignment align = B_ALIGN_LEFT);
```

Forwards every argument to `BTitledColumn` and also stores `title` in this class's own `fTitle`. The date formatters are default-constructed. The extra title is not read by `DrawField()` or `CompareFields()`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:311`

### DrawField

```cpp
virtual void DrawField(BField* field, BRect rect, BView* parent);
```

Casts `field` to `BDateField`. The usable width is `rect.Width()` minus 16. When `field->Width()` is not equal to `rect.Width()` (the full width, not the usable width), it formats `UnixTime()` with `localtime_r` and tries six date and time style pairs, in order: full/medium, full/short, long/medium, long/short, medium/short, short/short. The first string that fits the usable width is kept. If none fits, it formats a short date only. If that is still wider, it middle-truncates to `width + 2`. It then stores the string and stores the usable width, and draws the clipped string. Because the comparison uses `rect.Width()` and the stored value is 16 pixels smaller, the widths are not equal on the next draw of the same rectangle, so the text is formatted again. See `docs/findings/BDateField-localtime.md`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:321`

### CompareFields

```cpp
virtual int CompareFields(BField* field1, BField* field2);
```

Casts both arguments to `BDateField` and returns `Seconds()` of the first minus `Seconds()` of the second, as an `int`. It sorts on `mktime`'s result, not on `UnixTime()`. It does not check either pointer for `NULL`.

Unknown: the result when the difference of the two `time_t` values does not fit in an `int`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:372`
