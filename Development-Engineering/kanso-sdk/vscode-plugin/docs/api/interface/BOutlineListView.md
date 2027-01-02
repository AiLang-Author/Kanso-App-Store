# BOutlineListView

- Header: `<OutlineListView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BOutlineListView`
leaves out. `GetPreferredSize` adds latch and outline space that the
item width does not include.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code code, void* data);
```

`PERFORM_CODE_MIN_SIZE` through `PERFORM_CODE_DO_LAYOUT` (1000–1008)
call the `BOutlineListView::` method and return `B_OK`. This class
defines none of those except through inheritance, so the inherited
method runs and a subclass override is skipped. Preferred size here is
`PreferredSize()`, not `GetPreferredSize()`. `data` is not checked for
`NULL`. Every other code returns `BListView::Perform(code, data)`.

Source: `src/kanso/kits/interface/OutlineListView.cpp:531`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

When `CountItems()` is 0, calls `BView::GetPreferredSize()`. Otherwise
the width is the largest `ItemAt(i)->Width()` plus `be_plain_font->Size()`
plus `(OutlineLevel() + 1) * DefaultItemSpacing()`. The height is
`ItemAt(count - 1)->Bottom()`. Either pointer is written only when it
is not `NULL`. `ItemAt` is not checked for `NULL`.

Source: `src/kanso/kits/interface/OutlineListView.cpp:594`

### Overrides

- `ResolveSpecifier`: returns `BListView::ResolveSpecifier()`.
- `GetSupportedSuites`: returns `BListView::GetSupportedSuites()`.
- `ResizeToPreferred`: calls `BListView::ResizeToPreferred()`.
- `MakeFocus`: calls `BListView::MakeFocus()`.

Source: `src/kanso/kits/interface/OutlineListView.cpp:515`, `src/kanso/kits/interface/OutlineListView.cpp:524`, `src/kanso/kits/interface/OutlineListView.cpp:587`, `src/kanso/kits/interface/OutlineListView.cpp:620`
