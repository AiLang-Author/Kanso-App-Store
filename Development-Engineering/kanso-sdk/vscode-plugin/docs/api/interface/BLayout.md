# BLayout

- Header: `<Layout.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BLayout` leaves out.
`AllArchived()` and `Perform()` do not add layout-specific behaviour
beyond `BLayoutItem`.

## Methods

### AllArchived

```cpp
virtual status_t AllArchived(BMessage* archive) const;
```

Returns `BLayoutItem::AllArchived(archive)`. That constructs a
`BArchiver` on `archive` and returns `BArchivable::AllArchived()`, which
returns `B_OK`. `Finish()` is not called. `archive` is not checked for
`NULL`.

Source: `src/kanso/kits/interface/Layout.cpp:461`

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Returns `BLayoutItem::Perform()`, which returns `BArchivable::Perform()`.
The only codes handled there are `PERFORM_CODE_ALL_ARCHIVED` (2000) and
`PERFORM_CODE_ALL_UNARCHIVED` (2001). Both call `BArchivable`'s own hooks
and return `B_OK`. Every other code returns `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/interface/Layout.cpp:638`
