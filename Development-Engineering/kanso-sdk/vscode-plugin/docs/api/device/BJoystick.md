# BJoystick

- Header: `<Joystick.h>`
- Kit: device
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BJoystick` leaves
out. The object reads Linux evdev nodes that `kanso::IsController`
accepts. It does not open the keyboard or the mouse.

## Methods

### Constructor

```cpp
BJoystick();
```

Sets `timestamp` to 0, `horizontal` and `vertical` to 2048, `button1`
and `button2` to false, `fFd` to `-1`, and `fState` to `NULL`. Button
bits and the reserved words are cleared. `sizeof(BJoystick)` is
asserted to be 120.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:80`

### Close

```cpp
void Close();
```

Closes `fFd` when it is open, then sets it to `-1`. Deletes `fState`.
Clears the button mask and the button count, sets `horizontal` and
`vertical` back to 2048, and clears `button1` and `button2`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:163`

### Update

```cpp
status_t Update();
```

Returns `B_ERROR` when `fFd` is negative. Otherwise it reads
`input_event`s until `EAGAIN`. `EINTR` retries. A short read returns
`B_ERROR` and does not call `_Publish()`. Each event stores `timestamp`
from the event time in microseconds. `EV_SYN` / `SYN_DROPPED` calls
`_Refresh()`. `EV_KEY` sets or clears the matching button bit. Hat
absolute events store X or Y on that hat. Other `EV_ABS` events store
the value on the matching axis. The loop then calls `_Publish()`, which
scales the first two axis slots into `horizontal` and `vertical` over
0..4096 and sets `button1` and `button2` from the low two button bits.
Equal axis limits scale to the middle of the range.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:180`

### GetDeviceName

```cpp
status_t GetDeviceName(int32 index, char* name, size_t bufSize = …);
```

A `NULL` `name` or a `bufSize` of 0 returns `B_BAD_VALUE`. An `index`
outside `0 .. CountDevices() - 1` returns `B_BAD_INDEX`. Otherwise it
writes `joystick` plus `index + 1` and returns `B_OK`. It does not read
the evdev name.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:275`

### RescanDevices

```cpp
status_t RescanDevices();
```

Returns `B_OK`. It does not cache a device list. `CountDevices` and
`Open` look at sysfs on each call.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:287`

### CountSticks

```cpp
int32 CountSticks();
```

Returns `1` when `fState` is set, and `0` when it is not.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:295`

### CountAxes

```cpp
int32 CountAxes();
```

Returns `fState->axisCount` when `fState` is set, and `0` when it is
not. Hats are not included in that count.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:302`

### GetAxisValues

```cpp
status_t GetAxisValues(int16* outValues, int32 forStick = …);
```

A missing `fState` returns `B_NO_INIT`. A `NULL` `outValues` or a
`forStick` other than `0` returns `B_BAD_VALUE`. Otherwise each axis is
scaled from its minimum and maximum onto 0..65535 and then shifted by
`-32768` into `outValues[i]`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:309`

### CountHats

```cpp
int32 CountHats();
```

Returns `fState->hatCount` when `fState` is set, and `0` when it is
not.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:325`

### GetHatValues

```cpp
status_t GetHatValues(uint8* outHats, int32 forStick = …);
```

A missing `fState` returns `B_NO_INIT`. A `NULL` `outHats` or a
`forStick` other than `0` returns `B_BAD_VALUE`. Otherwise each hat is
`HatDirection` of its X and Y: 0 is centered, 1 is up, then clockwise
through 8.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:332`

### CountButtons

```cpp
int32 CountButtons();
```

Returns `fButtonCount`. `Close()` sets that count to 0.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:345`

### ButtonValues

```cpp
uint32 ButtonValues(int32 forStick = …);
```

Returns `fButtons`. `forStick` is not read. The mask is 0 after
`Close()` and before a successful `Open()`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:352`

### GetControllerName

```cpp
status_t GetControllerName(char* name, size_t bufSize);
status_t GetControllerName(BString* outName);
```

The `char*` form returns `B_NO_INIT` without `fState`, and
`B_BAD_VALUE` for a `NULL` name or a `bufSize` of 0. Otherwise it
copies `fState->name`. The `BString` form returns `B_BAD_VALUE` when
`outName` is `NULL`. Otherwise it calls the `char*` form into a
128-byte buffer and, on `B_OK`, `SetTo`s `outName`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:359`, `src/kanso/libs/include/kanso/device/Joystick.h:88`

### GetControllerID

```cpp
status_t GetControllerID(uint16* outBus, uint16* outVendor, uint16* outProduct, uint16* outVersion);
```

A missing `fState` returns `B_NO_INIT`. Any `NULL` out pointer returns
`B_BAD_VALUE`. Otherwise it writes `bustype`, `vendor`, `product`, and
`version` from the evdev id read at `Open()`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:371`

### ButtonCode

```cpp
int32 ButtonCode(int32 index);
```

Returns `fButtonCode[index]` when `index` is inside `fButtonCount`, and
`-1` otherwise. Those codes are the evdev key codes collected at
`Open()`.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:388`

### AxisCode

```cpp
int32 AxisCode(int32 index);
```

Returns `fState->axisCode[index]` when `fState` is set and `index` is
inside `axisCount`, and `-1` otherwise.

Source: `src/kanso/libs/libkanso/device/Joystick.cpp:395`
