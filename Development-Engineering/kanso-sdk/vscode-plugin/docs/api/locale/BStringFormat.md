# BStringFormat

- Header: `<StringFormat.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Formats one `int64` with an ICU message pattern. The pattern is the
constructor argument, not a string loaded from the catalog. `Format()` appends
to the caller's `BString`. It does not clear it first.

## Methods

### Constructor

```cpp
BStringFormat(const BLanguage& language, const BString pattern);
BStringFormat(const BString pattern);
```

The first passes `language` to `BFormat` with a default
`BFormattingConventions`, which is ICU's default locale and not conventions
taken from `language`. The message formatter then uses `language`'s ICU
locale, the full one, not only `Code()`. The second uses `BFormat()`'s default
locale and that locale's language for the message formatter.

Both build an ICU `MessageFormat` from `pattern` as UTF-8. `InitCheck()` is
`B_OK` when that succeeds. It is `B_NO_MEMORY` when the allocation leaves a
`NULL` pointer, and `B_ERROR` when ICU reports an error. On that error the
formatter is deleted and the pointer set to `NULL`. The language's ICU locale
is dereferenced with no `NULL` check. An empty pattern is still handed to ICU.

Source: `src/kanso/kits/locale/StringFormat.cpp:25`, `src/kanso/kits/locale/StringFormat.cpp:32`

### Destructor

```cpp
~BStringFormat();
```

Deletes the ICU formatter. A `NULL` formatter is a no-op delete.

Source: `src/kanso/kits/locale/StringFormat.cpp:39`

### InitCheck

```cpp
status_t InitCheck();
```

Returns the status from construction. Not `const`, and it does not change the
object. This hides `BFormat::InitCheck()`.

Source: `src/kanso/kits/locale/StringFormat.cpp:46`

### Format

```cpp
status_t Format(BString& buffer, const int64 arg) const;
```

Returns `fInitStatus` when that is not `B_OK`, and does not write `buffer`.
Otherwise formats `arg` as the single ICU argument and appends the UTF-8
result to `buffer`. Text already in `buffer` stays. Returns `B_ERROR` when
ICU fails, and then nothing is appended. Returns `B_OK` after a successful
append. The field position ICU fills is ignored. There is no second argument.

Source: `src/kanso/kits/locale/StringFormat.cpp:53`
