# BHandler

- Header: `<Handler.h>`
- Kit: app
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BHandler` leaves out.
`Perform()` is the pass-through from handlers and loopers to
`BArchivable`.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Forwards both arguments to `BArchivable::Perform()`. That handles
`PERFORM_CODE_ALL_UNARCHIVED` (2001) and `PERFORM_CODE_ALL_ARCHIVED`
(2000) by calling `BArchivable`'s own hooks, which return `B_OK`, and
returns `B_NAME_NOT_FOUND` for every other code. `arg` is not checked
for `NULL` on the two codes that read it. This method does not lock.

Source: `src/kanso/kits/app/Handler.cpp:600`
