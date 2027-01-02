# BCatalogData

- Header: `<CatalogData.h>`
- Kit: locale
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The base of one catalog's data, chained by `SetNext()` for a language and its
fallback. Add-ons supply the real strings. This class stores the signature,
the language name, and a fingerprint, and refuses every read and write. The
two `GetString()` methods are pure virtual: there is no body here, and a
concrete catalog has to implement both. The destructor does not delete
`Next()`. The chain is not owned.

`InitCheck()` stays `B_NO_INIT` until a subclass writes `fInitCheck`.

## Methods

### Constructor

```cpp
BCatalogData(const char* signature, const char* language, uint32 fingerprint);
```

Copies `signature`, `language`, and `fingerprint`. A `NULL` signature or
language is stored as an empty string. The status is `B_NO_INIT`. The next
link is `NULL`. Nothing is loaded.

Source: `src/kanso/kits/locale/CatalogData.cpp:10`

### GetString

```cpp
virtual const char* GetString(const char* string, const char* context = NULL, const char* comment = NULL);
virtual const char* GetString(uint32 id);
```

Not defined in this class. A subclass returns the translation. This base does
not say who owns that pointer or what `context` and `comment` must match.

Source: `src/kanso/libs/include/kanso/locale/CatalogData.h:34`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns `fInitCheck`. The constructor sets `B_NO_INIT` and no method here
changes it.

Source: `src/kanso/kits/locale/CatalogData.cpp:37`

### Next

```cpp
BCatalogData* Next();
```

Returns the next catalog in the chain, or `NULL`. Inline in the header. The
pointer is not a new reference. Do not delete it unless you own the chain.

Source: `src/kanso/libs/include/kanso/locale/CatalogData.h:92`

### CanHaveData

```cpp
virtual bool CanHaveData() const;
```

Returns false. A subclass that can load a `BMessage` by name or id has to
override this and `GetData()`.

Source: `src/kanso/kits/locale/CatalogData.cpp:44`

### GetData

```cpp
virtual status_t GetData(const char* name, BMessage* msg);
virtual status_t GetData(uint32 id, BMessage* msg);
```

Returns `EOPNOTSUPP` (95). Does not read `name`, `id`, or `msg`, and does not
write `msg`. `msg` may be `NULL`. The value is the positive errno, not a
negative `B_` code, so a test for `status < 0` does not see it.

Source: `src/kanso/kits/locale/CatalogData.cpp:51`, `src/kanso/kits/locale/CatalogData.cpp:58`

### SetString

```cpp
virtual status_t SetString(const char* string, const char* translated, const char* context = NULL, const char* comment = NULL);
virtual status_t SetString(int32 id, const char* translated);
```

Returns `EOPNOTSUPP`. Does not read the pointers or the id. A subclass that
can edit the catalog overrides these.

Source: `src/kanso/kits/locale/CatalogData.cpp:65`, `src/kanso/kits/locale/CatalogData.cpp:73`

### CanWriteData

```cpp
virtual bool CanWriteData() const;
```

Returns false. No method in this class writes catalog data, so a caller that
checks this before `SetData()` will not try the write.

Source: `src/kanso/kits/locale/CatalogData.cpp:80`

### SetData

```cpp
virtual status_t SetData(const char* name, BMessage* msg);
virtual status_t SetData(uint32 id, BMessage* msg);
```

Returns `EOPNOTSUPP`. Does not read `msg`.

Source: `src/kanso/kits/locale/CatalogData.cpp:87`, `src/kanso/kits/locale/CatalogData.cpp:94`

### ReadFromFile

```cpp
virtual status_t ReadFromFile(const char* path = NULL);
```

Returns `EOPNOTSUPP`. `path` is ignored, including `NULL`.

Source: `src/kanso/kits/locale/CatalogData.cpp:101`

### ReadFromAttribute

```cpp
virtual status_t ReadFromAttribute(const entry_ref& appOrAddOnRef);
```

Returns `EOPNOTSUPP`. The ref is ignored.

Source: `src/kanso/kits/locale/CatalogData.cpp:108`

### ReadFromResource

```cpp
virtual status_t ReadFromResource(const entry_ref& appOrAddOnRef);
```

Returns `EOPNOTSUPP`. The ref is ignored.

Source: `src/kanso/kits/locale/CatalogData.cpp:115`

### WriteToFile

```cpp
virtual status_t WriteToFile(const char* path = NULL);
```

Returns `EOPNOTSUPP`. `path` is ignored.

Source: `src/kanso/kits/locale/CatalogData.cpp:122`

### WriteToAttribute

```cpp
virtual status_t WriteToAttribute(const entry_ref& appOrAddOnRef);
```

Returns `EOPNOTSUPP`. The ref is ignored.

Source: `src/kanso/kits/locale/CatalogData.cpp:129`

### WriteToResource

```cpp
virtual status_t WriteToResource(const entry_ref& appOrAddOnRef);
```

Returns `EOPNOTSUPP`. The ref is ignored.

Source: `src/kanso/kits/locale/CatalogData.cpp:136`

### MakeEmpty

```cpp
virtual void MakeEmpty();
```

Does nothing. `CountItems()` stays 0. A subclass that stores entries has to
override both.

Source: `src/kanso/kits/locale/CatalogData.cpp:143`

### CountItems

```cpp
virtual int32 CountItems() const;
```

Returns 0. `MakeEmpty()` does not change that, and this base has no table
of entries to count.

Source: `src/kanso/kits/locale/CatalogData.cpp:148`

### SetNext

```cpp
void SetNext(BCatalogData* next);
```

Stores `next`, including `NULL`. Does not delete the previous link or the new
one. Does not check for a cycle.

Source: `src/kanso/kits/locale/CatalogData.cpp:155`

### UpdateFingerprint

```cpp
virtual void UpdateFingerprint();
```

Protected. Sets the fingerprint to 0. It does not hash the catalog, so two
versions of the same signature compare as the same fingerprint after this
call. A subclass that wants a mismatch check has to override it.

Source: `src/kanso/kits/locale/CatalogData.cpp:28`
