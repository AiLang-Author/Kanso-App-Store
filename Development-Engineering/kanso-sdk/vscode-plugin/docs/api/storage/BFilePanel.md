# BFilePanel

- Header: `<FilePanel.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BFilePanel` leaves
out. The public header is `FilePanel.h`. The body is in the tracker kit.

## Methods

### SetNodeFlavors

```cpp
void SetNodeFlavors(uint32 flavors);
```

Takes an `AutoLock` of `fWindow`. If the lock fails, it returns and the
mask stays as it was. Otherwise it calls `TFilePanel::SetNodeFlavors`,
which assigns `fNodeFlavors` and does nothing else. A `flavors` value of
`0` is stored as `0`. The constructor treats `0` as `B_FILE_NODE`; this
setter does not. `TFilePanel::AdjustButton()` is what later enables the
default button from the mask. This call does not run that.

Source: `src/kanso/kits/tracker/FilePanel.cpp:260`, `src/kanso/kits/tracker/FilePanelPriv.h:79`
