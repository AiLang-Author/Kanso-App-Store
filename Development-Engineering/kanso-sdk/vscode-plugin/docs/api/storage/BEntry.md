# BEntry

- Header: `<Entry.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BEntry` leaves out.

## Methods

### Name

```cpp
const char* Name() const;
```

Returns `NULL` when `fCStatus` is not `B_OK`. Otherwise returns `fName`.
`_SetName()` owns that pointer: it `free`s the previous name and
`strdup`s the leaf. `Unset()` frees `fName`, sets it to `NULL`, and sets
`fCStatus` to `B_NO_INIT`.

Source: `src/kanso/kits/storage/Entry.cpp:195`
