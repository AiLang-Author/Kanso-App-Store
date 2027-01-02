# BFormattingConventions

- Header: `<FormattingConventions.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Holds the locale id and the date, time, number, and measurement conventions for
that id. An explicit pattern, when its string is not empty, is what the getters
return. Otherwise they ask ICU and cache the pattern on the object. The getters
are `const` and still write those caches. Nothing in the class locks the object.
The class does not format a value itself; it only stores and returns pattern
strings. `GetNumericFormat()` and `GetMonetaryFormat()` do not do that either:
both always fail.

## Methods

### Constructor

```cpp
BFormattingConventions(const char* id = NULL);
BFormattingConventions(const BFormattingConventions& other);
BFormattingConventions(const BMessage* archive);
```

The first constructor keeps an ICU locale for `id`. A `NULL` id is ICU's default
locale. Any other string is parsed as a locale id. A bad id still constructs:
this class never checks `isBogus()`, and `ID()` is then an empty string. The
pointer from `new` is not checked.

The copy constructor copies the explicit and cached date formats, time formats,
numeric format, monetary format, and clock flags, and allocates its own ICU
locale from the other's. It does not copy the date-time patterns. For each date
style `s` and time style `t` it assigns `other`'s date-format string character
`t` into both the cached and the explicit date-time slot. `BString::operator[]`
does not check `t`, so a short date pattern reads past the end of that string, and
an empty one is a `NULL` dereference. The assignment operator copies the date-time patterns properly; the copy
constructor does not. `other`'s ICU locale is dereferenced with no `NULL` check.

The message constructor does not check `archive` for `NULL`. It reads
`"conventions"` into the ICU locale (an empty string when the field is missing),
then one `"dateFormat"` and one `"timeFormat"` per style, then `"use24HourClock"`
into the explicit clock flag and `"useStringsFromPreferredLanguage"`. It does
not read date-time, numeric, or monetary patterns. A failed `"timeFormat"` lookup
stops the loop, and then the clock flag and the preferred-language flag are left
at their defaults. See `Archive()`.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:190`, `src/kanso/kits/locale/FormattingConventions.cpp:200`, `src/kanso/kits/locale/FormattingConventions.cpp:228`

### ID

```cpp
const char* ID() const;
```

Returns ICU's full locale name for this object. The pointer belongs to the ICU
locale inside this object. Do not free it, and do not use it after this object
is assigned or destroyed. It is an empty string when ICU marked the locale
bogus.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:338`

### LanguageCode

```cpp
const char* LanguageCode() const;
```

Returns ICU's language subtag. Same lifetime as `ID()`. An empty string when
the locale is bogus or has no language.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:345`

### CountryCode

```cpp
const char* CountryCode() const;
```

Returns ICU's country subtag, or `NULL` when that subtag is missing or empty.
The non-`NULL` pointer has the same lifetime as `ID()`.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:352`

### AreCountrySpecific

```cpp
bool AreCountrySpecific() const;
```

Returns true when `CountryCode()` is not `NULL`.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:363`

### GetNativeName

```cpp
status_t GetNativeName(BString& name) const;
```

Replaces `name` with this locale's display name as ICU writes it for the locale
itself, then title-cases that string in the same locale. Returns `B_OK`. Does
not check that the ICU locale exists.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:370`

### GetName

```cpp
status_t GetName(BString& name, const BLanguage* displayLanguage = NULL) const;
```

Replaces `name` with this locale's display name in another language. When
`displayLanguage` is `NULL`, that language is `BLocale::Default()`'s language
code. The status of that lookup is ignored: if it fails, the name is still
requested in the default `BLanguage`, which is ICU's default locale, and this
method returns `B_OK`. A non-`NULL` `displayLanguage` contributes only
`Code()`, so its country, script, and variant are dropped. Does not title-case.
Does not check that the ICU locale exists.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:385`

### GetString

```cpp
const char* GetString(uint32 id) const;
```

Declared on the class and not defined anywhere under `src/kanso`. A call does
not link. `id` is a `B_COUNTRY_STRINGS_BASE` value from `<LocaleStrings.h>` in
the header's includes. There is no body that reads it.

Source: `src/kanso/libs/include/kanso/locale/FormattingConventions.h:83`

### GetDateFormat

```cpp
status_t GetDateFormat(BDateFormatStyle style, BString& outFormat) const;
```

Writes the date pattern for `style` into `outFormat`. `style` is
`B_FULL_DATE_FORMAT` (0), `B_LONG_DATE_FORMAT` (1), `B_MEDIUM_DATE_FORMAT` (2),
or `B_SHORT_DATE_FORMAT` (3). Those values match ICU's full, long, medium, and
short styles and are passed through as the ICU style.

Returns `B_BAD_VALUE` when `style` is outside that range, and does not write
`outFormat`. An explicit pattern with a non-zero length is returned as stored.
Otherwise a cached pattern is returned. When both are empty, ICU's date pattern
for this locale is written into `outFormat` and into the cache. Returns
`B_NO_MEMORY` when ICU returns no formatter, and `B_OK` when a pattern was
written. The caller owns `outFormat`. The cache is shared mutable state on this
object.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:422`

### GetTimeFormat

```cpp
status_t GetTimeFormat(BTimeFormatStyle style, BString& outFormat) const;
```

Same rules as `GetDateFormat()`, for `B_FULL_TIME_FORMAT` through
`B_SHORT_TIME_FORMAT`. A pattern taken from ICU is then adjusted when it does
not already fit the clock flag: when that flag is 12-hour, an unquoted `H` becomes `h`, an unquoted `K`
becomes `k`, and `" a"` is appended; when it is 24-hour, `h` becomes `H`, `k`
becomes `K`, and an unquoted `a` plus the whitespace before it is removed.
When the flag has never been set, the ICU pattern is kept. For every style
except `B_FULL_TIME_FORMAT`, a lone unquoted `z` in that new pattern is replaced
with `V`. An explicit or cached pattern is returned unchanged, with neither
adjustment. Returns `B_BAD_VALUE`, `B_NO_MEMORY`, or `B_OK` as
`GetDateFormat()` does.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:455`

### GetDateTimeFormat

```cpp
status_t GetDateTimeFormat(BDateFormatStyle dateStyle, BTimeFormatStyle timeStyle, BString& outFormat) const;
```

The date-time pattern for one date style and one time style. Either style out
of range returns `B_BAD_VALUE` before `outFormat` is written. An explicit
pattern of non-zero length wins, then the cache, then ICU's date-time pattern.
The ICU pattern gets the same clock adjustment as `GetTimeFormat()`. A lone
unquoted `z` is replaced with `V` when `dateStyle` is not
`B_FULL_DATE_FORMAT`. The time style is not what selects that replacement, and
`GetTimeFormat()` tests its own style instead. Returns `B_NO_MEMORY` or `B_OK`
as the other getters do.

`SetExplicitUse24HourClock()` clears the time-pattern cache and does not clear
this cache, so a pattern cached here can stay in the old clock after the flag
changes.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:495`

### GetNumericFormat

```cpp
status_t GetNumericFormat(BString& outFormat) const;
```

Returns `B_UNSUPPORTED` and does not write `outFormat`. The string stored by
`SetExplicitNumericFormat()` is not read. The cached numeric pattern is not
read either.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:539`

### GetMonetaryFormat

```cpp
status_t GetMonetaryFormat(BString& outFormat) const;
```

Returns `B_UNSUPPORTED` and does not write `outFormat`. The string stored by
`SetExplicitMonetaryFormat()` is not read.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:547`

### SetExplicitDateFormat

```cpp
void SetExplicitDateFormat(BDateFormatStyle style, const BString& format);
```

Stores `format` as the explicit date pattern for `style`. An empty string is
not returned by `GetDateFormat()`; the getter treats length 0 as "not set" and
falls through to the cache or to ICU. `style` is not checked. A value outside
`0 .. B_DATE_FORMAT_STYLE_COUNT - 1` writes off the end of the array.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:555`

### SetExplicitTimeFormat

```cpp
void SetExplicitTimeFormat(BTimeFormatStyle style, const BString& format);
```

Stores `format` as the explicit time pattern. An empty string is treated as
unset by `GetTimeFormat()`. `style` is not checked, and an out-of-range value
writes off the array. The stored string is returned as-is: setting it does not
run the 12/24-hour or timezone adjustments.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:563`

### SetExplicitDateTimeFormat

```cpp
void SetExplicitDateTimeFormat(BDateFormatStyle dateStyle, BTimeFormatStyle timeStyle, const BString& format);
```

Stores `format` as the explicit date-time pattern for that pair of styles. An
empty string is treated as unset by `GetDateTimeFormat()`. Neither style is
checked. The copy constructor does not keep this value. `Archive()` does not
write it.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:571`

### SetExplicitNumericFormat

```cpp
void SetExplicitNumericFormat(const BString& format);
```

Stores `format` on the object. `GetNumericFormat()` never returns it.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:579`

### SetExplicitMonetaryFormat

```cpp
void SetExplicitMonetaryFormat(const BString& format);
```

Stores `format` on the object. `GetMonetaryFormat()` never returns it.
`Archive()` does not write it.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:586`

### MeasurementKind

```cpp
BMeasurementKind MeasurementKind() const;
```

Asks ICU for the measurement system of `ID()`. Returns `B_US` for `UMS_US`.
Returns `B_METRIC` for `UMS_SI`, for `UMS_UK`, and for every other value,
including `UMS_LIMIT`, which is what ICU returns when the query fails. The
error code from the query is ignored.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:408`

### UseStringsFromPreferredLanguage

```cpp
bool UseStringsFromPreferredLanguage() const;
```

Returns the flag stored on the object. Nothing in this class reads the flag to
change which strings are loaded. The default is false. `Archive()` writes it
and the message constructor reads it back.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:593`

### SetUseStringsFromPreferredLanguage

```cpp
void SetUseStringsFromPreferredLanguage(bool value);
```

Stores `value`. No other method in this class branches on it.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:600`

### Use24HourClock

```cpp
bool Use24HourClock() const;
```

Reports the explicit clock flag when it has been set: true only when that flag
is the 24-hour value (1), false when it is the 12-hour value (2).

When the explicit flag is still unset (0), the first call loads the medium time
pattern and caches 12-hour when that pattern has an unquoted `a`, otherwise
24-hour. The status of `GetTimeFormat()` is ignored, so a failed load leaves an
empty pattern, which has no `a`, and the cache becomes 24-hour. That first call
returns the cache.

A later call, while the explicit flag is still unset and the cache is already
set, does not return the cache. It returns whether the explicit flag is 1. The
explicit flag is 0, so the method returns false even when the cache is
24-hour. A 12-hour cache also returns false on the later call, which matches
12-hour only by that mistake.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:607`

### SetExplicitUse24HourClock

```cpp
void SetExplicitUse24HourClock(bool value);
```

Sets the explicit flag to 24-hour when `value` is true and to 12-hour when it
is false. Does nothing when the flag already has that value. Otherwise clears
every cached time pattern, so the next `GetTimeFormat()` rebuilds from ICU and
applies the new clock. Does not clear cached date-time patterns, and does not
rewrite an explicit time pattern. Does not clear the cached result of
`Use24HourClock()`.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:624`

### UnsetExplicitUse24HourClock

```cpp
void UnsetExplicitUse24HourClock();
```

Sets the explicit clock flag back to unset (0) and clears the cached time
patterns. Does not clear the cached date-time patterns or the cached
`Use24HourClock()` result. The next `Use24HourClock()` then hits the return
described above and returns false while that cache is set.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:639`

### Archive

```cpp
virtual status_t Archive(BMessage* archive, bool deep = true) const;
```

Does not check `archive` for `NULL`. Ignores `deep`. Does not call
`BArchivable::Archive()`, so no `"class"` field is added. Writes `"conventions"`
(the ICU name), then for each date style a `"dateFormat"` and a `"timeFormat"`
holding the explicit patterns (empty when unset), then `"use24HourClock"` as an
`int8` (0 unset, 1 for 24-hour, 2 for 12-hour) and
`"useStringsFromPreferredLanguage"`. Does not write explicit date-time,
numeric, or monetary patterns. Returns the first `BMessage` error, or `B_OK`.

There is no `Instantiate()`. The message constructor is the way back, and it
only reads the fields this method writes, with the `"timeFormat"` stop
described under the constructor.

Source: `src/kanso/kits/locale/FormattingConventions.cpp:649`
