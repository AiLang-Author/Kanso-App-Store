# BStringView

- Header: `<StringView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BStringView` leaves
out.

## Methods

### SetTruncation

```cpp
void SetTruncation(uint32 truncationMode);
```

If `truncationMode` differs from `fTruncation`, stores it and calls
`Invalidate()`. The same value does nothing. The mode is not checked
against the truncation constants. Constructors and a missing
`_truncation` archive field start at `B_NO_TRUNCATION`. `Draw()` calls
`TruncateString()` with the stored mode when it is not
`B_NO_TRUNCATION` and the line is wider than the view.

Source: `src/kanso/kits/interface/StringView.cpp:433`

### Truncation

```cpp
uint32 Truncation() const;
```

Returns the truncation mode last stored by `SetTruncation`.

Source: `src/kanso/kits/interface/StringView.cpp:443`
