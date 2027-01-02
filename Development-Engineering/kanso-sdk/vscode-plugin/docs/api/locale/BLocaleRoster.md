# BLocaleRoster

- Header: `<LocaleRoster.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BLocaleRoster`
leaves out.

## Methods

### GetAvailableTimeZonesWithRegionInfo

```cpp
status_t GetAvailableTimeZonesWithRegionInfo(BMessage* timeZonesWithRegonInfo) const;
```

A `NULL` message returns `B_BAD_VALUE`. Otherwise it enumerates
canonical zone ids. The enumeration pointer is not tested before
`count()`. For each id it adds a `"timeZone"` string and, after
`TimeZone::getRegion` into a 5-byte buffer, a `"region"` string. An ICU
failure sets the result to `B_ERROR` and stops. `AddString` failures
are ignored. The enumeration is deleted. The parameter name in the
header is `timeZonesWithRegonInfo`.

Source: `src/kanso/kits/locale/LocaleRoster.cpp:279`

### GetCatalog

```cpp
BCatalog* GetCatalog();
```

Returns a function-local static `BCatalog` after
`_GetCatalog(&sCatalog, &sCatalogInitOnce)`. That runs
`_InitializeCatalog` once. The initializer finds the loaded image whose
data range contains the catalog pointer and loads that image's catalog.
`GetCatalog` ignores the init status and still returns the static
catalog. The symbol is marked hidden.

Source: `src/kanso/kits/locale/CatalogStub.cpp:17`

### GetDefaultLocale

```cpp
const BLocale* GetDefaultLocale() const;
```

Returns the address of `fData->fDefaultLocale`.

Source: `src/kanso/kits/locale/LocaleRoster.cpp:174`
