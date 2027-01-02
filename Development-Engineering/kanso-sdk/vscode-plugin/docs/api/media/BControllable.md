# BControllable

- Header: `<Controllable.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A media node that owns a `BParameterWeb`. The protected constructor adds the kind `B_CONTROLLABLE` and creates a semaphore used as a benaphore for the web. `GetParameterValue` and `SetParameterValue` are pure virtual. The node answers parameter reads, writes, web snapshots, and control-panel launches on its control port.

## Methods

### Web

```cpp
BParameterWeb* Web();
```

Returns the current web pointer. It does not lock. The pointer is `NULL` until `SetParameterWeb`. The controllable deletes that object when a different web is installed and when the controllable is destroyed.

Source: `src/kanso/kits/media/Controllable.cpp:120`

### LockParameterWeb

```cpp
bool LockParameterWeb();
```

Benaphore on a semaphore created with count 0. The first locker increments a counter and returns true without acquiring the semaphore. A later locker acquires the semaphore and retries while the acquire returns `B_INTERRUPTED`. The return is false when the semaphore id is not positive, or when the acquire fails for another reason. A failed acquire still leaves the counter incremented. `UnlockParameterWeb` does not check that this thread holds the lock.

Source: `src/kanso/kits/media/Controllable.cpp:128`

### UnlockParameterWeb

```cpp
void UnlockParameterWeb();
```

Decrements the benaphore counter. When the previous count was greater than 1, one waiter is released. A sole owner does not touch the semaphore. A non-positive semaphore id returns immediately. Calling this without a matching lock drives the counter negative, and the next lock then succeeds without waiting.

Source: `src/kanso/kits/media/Controllable.cpp:148`

### Constructor

```cpp
BControllable();
```

Protected. The virtual `BMediaNode` base receives the name `"this one is never called"` when this constructor initializes it. The web starts as `NULL`. The kind `B_CONTROLLABLE` is added. The lock semaphore is `create_sem(0, "BControllable lock")`.

Source: `src/kanso/kits/media/Controllable.cpp:162`

### SetParameterWeb

```cpp
status_t SetParameterWeb(BParameterWeb* web);
```

Locks, stores `web`, and if it is not `NULL` copies `Node()` into the web. The lock result is ignored, so a failed lock still swaps the pointer. When the previous pointer differs and the new one is not `NULL`, a `B_MEDIA_WEB_CHANGED` message is sent to the media server. The previous object is then deleted. Passing the pointer that is already installed deletes that object and leaves `Web()` pointing at it. Returns `B_OK`. The controllable owns `web` after this call.

Source: `src/kanso/kits/media/Controllable.cpp:175`

### HandleMessage

```cpp
virtual status_t HandleMessage(int32 message, const void* data, size_t size);
```

`CONTROLLABLE_GET_PARAMETER_DATA` calls `GetParameterValue` and replies with the status, the byte count, and the last-change time. A value larger than the inline reply buffer is delivered through an area id in the request. `CONTROLLABLE_SET_PARAMETER_DATA` calls `SetParameterValue`. A `when` of -1 is replaced with `TimeSource()->Now()` before that call. The set reply is `B_OK` after the hook returns. `CONTROLLABLE_GET_PARAMETER_WEB` locks, stamps `fNode` with `Node()`, and flattens the web into the request's area. A web bigger than `max_size` replies with size -1 and status `B_OK`. No web replies with size 0. A failed lock replies `B_ERROR`. `CONTROLLABLE_START_CONTROL_PANEL` calls `StartControlPanel` and replies with that status and the messenger's team. Other codes return `B_ERROR`.

Source: `src/kanso/kits/media/Controllable.cpp:198`

### BroadcastChangedParameter

```cpp
status_t BroadcastChangedParameter(int32 id);
```

Sends `B_MEDIA_PARAMETER_CHANGED` for this node and `id` to the media server. The return is the messenger status from that send, with a 15 second timeout. The server application does not handle this message. `B_OK` means the server looper accepted it.

Source: `src/kanso/kits/media/Controllable.cpp:333`

### BroadcastNewParameterValue

```cpp
status_t BroadcastNewParameterValue(bigtime_t performanceTime, int32 parameterID, void* newValue, size_t valueSize);
```

Sends `B_MEDIA_NEW_PARAMETER_VALUE` with the time, id, and `valueSize` bytes from `newValue`. The return is the same kind of messenger status as `BroadcastChangedParameter`. `newValue` is not checked for `NULL`.

Source: `src/kanso/kits/media/Controllable.cpp:341`

### GetParameterValue

```cpp
virtual status_t GetParameterValue(int32 id, bigtime_t* lastChange, void* value, size_t* ioSize);
```

Pure virtual. The get-parameter message calls it with the requested id, a place for the last change time, the transfer buffer, and the in-out size. The base class has no body.

Source: `src/kanso/libs/include/kanso/media/Controllable.h:64`

### SetParameterValue

```cpp
virtual void SetParameterValue(int32 id, bigtime_t when, const void* value, size_t size);
```

Pure virtual. The set-parameter message calls it after turning a `when` of -1 into the time source's `Now()`. The base class has no body.

Source: `src/kanso/libs/include/kanso/media/Controllable.h:68`

### StartControlPanel

```cpp
virtual status_t StartControlPanel(BMessenger* _messenger);
```

Asks `AddOn` for the image that created this node. No add-on returns `B_ERROR`. A missing image or path returns `B_BAD_VALUE`. Otherwise `BRoster::Launch` is called with one argument. The argument array is passed as `&arg` where `arg` is the stack buffer holding `"node=<id>"`, so the launcher reads the bytes of that string as a pointer. See the finding. On a `B_OK` launch, a non-`NULL` `_messenger` is set to a messenger for that team with a `NULL` signature. A failed launch returns `B_BAD_VALUE`.

Source: `src/kanso/kits/media/Controllable.cpp:351`

### ApplyParameterData

```cpp
status_t ApplyParameterData(const void* value, size_t size);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. `value` and `size` are not read.

Source: `src/kanso/kits/media/Controllable.cpp:395`

### MakeParameterData

```cpp
status_t MakeParameterData(const int32* controls, int32 count, void* buffer, size_t* ioSize);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. The pointers and the count are not read.

Source: `src/kanso/kits/media/Controllable.cpp:404`
