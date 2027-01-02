# BTextControl

- Header: `<TextControl.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BTextControl`
leaves out.

## Methods

### TextLength

```cpp
int32 TextLength() const;
```

Returns `fText->TextLength()`. `fText` is the inner text view. This
does not check it for `NULL`. `_InitData()` sets `fText` to `NULL`
before `_InitText()` installs it.

Source: `src/kanso/kits/interface/TextControl.cpp:585`

### SetIcon

```cpp
virtual status_t SetIcon(const BBitmap* icon, uint32 flags = …);
```

Returns `BControl::SetIcon(icon, flags)`. `flags` is passed through.
Unlike `BCheckBox::SetIcon`, this does not add
`B_CREATE_DISABLED_ICON_BITMAPS`.

Source: `src/kanso/kits/interface/TextControl.cpp:930`
