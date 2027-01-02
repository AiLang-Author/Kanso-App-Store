# BTextToolTip

- Header: `<ToolTip.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BTextToolTip` leaves
out. The header is `ToolTip.h`.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* archive, bool deep = …) const;
```

Returns `BToolTip::Archive(archive, deep)`. That calls
`BArchivable::Archive` and, when `fIsSticky` is true, `AddBool("sticky",
true)`, replacing the status with the add. This method adds no further
field. The text is not written. The `BMessage` constructor's body is
empty, so it does not build `fTextView`. `~BTextToolTip()` deletes
`fTextView`. `Instantiate()` uses that constructor after checking the
class name `BTextToolTip`.

Source: `src/kanso/kits/interface/ToolTip.cpp:183`
