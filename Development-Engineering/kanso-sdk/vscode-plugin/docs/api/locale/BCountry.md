# BCountry

- Header: `<Country.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BCountry` leaves out.

## Methods

### GetNativeName

```cpp
status_t GetNativeName(BString& name) const;
```

`InitCheck()` first. A `NULL` ICU locale returns `B_NO_MEMORY`. A bogus
locale returns `B_BAD_DATA`. Otherwise it asks the locale for its
display country in that same locale, title-cases the string, truncates
`name`, and appends the UTF-8 through a `BStringByteSink`. It returns
`B_OK`.

Source: `src/kanso/kits/locale/Country.cpp:94`

### GetAvailableTimeZones

```cpp
status_t GetAvailableTimeZones(BMessage* timeZones) const;
```

`InitCheck()` first and returns that status when it is not `B_OK`.
Otherwise it returns
`BLocaleRoster::Default()->GetAvailableTimeZonesForCountry(timeZones, Code())`.
That roster method returns `B_BAD_VALUE` when `timeZones` is `NULL`.

Source: `src/kanso/kits/locale/Country.cpp:194`
