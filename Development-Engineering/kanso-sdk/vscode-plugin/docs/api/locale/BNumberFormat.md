# BNumberFormat

- Header: `<NumberFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BNumberFormat`
leaves out.

## Methods

### SetPrecision

```cpp
status_t SetPrecision(int precision);
```

Loads the float, currency, and percent formatters. If any of them is
`NULL`, returns `B_ERROR`. Otherwise sets each formatter's minimum and
maximum fraction digits to `precision` and returns `B_OK`.

Source: `src/kanso/kits/locale/NumberFormat.cpp:282`

### FormatPercent

```cpp
ssize_t FormatPercent(char* string, size_t maxSize, const double value);
status_t FormatPercent(BString& string, const double value);
```

Both use the percent formatter from the conventions. A `NULL` formatter
returns `B_NO_MEMORY`. The `BString` overload clears `string` and
appends the formatted UTF-8. The `char*` overload formats into a
temporary `BString` and `strlcpy`s it into `string` for `maxSize` bytes,
returning the copy length or the formatter status.

Source: `src/kanso/kits/locale/NumberFormat.cpp:321`, `src/kanso/kits/locale/NumberFormat.cpp:329`

### Parse

```cpp
status_t Parse(const BString& string, double& value);
```

Uses the float formatter. A `NULL` formatter returns `B_NO_MEMORY`.
It parses `string` into a `Formattable`. An ICU error other than
`U_ZERO_ERROR` returns `B_BAD_DATA` and does not write `value`.
Otherwise `value` becomes `getDouble()` and the result is `B_OK`.

Source: `src/kanso/kits/locale/NumberFormat.cpp:337`

### GetSeparator

```cpp
BString GetSeparator(BNumberElement element);
```

`B_DECIMAL_SEPARATOR` selects the decimal symbol and
`B_GROUPING_SEPARATOR` selects the grouping symbol. Any other element
returns an empty string. A float formatter that is not a
`DecimalFormat` also returns an empty string. Otherwise it appends that
symbol into a new `BString` and returns it.

Source: `src/kanso/kits/locale/NumberFormat.cpp:360`
