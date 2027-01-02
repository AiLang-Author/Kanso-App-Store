# BTimeZone

- Header: `<TimeZone.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BTimeZone` leaves
out.

## Methods

### SetLanguage

```cpp
status_t SetLanguage(const BLanguage* language);
```

Returns `SetTo(fZoneID, language)`. That deletes the current ICU locale
and timezone, clears the initialized-field mask, and creates a timezone
from `fZoneID`. An empty id uses `TimeZone::createDefault()`. A `NULL`
timezone sets `fInitStatus` to `B_NAME_NOT_FOUND` and returns it. A
non-NULL `language` allocates `new Locale(language->Code())`. That
allocation failing sets `fInitStatus` to `B_NO_MEMORY` and returns it,
leaving the new timezone in place. On success the timezone id is
appended onto `fZoneID` through a `BStringByteSink`. `fZoneID` is not
cleared first. `fInitStatus` becomes `B_OK`.

Source: `src/kanso/kits/locale/TimeZone.cpp:237`
