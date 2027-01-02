# BUnicodeChar

- Header: `<UnicodeChar.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BUnicodeChar` leaves
out.

## Methods

### EastAsianWidth

```cpp
static unicode_east_asian_width EastAsianWidth(uint32 c);
```

Returns `(unicode_east_asian_width)u_getIntPropertyValue(c, UCHAR_EAST_ASIAN_WIDTH)`.
The header enum starts at zero: `B_UNICODE_EA_NEUTRAL`,
`B_UNICODE_EA_AMBIGUOUS`, `B_UNICODE_EA_HALFWIDTH`,
`B_UNICODE_EA_FULLWIDTH`, `B_UNICODE_EA_NARROW`, `B_UNICODE_EA_WIDE`,
then `B_UNICODE_EA_COUNT`.

Unknown: the integers ICU stores for `UCHAR_EAST_ASIAN_WIDTH`, so this
page does not match a return value to a width class beyond that cast.

Source: `src/kanso/kits/locale/UnicodeChar.cpp:217`
