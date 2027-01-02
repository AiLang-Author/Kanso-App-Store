# BWindowStack

- Header: `<WindowStack.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Puts windows together in one frame with a tab for each, and looks at such a
stack. A stack is made around one window. Every call except the constructor is a
message to `app_server` over that window's own link.

## Methods

### Constructor

```cpp
BWindowStack(BWindow* window);
```

Works on the stack that `window` is in. It keeps the window's link to
`app_server` and not the window, so do not use the object after the window is
gone. `window` is not checked for `NULL`.

Source: `src/kanso/kits/interface/WindowStack.cpp:27`

### AddWindow

```cpp
status_t AddWindow(const BWindow* window);
status_t AddWindow(const BMessenger& window);
```

Adds a window after the last one of the stack. It is `AddWindowAt()` with
position -1, and returns what that returns.

Source: `src/kanso/kits/interface/WindowStack.cpp:40`, `src/kanso/kits/interface/WindowStack.cpp:48`

### AddWindowAt

```cpp
status_t AddWindowAt(const BWindow* window, int32 position);
status_t AddWindowAt(const BMessenger& window, int32 position);
```

Adds a window to the stack, after the window that is at `position`. A negative
position is the last one.

Returns `B_ERROR` when `app_server` cannot be reached. `B_OK` does not mean that
the window was added: `app_server` answers `B_BAD_VALUE` for a position or window
that does not exist and `B_MISMATCHED_VALUES` for a window that is in the stack
already, and this method does not pass those answers on. Ask with `HasWindow()`.

Source: `src/kanso/kits/interface/WindowStack.cpp:55`, `src/kanso/kits/interface/WindowStack.cpp:63`

### RemoveWindow

```cpp
status_t RemoveWindow(const BWindow* window);
status_t RemoveWindow(const BMessenger& window);
```

Takes a window out of the stack. It sends the request and does not wait for an
answer: `B_OK` means that it was sent, not that the window was in the stack.
Returns `B_ERROR` when it could not be sent.

Source: `src/kanso/kits/interface/WindowStack.cpp:79`, `src/kanso/kits/interface/WindowStack.cpp:87`

### RemoveWindowAt

```cpp
status_t RemoveWindowAt(int32 position, BMessenger* window = NULL);
```

Takes the window at `position` out of the stack and waits for the answer. When
`window` is not `NULL` it is set to the window that was removed.

With `window`, returns `B_OK` or an error code. Without it, a position that does
not exist still returns `B_OK`: the answer of `app_server` is not looked at.

Source: `src/kanso/kits/interface/WindowStack.cpp:100`

### CountWindows

```cpp
int32 CountWindows();
```

Returns the number of windows in the stack, or -1 on an error.

Source: `src/kanso/kits/interface/WindowStack.cpp:117`

### WindowAt

```cpp
status_t WindowAt(int32 position, BMessenger& messenger);
```

Sets `messenger` to the window at `position`. Returns `B_OK`, or an error code,
and then `messenger` is not changed.

Source: `src/kanso/kits/interface/WindowStack.cpp:135`

### HasWindow

```cpp
bool HasWindow(const BWindow* window);
bool HasWindow(const BMessenger& window);
```

Returns true when the window is in the stack. It returns false on an error too.

Source: `src/kanso/kits/interface/WindowStack.cpp:150`, `src/kanso/kits/interface/WindowStack.cpp:158`
