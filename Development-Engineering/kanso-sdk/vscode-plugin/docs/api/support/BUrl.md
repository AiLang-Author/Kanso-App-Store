# BUrl

- Header: `<Url.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BUrl` leaves out.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Calls `BArchivable::Archive(into, deep)`. A `NULL` `into` makes that
return `B_BAD_VALUE`. On `B_OK`, adds the string `"be:url string"` with
`UrlString()` and returns that status. The `BMessage` constructor reads
the same field name and, when the find succeeds, calls
`SetUrlString(url, false)`.

Source: `src/kanso/kits/support/Url.cpp:691`
