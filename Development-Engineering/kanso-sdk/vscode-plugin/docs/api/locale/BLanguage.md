# BLanguage

- Header: `<Language.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Names one language as an ICU locale and can ask for its display name or a flag
bitmap. It does not load the weekday, month, or yes/no strings: `GetString()`
returns `NULL` for every id. `Direction()` stays left to right, because nothing
in this class writes another direction.

## Methods

### Constructor

```cpp
BLanguage();
BLanguage(const char* language);
BLanguage(const BLanguage& other);
```

The first two both set the direction to `B_LEFT_TO_RIGHT` and call `SetTo()`.
The empty constructor passes `NULL`, which is ICU's default locale, and ignores
the status from `SetTo()`. The `const char*` constructor does the same with
`language`, including a `NULL` language. A bad id leaves a bogus ICU locale in
place and the constructor still finishes. See `SetTo()`.

The copy constructor assigns from `other`. That deletes any locale this object
had and stores `other`'s `clone()`, or `NULL` when the source has none.
`clone()`'s result is not checked. The direction is copied. A copied object
still has no path to `B_RIGHT_TO_LEFT`: the source can only have been set to
`B_LEFT_TO_RIGHT`.

Source: `src/kanso/kits/locale/Language.cpp:32`, `src/kanso/kits/locale/Language.cpp:41`, `src/kanso/kits/locale/Language.cpp:50`

### SetTo

```cpp
status_t SetTo(const char* language);
```

Deletes the previous ICU locale and constructs one from `language`. A `NULL`
language is ICU's default locale, the same as ICU's default constructor.
Returns `B_NO_MEMORY` when that allocation leaves the pointer `NULL`. The
allocation is `new`, not `new(std::nothrow)`.

When ICU marks the locale bogus, the bogus locale is kept and this returns
`B_BAD_VALUE`. A bogus locale's language, script, country, and name are empty
strings. Otherwise returns `B_OK`.

Source: `src/kanso/kits/locale/Language.cpp:65`

### GetNativeName

```cpp
status_t GetNativeName(BString& name) const;
```

Replaces `name` with this locale's display name as ICU writes it for the locale
itself, then title-cases it in that locale. Returns `B_OK`. Does not check the
ICU pointer. After `SetTo()` returned `B_BAD_VALUE` the locale is bogus and the
name comes from that empty locale. A `NULL` ICU pointer is dereferenced.

Source: `src/kanso/kits/locale/Language.cpp:80`

### GetName

```cpp
status_t GetName(BString& name, const BLanguage* displayLanguage = NULL) const;
```

Replaces `name` with this locale's display name in another language, without
title case. When `displayLanguage` is `NULL`, the language id is the first
`"language"` string from `BLocaleRoster::Default()->GetPreferredLanguages()`.
If that call or the lookup fails, `name` is left unchanged and that status is
returned. The roster pointer is not checked. A non-`NULL` `displayLanguage`
contributes only `Code()`, so country, script, and variant are dropped. Returns
`B_OK` after the name is written. Does not check the ICU pointer.

Source: `src/kanso/kits/locale/Language.cpp:94`

### GetString

```cpp
const char* GetString(uint32 id) const;
```

Returns `NULL` for every `id`. An id outside
`B_LANGUAGE_STRINGS_BASE .. B_LANGUAGE_STRINGS_BASE + B_NUM_LANGUAGE_STRINGS - 1`
returns `NULL` from that range check. Every id inside the range returns `NULL`
from the next statement. The ICU fetch after that return is not compiled in.

`B_NUM_LANGUAGE_STRINGS` is `B_AB_MON_12 - B_LANGUAGE_STRINGS_BASE`, so
`B_YES_EXPRESSION`, `B_NO_EXPRESSION`, `B_YES_STRING`, and `B_NO_STRING` are
outside the range even though they sit in the same enum.

Source: `src/kanso/kits/locale/Language.cpp:131`

### GetIcon

```cpp
status_t GetIcon(BBitmap* result) const;
```

Asks the default locale roster for a country flag and passes `Code()`, the
language subtag, not `CountryCode()`. The caller owns `result`. This method
does not allocate it and does not check it for `NULL`.

`GetFlagIconForCountry()` returns `B_BAD_VALUE` when the code is `NULL` or
shorter than two characters, `B_ERROR` when its lock fails, and the resources
status when those cannot be opened. Otherwise it lowercases the last two
characters, loads a vector-icon resource named `"flag-"` plus those two
letters, and draws it into `result`. A missing resource is
`B_NAME_NOT_FOUND`. The roster's `GetFlagIconForLanguage()`, which looks up a
language icon and then a default country, is not called.

`Code()` for `"en_US"` is `"en"`, so the resource is `"flag-en"`. A three-letter
code uses its last two letters. `BLocaleRoster::Default()` is not checked; it
is `NULL` when the roster's `new(std::nothrow)` failed, and `pthread_once` does
not try again.

Source: `src/kanso/kits/locale/Language.cpp:124`

### Code

```cpp
const char* Code() const;
```

Returns ICU's language subtag. The pointer belongs to the ICU locale inside
this object. Do not free it, and do not use it after `SetTo()`, assignment, or
destruction. It is an empty string when the locale is bogus, not `NULL`.
Dereferences a `NULL` ICU pointer.

Source: `src/kanso/kits/locale/Language.cpp:146`

### CountryCode

```cpp
const char* CountryCode() const;
```

Returns ICU's country subtag, or `NULL` when it is missing or empty. A bogus
locale returns `NULL`. The non-`NULL` pointer has the same lifetime as
`Code()`.

Source: `src/kanso/kits/locale/Language.cpp:153`

### ScriptCode

```cpp
const char* ScriptCode() const;
```

Returns ICU's script subtag, or `NULL` when it is missing or empty. Same
lifetime as `Code()`.

Source: `src/kanso/kits/locale/Language.cpp:164`

### Variant

```cpp
const char* Variant() const;
```

Returns ICU's variant subtag, or `NULL` when it is missing or empty. Same
lifetime as `Code()`.

Source: `src/kanso/kits/locale/Language.cpp:175`

### ID

```cpp
const char* ID() const;
```

Returns ICU's full locale name (`getName()`). Same lifetime as `Code()`. An
empty string when the locale is bogus.

Source: `src/kanso/kits/locale/Language.cpp:186`

### IsCountrySpecific

```cpp
bool IsCountrySpecific() const;
```

Returns true when `CountryCode()` is not `NULL`.

Source: `src/kanso/kits/locale/Language.cpp:193`

### IsVariant

```cpp
bool IsVariant() const;
```

Returns true when `Variant()` is not `NULL`.

Source: `src/kanso/kits/locale/Language.cpp:200`

### Direction

```cpp
uint8 Direction() const;
```

Returns `fDirection`. The constructors set it to `B_LEFT_TO_RIGHT` (0), and
assignment copies it. No method sets `B_RIGHT_TO_LEFT` or `B_TOP_TO_BOTTOM`.
Every object this class can build returns `B_LEFT_TO_RIGHT`.

Source: `src/kanso/kits/locale/Language.cpp:207`
