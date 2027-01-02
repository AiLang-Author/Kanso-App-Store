# BTimeCode

- Header: `<TimeCode.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Stores hours, minutes, seconds, frames, and a `timecode_info`. Conversion
lives in `TimeCode.cpp`. `get_timecode_description()` always returns
`B_OK`. An unknown type, including `B_TIMECODE_DEFAULT`, is drop-frame
NTSC: `fps_div` 30, drop 2 frames every minute except every 10th minute.
Named types are 100, 75 (CD), 30 (MIDI), 30 drop-2 (NTSC), 30 drop-4
(Brazil), 25 (PAL), 24 (film), and 18 (Super 8).

The string format stored for every type is `"%.2ih:%.2im:%.2is.%.2i"`.
That is a dot before the frame field. `%.2i` is a minimum width, so a
large hour count writes more than two digits.

## Methods

### Constructor

```cpp
BTimeCode();
BTimeCode(bigtime_t microSeconds, timecode_type type = B_TIMECODE_DEFAULT);
BTimeCode(const BTimeCode& other);
BTimeCode(int hours, int minutes, int seconds, int frames, timecode_type type = B_TIMECODE_DEFAULT);
```

The default constructor does not write `fHours`, `fMinutes`, `fSeconds`,
`fFrames`, or `fInfo`. Getters on that object return those uninitialized
fields, and `GetString()` prints `fInfo.format` before it has been set.

The microseconds constructor calls `SetType(type)` and, because that
returns `B_OK`, calls `SetMicroseconds(microSeconds)`. The copy
constructor calls `SetType()` with the other object's type and then
`SetData()` with its four fields. The hours constructor calls `SetType()`
and then `SetData()` with the four integers. None of them range-check
the fields.

Source: `src/kanso/kits/media/TimeCode.cpp:250`, `src/kanso/kits/media/TimeCode.cpp:256`, `src/kanso/kits/media/TimeCode.cpp:266`, `src/kanso/kits/media/TimeCode.cpp:275`

### Destructor

```cpp
~BTimeCode();
```

Does nothing. The body is empty. The object holds no allocation.

Source: `src/kanso/kits/media/TimeCode.cpp:288`

### SetData

```cpp
void SetData(int hours, int minutes, int seconds, int frames);
```

Stores the four integers. It does not clamp them to a clock range and
does not change the type.

Source: `src/kanso/kits/media/TimeCode.cpp:295`

### SetType

```cpp
status_t SetType(timecode_type type);
```

Fills `fInfo` through `get_timecode_description()` and returns that
status, which is always `B_OK`. The description sets `type`, the name,
`fps_div`, and the drop-frame fields. Drop-2 and the default path use
29.97 when converting microseconds, and drop-4 uses 29.95. The other
types convert with `fps_div` as an integer rate. Frame drop uses
`fps_div` 30 plus the drop counts above, not the fractional rate.

Source: `src/kanso/kits/media/TimeCode.cpp:309`

### SetMicroseconds

```cpp
void SetMicroseconds(bigtime_t microSeconds);
```

Calls `us_to_timecode()` into the four fields using `fInfo`. The status
is ignored. Drop-2 and the default type turn microseconds into a frame
count at 29.97, drop-4 uses 29.95, and every other type uses `fps_div`.
Those frames are then split into hours, minutes, seconds, and frames,
with drop-frame minutes adjusted when `every_nth` is greater than 0.

Source: `src/kanso/kits/media/TimeCode.cpp:318`

### SetLinearFrames

```cpp
void SetLinearFrames(int32 linearFrames);
```

Calls `frames_to_timecode()` into the four fields using `fInfo`. The
status is ignored. That function returns `B_OK` after the split described
under `SetMicroseconds()`.

Source: `src/kanso/kits/media/TimeCode.cpp:327`

### Hours

```cpp
int Hours() const;
```

Returns `fHours`. A default-constructed object returns an uninitialized
value.

Source: `src/kanso/kits/media/TimeCode.cpp:410`

### Minutes

```cpp
int Minutes() const;
```

Returns `fMinutes`. A default-constructed object returns an uninitialized
value.

Source: `src/kanso/kits/media/TimeCode.cpp:419`

### Seconds

```cpp
int Seconds() const;
```

Returns `fSeconds`. A default-constructed object returns an uninitialized
value.

Source: `src/kanso/kits/media/TimeCode.cpp:428`

### Frames

```cpp
int Frames() const;
```

Returns `fFrames`. A default-constructed object returns an uninitialized
value.

Source: `src/kanso/kits/media/TimeCode.cpp:437`

### Type

```cpp
timecode_type Type() const;
```

Returns `fInfo.type`. A default-constructed object returns an
uninitialized type.

Source: `src/kanso/kits/media/TimeCode.cpp:446`

### GetData

```cpp
void GetData(int* _hours, int* _minutes, int* _seconds, int* _frames, timecode_type* _type = NULL) const;
```

Writes all five pointers. It does not check any of them for `NULL`. The
default for `_type` is `NULL`, so a call that omits it writes through
`NULL`. The other four pointers are required by the signature and are
also unchecked.

Source: `src/kanso/kits/media/TimeCode.cpp:455`

### Microseconds

```cpp
bigtime_t Microseconds() const;
```

Calls `timecode_to_us()` with the four fields and `fInfo`. On `B_OK`
returns the converted microseconds. On any other status returns 0.
`timecode_to_frames()`, which that function uses first, returns `B_OK`
for every path in this file, so the 0 return is not taken for a `fInfo`
that `SetType()` filled. Drop-2 and the default type scale linear frames
by `1000000 / 29.97`, drop-4 uses 29.95, and the other types use
`1000000 / fps_div`.

Source: `src/kanso/kits/media/TimeCode.cpp:471`

### LinearFrames

```cpp
int32 LinearFrames() const;
```

Calls `timecode_to_frames()` with the four fields and `fInfo`. On `B_OK`
returns the linear frame count. On any other status returns 0. That
helper returns `B_OK` for every path in this file. Drop-frame types
subtract `drop_frames` for each `every_nth` minute except each
`except_nth` minute. A default-constructed object's `fInfo` is
uninitialized, so `fps_div` may be 0 and the division in that helper is
then a division by zero.

Source: `src/kanso/kits/media/TimeCode.cpp:486`

### GetString

```cpp
void GetString(char* string) const;
```

Calls `sprintf(string, fInfo.format, fHours, fMinutes, fSeconds, fFrames)`.
`string` is not checked for `NULL`, and there is no length limit. The
header comment says the buffer should be at least 24 bytes. The format
string is a minimum width, so a value outside 0..99 writes more than two
digits and can pass 24 bytes. A default-constructed object prints
`fInfo.format` before `SetType()` has written it.

Source: `src/kanso/kits/media/TimeCode.cpp:501`
