# BSpaceLayoutItem

- Header: `<SpaceLayoutItem.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BSpaceLayoutItem`
leaves out.

## Methods

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = …) const;
```

Calls `BLayoutItem::Archive(into, deep)`. While that status stays
`B_OK`, adds `BSpaceLayoutItem:frame` (`fFrame`), then three
`BSpaceLayoutItem:sizes` values (`fMinSize`, `fMaxSize`,
`fPreferredSize`), then `BSpaceLayoutItem:alignment`, then
`BSpaceLayoutItem:visible`. Returns the last status. A failed add stops
the rest.

Source: `src/kanso/kits/interface/SpaceLayoutItem.cpp:203`
