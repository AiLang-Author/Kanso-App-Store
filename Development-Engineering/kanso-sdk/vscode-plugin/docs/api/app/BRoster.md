# BRoster

- Header: `<Roster.h>`
- Kit: app
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BRoster` leaves out.
The client sends the text. The registrar checks the scheme and launches
the handler outside this call.

## Methods

### OpenURL

```cpp
status_t OpenURL(const char* url) const;
```

A `NULL` or empty `url` returns `B_BAD_VALUE`. Otherwise it builds
`B_REG_OPEN_URL`, adds the string field `"url"`, and
`fMessenger.SendMessage`s it. If the send returns `B_OK`, the reply's
`what` is not `B_REG_SUCCESS`, and `FindInt32("error")` fails, the
result is `B_ERROR`. A found `"error"` int32 is the result. A
`B_REG_SUCCESS` reply returns `B_OK`.

The registrar handles `B_REG_OPEN_URL` with
`kanso::url_opener::HandleOpenUrl`. `UrlAllowed` requires a non-NULL
string of length 1 through 8192, no byte `<= 0x20` or equal to `0x7f`,
and a scheme of `http`, `https`, or `mailto` before the first colon.
The MIME type is `application/x-vnd.Be.URL.` plus that scheme.
`UrlStart` creates a detached thread and the reply is sent when
`pthread_create` returns, before `be_roster->Launch` finishes. Launch
errors other than `B_OK` and `B_ALREADY_RUNNING` are printed from that
thread and are not a later reply. A rejected URL replies `B_REG_ERROR`
with `B_BAD_VALUE`. A failed `pthread_create` replies with
`B_FROM_POSIX_ERROR` of that error.

Source: `src/kanso/kits/app/Roster.cpp:887`
