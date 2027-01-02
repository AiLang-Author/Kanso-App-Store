# BGameSound

- Header: `<GameSound.h>`
- Kit: game
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BGameSound` leaves
out. The pool and count calls do not change the mixer. `Perform` uses
`int32`, not `perform_code`.

## Methods

### SetMemoryPoolSize

```cpp
static status_t SetMemoryPoolSize(size_t poolSize);
```

Returns `B_ERROR`. `poolSize` is not read and nothing is stored.

Source: `src/kanso/kits/game/GameSound.cpp:189`

### LockMemoryPool

```cpp
static status_t LockMemoryPool(bool lockInCore);
```

Returns `B_ERROR`. `lockInCore` is not read and nothing is locked.

Source: `src/kanso/kits/game/GameSound.cpp:196`

### SetMaxSoundCount

```cpp
static int32 SetMaxSoundCount(int32 maxCount);
```

Returns `maxCount`. It does not store the count and does not talk to
the device.

Source: `src/kanso/kits/game/GameSound.cpp:203`

### Perform

```cpp
virtual status_t Perform(int32 selector, void* data);
```

Returns `B_ERROR`. `selector` and `data` are not read.

Source: `src/kanso/kits/game/GameSound.cpp:154`

### SetInitError

```cpp
status_t SetInitError(status_t initError);
```

Stores `initError` in `fInitError` and returns `B_OK`. The value is not
checked.

Source: `src/kanso/kits/game/GameSound.cpp:210`

### Init

```cpp
status_t Init(gs_id handle);
```

If `fSound` is less than `0`, assigns `handle` to `fSound`. Always
returns `B_OK`. It does not send the handle to the device.

Source: `src/kanso/kits/game/GameSound.cpp:218`
