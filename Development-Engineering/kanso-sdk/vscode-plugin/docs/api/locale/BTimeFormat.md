# BTimeFormat

- Header: `<TimeFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BTimeFormat` leaves
out.

## Methods

### SetTimeFormat

```cpp
void SetTimeFormat(BTimeFormatStyle style, const BString& format);
```

Calls `fConventions.SetExplicitTimeFormat(style, format)`, which assigns
`fExplicitTimeFormats[style]`. `style` is not checked against
`B_TIME_FORMAT_STYLE_COUNT`.

Source: `src/kanso/kits/locale/TimeFormat.cpp:55`

### Parse

```cpp
status_t Parse(BString source, BTimeFormatStyle style, BPrivate::BTime& output);
```

Builds a time formatter for `style`. A missing formatter returns
`B_NO_MEMORY`. It then sets that formatter's zone to GMT, parses the
UTF-8 of `source` from position 0, sets `output` to 00:00:00, and adds
`date` milliseconds. The parse position is not read. The function
returns `B_OK`.

Source: `src/kanso/kits/locale/TimeFormat.cpp:210`
