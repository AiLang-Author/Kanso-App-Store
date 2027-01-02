# BApplication

- Header: `<Application.h>`
- Kit: app
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BApplication` leaves out.
`Perform()` adds no application-specific behaviour. It is the pass-through
the binary-compatibility path uses to reach `BArchivable`.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code d, void* arg);
```

Forwards `d` and `arg` to `BLooper::Perform()`, which forwards them to
`BHandler::Perform()`, which forwards them to `BArchivable::Perform()`.

`PERFORM_CODE_ALL_UNARCHIVED` (2001) writes `BArchivable::AllUnarchived()`
into `arg`, cast to `perform_data_all_unarchived`. `PERFORM_CODE_ALL_ARCHIVED`
(2000) does the same with `AllArchived()` and `perform_data_all_archived`.
Both of those hooks are `BArchivable`'s, and both return `B_OK`. `arg` is not
checked for `NULL`. Every other code returns `B_NAME_NOT_FOUND`.

This method does not lock the application looper.

Source: `src/kanso/kits/app/Application.cpp:1168`
