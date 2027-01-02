# BLocale

- Header: `<Locale.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BLocale` leaves
out. The compare and sort-key calls are inline forwards to the collator.

## Methods

### Default

```cpp
static const BLocale* Default();
```

Returns the locale pointer from `BLocaleRoster::Default()->GetDefaultLocale()`.

Source: `src/kanso/kits/locale/Locale.cpp:41`

### StringCompare

```cpp
int StringCompare(const char* s1, const char* s2) const;
int StringCompare(const BString* s1, const BString* s2) const;
```

The character-pointer overload returns `fCollator.Compare(s1, s2)`.
The `BString` overload returns
`fCollator.Compare(s1->String(), s2->String())`. Neither checks its
pointers for `NULL`.

Source: `src/kanso/libs/include/kanso/locale/Locale.h:65`, `src/kanso/libs/include/kanso/locale/Locale.h:72`

### GetSortKey

```cpp
void GetSortKey(const char* string, BString* sortKey) const;
```

Calls `fCollator.GetSortKey(string, sortKey)`. The pointers are not
checked here.

Source: `src/kanso/libs/include/kanso/locale/Locale.h:79`
