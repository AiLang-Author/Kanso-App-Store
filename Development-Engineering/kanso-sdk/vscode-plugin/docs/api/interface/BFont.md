# BFont

- Header: `<Font.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BFont` leaves out.
A load sends the font to the app server and stores the ids it replies
with.

## Methods

### LoadFont

```cpp
status_t LoadFont(const char* path);
status_t LoadFont(const char* path, uint16 index, uint16 instance);
status_t LoadFont(const area_id fontAreaID, size_t size = …, size_t offset = …);
status_t LoadFont(const area_id fontAreaID, size_t size, size_t offset, uint16 index, uint16 instance);
```

The path call with no index calls `LoadFont(path, 0, 0)`. That sends
`AS_ADD_FONT_FILE` with the path, index, and instance. The area call
with no index calls `LoadFont(fontAreaID, size, offset, 0, 0)`. That
takes `kanso_area_fd(fontAreaID)` and returns the negative status when
the area is unknown. It does not close that fd. The header says the fd
is the area's own memfd. `AttachFile` dups it into the message.
`AS_ADD_FONT_MEMORY` carries the fd, size, offset, index, and instance.

Both sends start `status` at `B_ERROR`. If `FlushWithReply` fails, the
reply code is left unchanged and this returns `B_ERROR`. A reply code
other than `B_OK` is returned and the font is left as it was. On
`B_OK` it reads `fFamilyID`, `fStyleID`, and `fFace`, and sets
`fHeight.ascent` and `fExtraFlags` to the uninitialized sentinels.

Source: `src/kanso/kits/interface/Font.cpp:1473`, `src/kanso/kits/interface/Font.cpp:1480`, `src/kanso/kits/interface/Font.cpp:1503`, `src/kanso/kits/interface/Font.cpp:1510`

### UnloadFont

```cpp
status_t UnloadFont();
```

Sends `AS_REMOVE_FONT` with `fFamilyID` and `fStyleID`. `status` starts
at `B_ERROR`. A failed flush returns `B_ERROR`. Any other non-`B_OK`
reply is returned and the font is unchanged. On `B_OK` it copies
`fFamilyID`, `fStyleID`, `fFace`, and `fExtraFlags` from `sPlainFont`
and sets `fHeight.ascent` to the uninitialized sentinel.

Source: `src/kanso/kits/interface/Font.cpp:1542`
