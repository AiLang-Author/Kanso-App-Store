# BLayoutItem

- Header: `<LayoutItem.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BLayoutItem` leaves
out. They are the archive hooks and the binary-compatibility entry.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Builds a `BArchiver` on `into`, calls `BArchivable::Archive()`, and on
`B_OK` returns `Finish()` of that result. A failed archive is returned
without `Finish()`. `into` is not checked for `NULL`. `deep` is passed
on and not read here.

Source: `src/kanso/kits/interface/LayoutItem.cpp:154`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Returns `BArchivable::Perform()`. `PERFORM_CODE_ALL_UNARCHIVED` (2001)
and `PERFORM_CODE_ALL_ARCHIVED` (2000) call `BArchivable`'s own hooks,
which return `B_OK`. `arg` is not checked for `NULL`. Every other code
returns `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/interface/LayoutItem.cpp:207`

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* into) const;
```

Constructs a `BArchiver` on `into` and returns
`BArchivable::AllArchived(into)`, which returns `B_OK`. `Finish()` is
not called. `into` is not checked for `NULL`.

Source: `src/kanso/kits/interface/LayoutItem.cpp:167`

### AllUnarchived

```cpp
virtual status_t AllUnarchived(const BMessage* from);
```

Returns `BArchivable::AllUnarchived(from)`, which returns `B_OK`. `from`
is not read.

Source: `src/kanso/kits/interface/LayoutItem.cpp:175`
