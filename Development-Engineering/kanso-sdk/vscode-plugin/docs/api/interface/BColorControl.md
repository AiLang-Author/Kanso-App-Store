# BColorControl

- Header: `<ColorControl.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BColorControl`
leaves out. Keyboard and mouse edits call `SetValue` and `Invoke`.
The screen-changed path rebuilds the control when the color mode
crosses `B_CMAP8`.

## Methods

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* data);
```

Returns `NULL` unless `validate_instantiation(data, "BColorControl")`
succeeds. Otherwise it returns `new BColorControl(data)`.

Source: `src/kanso/kits/interface/ColorControl.cpp:241`

### Archive

```cpp
virtual status_t Archive(BMessage* data, bool deep = …) const;
```

Calls `BControl::Archive`. On `B_OK` it adds `"_layout"` from
`Layout()`, `"_csize"` from `fCellSize`, and `"_use_off"` true when
`fOffscreenBitmap` is not `NULL`. A failed add stops the rest.

Source: `src/kanso/kits/interface/ColorControl.cpp:251`

### MessageReceived

```cpp
virtual void MessageReceived(BMessage* message);
```

A dropped message on an enabled control looks up the first
`B_RGB_COLOR_TYPE`. On success it `SetValue`s that color and
`Invoke`s the message. `size` from `FindData` is not compared to the
color. `kMsgColorEntered` reads the three text fields with `strtol`
base 10, keeps `min_c` of that and 255, and does not force a floor of
0, then `SetValue` and `Invoke`. `B_SCREEN_CHANGED` returns when the
current palette mode already matches whether `"mode"` is `B_CMAP8`.
Crossing that boundary allocates a `BMessage`, stores `"_val"`, and
calls `_InitData((color_control_layout)fColumns, fCellSize, ...)`.
Those layout enumerators are the column counts 4, 8, 16, 32, and 64.
The new message is not checked. Every other `what` goes to
`BControl::MessageReceived`, including after a drop whose `what` is
not one of those two.

Source: `src/kanso/kits/interface/ColorControl.cpp:368`

### MouseDown

```cpp
virtual void MouseDown(BPoint where);
```

Returns immediately when the control is disabled or `where` is outside
`fPaletteFrame`. In palette mode, a cell index in 0..255 selects that
entry of `system_colors()->color_list`. Otherwise a hit on ramp 0 sets
red, green, and blue to the same shade, and ramps 1..3 set one
channel. The shade is the x position in ramp 0's frame, clamped to
0..255. `SetValue` and `Invoke` run even when the point hits none of
the ramps. Tracking is then turned on, with pointer events, no history,
and the window focus locked.

Source: `src/kanso/kits/interface/ColorControl.cpp:877`

### KeyDown

```cpp
virtual void KeyDown(const char* bytes, int32 numBytes);
```

When the control is focused, not in palette mode, and `numBytes` is 1,
up and down move `fFocusedRamp` through 1, 2, and 3 and invalidate the
old and new selectors. Left and right change the focused channel by 1,
or by 5 when the current message is `B_KEY_DOWN` and `"be:key_repeat"`
is greater than 4. The channel stays inside 0..255. That path calls
`SetValue` and `Invoke`. The method then always calls
`BControl::KeyDown`.

Source: `src/kanso/kits/interface/ColorControl.cpp:760`

### MouseUp

```cpp
virtual void MouseUp(BPoint point);
```

Sets `fClickedRamp` to `-1` and `SetTracking(false)`. `point` is not
read. `BControl::MouseUp` is not called.

Source: `src/kanso/kits/interface/ColorControl.cpp:869`

### MouseMoved

```cpp
virtual void MouseMoved(BPoint point, uint32 code, const BMessage* dragMessage);
```

Returns when the control is not tracking. In palette mode, a point
inside `fPaletteFrame` with a cell index in 0..255 updates the color
from `system_colors()`. Otherwise a `fClickedRamp` outside 0..3 returns
without `Invoke`. Ramp 0 writes all three channels. Ramps 1..3 write
one channel, using the same x shade as `MouseDown`. `SetValue` and
`Invoke` follow. `code` and `dragMessage` are not read.

Source: `src/kanso/kits/interface/ColorControl.cpp:925`

### Overrides

- `WindowActivated`: calls `BControl::WindowActivated()`.
- `GetSupportedSuites`: returns `BControl::GetSupportedSuites()`.
- `AllAttached`: calls `BControl::AllAttached()`.
- `AllDetached`: calls `BControl::AllDetached()`.
- `SetIcon`: returns `BControl::SetIcon(icon, flags)`.

Source: `src/kanso/kits/interface/ColorControl.cpp:753`, `src/kanso/kits/interface/ColorControl.cpp:1031`, `src/kanso/kits/interface/ColorControl.cpp:1046`, `src/kanso/kits/interface/ColorControl.cpp:1053`, `src/kanso/kits/interface/ColorControl.cpp:1060`
