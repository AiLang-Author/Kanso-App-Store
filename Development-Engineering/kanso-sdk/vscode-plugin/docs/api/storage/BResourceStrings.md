# BResourceStrings

- Header: `<ResourceStrings.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Loads resources of type `'CSTR'` (`RESOURCE_TYPE`) from a file and looks them
up by id. `FindString()` returns a pointer into that resource data. Do not
free it. It is invalid after `SetStringFile()` or destruction. A resource
whose length is 0 is stored as no string, so it looks the same as a missing
id. A second resource with the same id is the one found. A negative id is
used as `id % tableSize`, and that remainder can be negative.

The string lock is taken by `FindString()` and `SetStringFile()` and released
before they return. `NewString()` copies only after `FindString()` has
unlocked. The destructor takes the lock and does not unlock it; the lock is
then destroyed with the object.

## Methods

### Constructor

```cpp
BResourceStrings();
BResourceStrings(const entry_ref& ref);
```

Both call `SetStringFile()`. The empty constructor passes `NULL`, which means
the application file. That path is not stored on the object, so a later
`GetStringFile()` returns `B_ENTRY_NOT_FOUND` even when `InitCheck()` is
`B_OK`. The `entry_ref` constructor loads that file and remembers the ref.
Either can fail; call `InitCheck()`.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:29`, `src/kanso/kits/storage/ResourceStrings.cpp:46`

### InitCheck

```cpp
status_t InitCheck();
```

Returns the status of the last `SetStringFile()`, including the one the
constructor ran. `B_OK` means the file was opened and its `'CSTR'` resources
were indexed. It is not a const method.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:74`

### NewString

```cpp
virtual BString* NewString(int32 id);
```

Returns a new `BString` holding the text of `id`, or `NULL` when
`InitCheck()` is not `B_OK`, the id is missing, the stored text is `NULL`,
or the allocation fails. The caller deletes the `BString`. The copy is made
after the string lock has been released, so a `SetStringFile()` on another
thread can free the text before the copy.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:90`

### FindString

```cpp
virtual const char* FindString(int32 id);
```

Returns the text for `id`, or `NULL` when the object is not initialized or
the id is missing or was stored empty. The pointer is into the resource
data owned by this object. Do not free it. The lock is released before
return, so the pointer is only safe until `SetStringFile()` or destruction,
and not across those calls on another thread.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:112`

### SetStringFile

```cpp
virtual status_t SetStringFile(const entry_ref* ref);
```

Drops the previous strings and file. When `ref` is `NULL`, opens the
application file and does not remember a ref for `GetStringFile()`. When
`ref` is not `NULL`, copies it and opens that file read-only. Indexes every
`'CSTR'` resource by id.

Returns `B_OK` when the file was read. Returns `B_NO_MEMORY` when the
resource object or the table cannot be allocated, the error from opening the
file, or `B_ERROR` when a resource's info or bytes cannot be read. On
failure the object is empty and `InitCheck()` is that error. The call holds
the string lock for the whole replacement.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:132`

### GetStringFile

```cpp
status_t GetStringFile(entry_ref* outRef);
```

Copies the ref last passed to `SetStringFile()` into `outRef`.

Returns `B_BAD_VALUE` when `outRef` is `NULL`. Returns whatever `InitCheck()`
returns when that is not `B_OK`. Returns `B_ENTRY_NOT_FOUND` when no ref was
stored, which is the application-file case. Returns `B_OK` after the copy.

Source: `src/kanso/kits/storage/ResourceStrings.cpp:212`
