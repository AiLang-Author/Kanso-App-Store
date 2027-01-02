# BTimeUnitFormat

- Header: `<TimeUnitFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Formats one integer as a year, month, week, day, hour, minute, or second in
the language's ICU time-unit style. `B_TIME_UNIT_ABBREVIATED` is ICU's
abbreviated style and `B_TIME_UNIT_FULL` is the full style. The conventions
object is stored on `BFormat` and is not passed to ICU. The locale ICU sees
is `BLanguage::Code()` only, so a country on that language is dropped.
`Format()` appends. It does not clear the string.

## Methods

### Constructor

```cpp
BTimeUnitFormat(const time_unit_style style = B_TIME_UNIT_FULL);
BTimeUnitFormat(const BLanguage& language, const BFormattingConventions& conventions, const time_unit_style style = B_TIME_UNIT_FULL);
BTimeUnitFormat(const BTimeUnitFormat& other);
```

The first uses `BFormat()`'s default locale. The second copies `language` and
`conventions`, then still builds ICU from `language.Code()` alone.
`conventions` does not select the pattern.

A `style` other than `B_TIME_UNIT_ABBREVIATED` or `B_TIME_UNIT_FULL` stores no
formatter and sets `InitCheck()` to `B_BAD_VALUE`. Those two values are 0 and
1 and index the ICU style table only after that test. The code tests for a
failed allocation, but its `new` throws, so that test is never true. An ICU error sets `B_ERROR`
and keeps the formatter pointer. The destructor still deletes it. A successful
construction does not set the status. It stays what `BFormat` made it: `B_OK`, or
`B_BAD_DATA` when there was no default locale.

The copy clones the other formatter, or stores `NULL` when the other has
none. When the other has one and the clone comes back `NULL`, the status
becomes `B_NO_MEMORY`. Otherwise the copied `BFormat` status is kept.

Source: `src/kanso/kits/locale/TimeUnitFormat.cpp:48`, `src/kanso/kits/locale/TimeUnitFormat.cpp:71`, `src/kanso/kits/locale/TimeUnitFormat.cpp:96`

### Destructor

```cpp
virtual ~BTimeUnitFormat();
```

Deletes the ICU formatter, including one that failed to initialize.

Source: `src/kanso/kits/locale/TimeUnitFormat.cpp:107`

### Format

```cpp
status_t Format(BString& buffer, const int32 value, const time_unit_element unit) const;
```

Returns `B_BAD_VALUE` when `unit` is below 0 or above `B_TIME_UNIT_SECOND`.
The units in range are year, month, week, day, hour, minute, second, in that
order, and they map straight onto ICU's year, month, week, day, hour, minute,
second. Returns `B_NO_INIT` when the formatter pointer is `NULL`. Returns the
stored status when that is not `B_OK`, which covers a bad style and an ICU
construction error. Does not write `buffer` on those failures.

Otherwise passes `value` to ICU as a `double`, including a negative value, and
appends the UTF-8 result to `buffer`. Returns `B_NO_MEMORY` when the amount
allocation leaves `NULL`, `B_ERROR` when ICU fails, and `B_OK` after the
append. A failed ICU format does not append.

Source: `src/kanso/kits/locale/TimeUnitFormat.cpp:114`
