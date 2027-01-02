# BDateFormat

- Header: `<DateFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BDateFormat` leaves
out. Month and day names are appended. `Parse` does not report a failed
parse.

## Methods

### GetDateFormat

```cpp
status_t GetDateFormat(BDateFormatStyle style, BString& outFormat) const;
```

Returns the status from `fConventions.GetDateFormat(style, outFormat)`.

Source: `src/kanso/kits/locale/DateFormat.cpp:66`

### SetDateFormat

```cpp
void SetDateFormat(BDateFormatStyle style, const BString& format);
```

Calls `fConventions.SetExplicitDateFormat(style, format)`, which assigns
`fExplicitDateFormats[style]`. `style` is not checked against
`B_DATE_FORMAT_STYLE_COUNT`.

Source: `src/kanso/kits/locale/DateFormat.cpp:74`

### GetMonthName

```cpp
status_t GetMonthName(int month, BString& outName, const BDateFormatStyle style = …) const;
```

A `style` outside `0 .. B_DATE_FORMAT_STYLE_COUNT - 1` returns
`B_BAD_VALUE`. It builds a long-date formatter only to read standalone
month symbols. The width is `kDateFormatStyleToWidth[style]`: full is
wide, long is abbreviated, medium is short, short is narrow. A formatter
that is not a `SimpleDateFormat` returns `B_ERROR`. `month <= 0` or
`month >` the symbol count returns `B_BAD_DATA`. Otherwise it appends
`names[month - 1]` onto `outName` and returns `B_OK`. `outName` is not
cleared first. `BStringByteSink::Append` appends.

Source: `src/kanso/kits/locale/DateFormat.cpp:312`

### GetDayName

```cpp
status_t GetDayName(int day, BString& outName, const BDateFormatStyle style = …) const;
```

The style check and the symbol width match `GetMonthName`. The symbols
are standalone weekdays. `day <= 0` or `day >=` the symbol count returns
`B_BAD_DATA`. The index is `_ConvertDayNumberToICU`: `day == 7` becomes
`1`, and any other day becomes `day + 1`. That name is appended onto
`outName`. `outName` is not cleared first. The result is `B_OK`.

Source: `src/kanso/kits/locale/DateFormat.cpp:346`

### Parse

```cpp
status_t Parse(BString source, BDateFormatStyle style, BDate& output);
```

Builds a formatter for `style`. A missing formatter returns
`B_NO_MEMORY`. Otherwise it parses the UTF-8 of `source` from position
0, sets `output` to 1 January 1970, and adds
`date / U_MILLIS_PER_DAY + 0.5` days. The parse position is not read.
The function returns `B_OK`.

Source: `src/kanso/kits/locale/DateFormat.cpp:380`
