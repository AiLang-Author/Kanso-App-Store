# BWindow

- Header: `<Window.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BWindow` leaves out.
`Perform()` is the binary-compatibility entry the layout system uses to call
`SetLayout()` on a `BWindow` that was built before that method existed.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

`code` `PERFORM_CODE_SET_LAYOUT` (1006) reads `data` as a
`perform_data_set_layout` and calls `BWindow::SetLayout()` with its `layout`
pointer. That adopts the layout view's colors onto the window's top view and
installs the layout there. The call is to this class's `SetLayout()`, not to
an override in a subclass. `data` is not checked for `NULL`.

Any other code is passed to `BLooper::Perform()`, which ends in
`BArchivable::Perform()`. That handles `PERFORM_CODE_ALL_ARCHIVED` (2000) and
`PERFORM_CODE_ALL_UNARCHIVED` (2001) by calling `BArchivable`'s own hooks,
which return `B_OK`, and returns `B_NAME_NOT_FOUND` for every other code.
The layout size codes a `BView` understands are not handled here.

This method does not lock the window.

Source: `src/kanso/kits/interface/Window.cpp:2206`
