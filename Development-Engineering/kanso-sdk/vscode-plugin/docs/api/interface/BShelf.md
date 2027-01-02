# BShelf

- Header: `<Shelf.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BShelf` leaves out.

## Methods

### ResolveSpecifier

```cpp
virtual BHandler* ResolveSpecifier(BMessage* message, int32 index, BMessage* specifier, int32 form, const char* property);
```

Matches `message` against `sShelfPropertyList`. `"Replicant"` with count
or create (direct) sets the target to this shelf. `"Replicant"` with
delete or get (index, reverse index, name, or id) pops a specifier; a
failed pop keeps this shelf as the target, and a successful pop sets
the current specifier to `index` and falls through. The third
`"Replicant"` entry calls `_GetProperty`. It reads `"index"` and
`ReplicantAt`. When that succeeds, the replicant is set, and `index ==
0` returns this shelf immediately. A failed lookup replies
`B_MESSAGE_NOT_UNDERSTOOD` with `B_BAD_INDEX` and the text "Cannot find
replicant at/with specified index/name." and still pops a specifier.

With no replicant, a target already chosen is returned. Otherwise the
call returns `BHandler::ResolveSpecifier`.

With a replicant, `GetCurrentSpecifier` failure replies
`B_MESSAGE_NOT_UNDERSTOOD` with that error and returns `NULL`. A match
on `"ID"`, `"Name"`, `"Signature"`, or `"Suites"` sets the current
specifier to `index` and keeps this shelf. `"View"` sets the target to
the replicant and pops a specifier. Any other match replies
`B_MESSAGE_NOT_UNDERSTOOD` with `B_BAD_SCRIPT_SYNTAX` and the text
"Didn't understand the specifier(s)" and returns `NULL`.

Source: `src/kanso/kits/interface/Shelf.cpp:750`

### Overrides

- `Perform`: returns `BHandler::Perform(code, data)`, which forwards to `BArchivable::Perform`.

Source: `src/kanso/kits/interface/Shelf.cpp:850`
