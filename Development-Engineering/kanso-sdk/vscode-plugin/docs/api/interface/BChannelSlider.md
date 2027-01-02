# BChannelSlider

- Header: `<ChannelSlider.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BChannelSlider` leaves
out.

## Methods

### UpdateToolTip

```cpp
virtual void UpdateToolTip(int32 currentValue);
```

Formats `currentValue` with `B_PRId32` into a `BString` and passes that
string to `SetToolTip()`. It does not read the slider's channel values.

Source: `src/kanso/kits/interface/ChannelSlider.cpp:707`
