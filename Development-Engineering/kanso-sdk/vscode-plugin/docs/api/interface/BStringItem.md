# BStringItem

- Header: `<StringItem.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BStringItem` leaves
out.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code code, void* arg);
```

Returns `BListItem::Perform(code, arg)`, which returns
`BArchivable::Perform(code, arg)`. Codes 2001 and 2000 call
`AllUnarchived` or `AllArchived` through `arg` and return `B_OK`. Both
of those hooks return `B_OK`. `arg` is not checked for `NULL`. Every
other code returns `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/interface/StringItem.cpp:138`, `src/kanso/kits/interface/ListItem.cpp:159`
