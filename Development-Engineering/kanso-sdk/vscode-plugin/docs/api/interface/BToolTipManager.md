# BToolTipManager

- Header: `<ToolTipManager.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The process-wide owner of one tool-tip window. `Manager()` creates it on first use with `pthread_once` and nothing in this class deletes it. The constructor is private. It stores a show delay of 750000 and a hide delay of 50000. The source comments describe the show clamp as 10 ms to 3 s and the hide clamp as 0 to 0.5 s. The numbers stored are microseconds in that comment's arithmetic: 10000, 3000000, and 500000.

`ShowTip()` and `HideTip()` do not lock `fLock`. `Lock()` and `Unlock()` are the way a caller takes that lock. The tool-tip window locks the manager while it adds its view.

## Methods

### Manager

```cpp
static BToolTipManager* Manager();
```

Returns `sDefaultInstance`. When that pointer is `NULL`, it runs `pthread_once` to allocate one `BToolTipManager` and store it. Later calls return the same pointer. This method does not delete the instance.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:377`

### ShowTip

```cpp
void ShowTip(BToolTip* tip, BPoint where, void* owner);
```

Sends `kMsgCurrentToolTip` (`'curr'`) to the messenger for the current tip window and waits for a reply. On `B_OK` it reads the `"current"` and `"owner"` pointers from the reply and, when `current` is not `NULL`, calls `ReleaseReference()` on it. The window's handler puts an extra reference on that pointer only when its reply send succeeds. If the send is not `B_OK`, both pointers stay `NULL`.

When `current == tip` or `currentOwner == owner`, it sends `kMsgShowToolTip` (`'show'`) with `"where"` set to `where` and returns. That message moves the existing window and marks the tip visible. It does not replace the tip object. A `NULL` `owner` matches the `NULL` owner of a missing window, so `ShowTip(tip, where, NULL)` with no window takes this path and does not create one. See `docs/findings/BToolTipManager-null-owner.md`.

Otherwise it sends `kMsgHideToolTip` (`'hide'`). If `tip` is not `NULL`, it creates a `BPrivate::ToolTipWindow` for that tip, point, and owner, calls `Show()`, and points the messenger at the new window. The old window, if any, was told to hide. `HideTip()` on the view posts `kMsgCloseToolTip` after the hide delay, and the window quits only if the tip is still marked hidden when that message arrives.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:390`

### HideTip

```cpp
void HideTip();
```

Sends `kMsgHideToolTip` to the current tip window and ignores the send result. The view marks the tip hidden and posts `kMsgCloseToolTip` once, after `HideDelay()` microseconds. The window quits on that message only when the tip is still hidden. An invalid messenger sends nothing.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:423`

### SetShowDelay

```cpp
void SetShowDelay(bigtime_t time);
```

Stores `time`, after raising a value below 10000 to 10000 and lowering a value above 3000000 to 3000000. The comment above the tests calls that range 10 ms to 3 s.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:430`

### ShowDelay

```cpp
bigtime_t ShowDelay() const;
```

Returns the stored show delay. A new manager returns 750000 until `SetShowDelay()` runs.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:443`

### SetHideDelay

```cpp
void SetHideDelay(bigtime_t time);
```

Stores `time`, after raising a negative value to 0 and lowering a value above 500000 to 500000. The comment above the tests calls that range 0 to 0.5 s. `HideTip()` on the view uses this delay before the close message.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:450`

### HideDelay

```cpp
bigtime_t HideDelay() const;
```

Returns the stored hide delay. A new manager returns 50000 until `SetHideDelay()` runs.

Source: `src/kanso/kits/interface/ToolTipManager.cpp:462`

### Lock

```cpp
bool Lock();
```

Returns `fLock.Lock()`. The locker is named `"tool tip manager"`. `ShowTip()` and `HideTip()` do not call this.

Source: `src/kanso/libs/include/kanso/interface/ToolTipManager.h:30`

### Unlock

```cpp
void Unlock();
```

Calls `fLock.Unlock()` on the same locker `Lock()` acquires.

Source: `src/kanso/libs/include/kanso/interface/ToolTipManager.h:31`
