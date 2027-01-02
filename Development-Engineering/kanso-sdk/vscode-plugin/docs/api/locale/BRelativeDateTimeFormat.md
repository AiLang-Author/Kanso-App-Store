# BRelativeDateTimeFormat

- Header: `<RelativeDateTimeFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Formats the distance from `time(NULL)` to a `time_t` as a numeric relative
string, such as a count of days or hours, through ICU's
`RelativeDateTimeFormatter::formatNumeric()`. The conventions passed to
`BFormat` are not given to ICU. The locale is `BLanguage::Code()` only.
`Format()` appends to the caller's string and does not clear it. It also
writes the shared calendar, so two overlapping `Format()` calls on one object
are a race. `Format()` does not look at `InitCheck()`.

## Methods

### Constructor

```cpp
BRelativeDateTimeFormat();
BRelativeDateTimeFormat(const BLanguage& language, const BFormattingConventions& conventions);
BRelativeDateTimeFormat(const BRelativeDateTimeFormat& other);
```

The first uses `BFormat()`'s default locale. The second copies `language` and
`conventions` and then builds ICU from `language.Code()` alone.

Both allocate a `RelativeDateTimeFormatter` and a `GregorianCalendar`. A
`NULL` formatter sets `B_NO_MEMORY` and returns without writing the calendar
pointer. The destructor still deletes that pointer. A `NULL` calendar sets
`B_NO_MEMORY` and leaves the formatter allocated. An ICU error sets `B_ERROR`
and keeps both pointers. Success leaves the status `BFormat` stored, which is
`B_OK` when the default locale or the copied language initialized.

The copy clones each of those objects, or stores `NULL` when the source
pointer is `NULL`. If either clone is `NULL` while the source was not, the
status becomes `B_NO_MEMORY`. The other clone is kept.

Source: `src/kanso/kits/locale/RelativeDateTimeFormat.cpp:53`, `src/kanso/kits/locale/RelativeDateTimeFormat.cpp:76`, `src/kanso/kits/locale/RelativeDateTimeFormat.cpp:100`

### Destructor

```cpp
virtual ~BRelativeDateTimeFormat();
```

Deletes the formatter and the calendar.

Source: `src/kanso/kits/locale/RelativeDateTimeFormat.cpp:113`

### Format

```cpp
status_t Format(BString& string, const time_t timeValue) const;
```

Returns `B_NO_INIT` when the formatter pointer is `NULL`. Does not check
`InitCheck()` and does not check the calendar pointer. A constructor that
failed after allocating the formatter, or a copy whose calendar clone came
back `NULL`, still reaches `fCalendar->setTime()`.

Takes "now" from `time(NULL)` and does not check for `-1`. Sets the calendar
to that time in milliseconds (`seconds * 1000` as a `double`) and the target
the same way from `timeValue`. Returns `B_ERROR` when `setTime` fails.

Then walks year, month, week, day, hour, minute, second. The ICU fields are
`UCAL_YEAR`, `UCAL_MONTH`, `UCAL_WEEK_OF_MONTH`, `UCAL_DAY_OF_WEEK`,
`UCAL_HOUR_OF_DAY`, `UCAL_MINUTE`, `UCAL_SECOND`. Day is day-of-week, not
day-of-month. Week is week-of-month. The first field whose absolute
difference is at least 1 is kept, and the loop stops. `fieldDifference`
returns `B_ERROR` from this method when ICU fails. When every field is 0, the
unit stays seconds and the difference stays the last field's value. That pair
is given to `formatNumeric`. The UTF-8 result is appended to `string`.
Returns `B_ERROR` when that call fails, and `B_OK` after the append. Text
already in `string` is kept.

Source: `src/kanso/kits/locale/RelativeDateTimeFormat.cpp:121`
