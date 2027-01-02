# BDateTimeFormat

- Header: `<DateTimeFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BDateTimeFormat`
leaves out.

## Methods

### SetDateTimeFormat

```cpp
void SetDateTimeFormat(BDateFormatStyle dateStyle, BTimeFormatStyle timeStyle, int32 elements);
```

Builds an ICU `DateTimePatternGenerator` for the language locale. The
error code and the generator pointer are not tested. The skeleton is
the concatenation of the set bits: year `yyyy`, month `MM`, weekday
`eee`, day `dd`, am/pm `a`, hour `k` when `Use24HourClock()` and `K`
otherwise, minute `mm`, second `ss`, timezone `z`. The best pattern is
stored with `SetExplicitDateTimeFormat(dateStyle, timeStyle, buffer)`,
which assigns `fExplicitDateTimeFormats[dateStyle][timeStyle]`. Neither
style is range-checked. The generator is deleted.

Source: `src/kanso/kits/locale/DateTimeFormat.cpp:53`
