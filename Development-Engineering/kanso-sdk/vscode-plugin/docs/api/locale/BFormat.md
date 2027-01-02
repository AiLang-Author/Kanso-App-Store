# BFormat

- Header: `<Format.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base for the locale formatters. It stores a `BLanguage`, a
`BFormattingConventions`, and a status. It does not format a string itself.
The constructors are protected. Nothing in this class locks those fields,
even though the header includes `Locker.h`.

## Methods

### Constructor

```cpp
BFormat(const BLocale* locale = NULL);
BFormat(const BLanguage& language, const BFormattingConventions& conventions);
BFormat(const BFormat& other);
```

The first constructor uses `locale` when it is not `NULL`. A `NULL` locale is
replaced with `BLocaleRoster::Default()->GetDefaultLocale()`. That roster
pointer is not checked. `GetDefaultLocale()` returns the address of the
default locale object, so the following `NULL` test is not what that function
returns. If it were `NULL`, the status would be `B_BAD_DATA` and the language
and conventions would stay default-constructed. Otherwise the locale's
conventions and language are copied. The status of
`GetFormattingConventions()` or `GetLanguage()` is kept, and a failure leaves
the language and conventions default-constructed.

The second constructor copies `language` and `conventions` and sets the status
to `B_OK`. It does not look at whether that language's own ICU locale is
bogus.

The copy constructor copies the conventions, the language, and the status.
A failed object stays failed.

Source: `src/kanso/kits/locale/Format.cpp:10`, `src/kanso/kits/locale/Format.cpp:24`, `src/kanso/kits/locale/Format.cpp:31`

### Destructor

```cpp
virtual ~BFormat();
```

Protected and empty. A subclass frees whatever formatter it allocated.

Source: `src/kanso/kits/locale/Format.cpp:40`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the status stored by the constructor. `B_OK` means the language and
conventions were copied. It does not try the operation again.

Source: `src/kanso/kits/locale/Format.cpp:46`
