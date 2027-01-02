# BTimedEventQueue

- Header: `<TimedEventQueue.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A list of `media_timed_event` sorted by `event_time`. Equal times stay in insertion order: a new event is placed after events that are already at that time or earlier. The queue locks with a recursive `BLocker` around every public call. Eight event slots are inline. Further slots come from page-sized chunks, and those chunks are released only when the queue is destroyed.

`BMediaEventLooper` owns two of these. The pointers from `FirstEvent`, `LastEvent`, and `FindFirstMatch` address events still inside the queue. They are not valid after that event is removed.

## Methods

### Constructor

```cpp
BTimedEventQueue();
```

Allocates the private list, lock, and eight free entries. The cleanup hook starts as `NULL`. The destructor flushes every event with cleanup, then deletes that private list.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:205`

### SetCleanupHook

```cpp
void SetCleanupHook(cleanup_hook hook, void* context);
```

Replaces the hook and context under the lock. The hook is used when an event is discarded with cleanup `B_USER_CLEANUP` or greater. A `NULL` hook skips that call. `BMediaEventLooper` installs a hook that forwards to `CleanUpEvent`.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:361`

### AddEvent

```cpp
status_t AddEvent(const media_timed_event& event);
```

Rejects `event.type` less than `B_START` with `B_BAD_VALUE`. `B_NO_EVENT` and `B_ANY_EVENT` are below that. The event is copied into a free slot and inserted by time. A failed allocation returns `B_NO_MEMORY`. The copy is the struct itself, including `pointer` and `user_data`.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:222`

### RemoveEvent

```cpp
status_t RemoveEvent(const media_timed_event* event);
```

Finds an event that compares equal by `memcmp` of the whole struct and unlinks it. No cleanup runs, so a `B_RECYCLE_BUFFER` event does not recycle. Returns `B_OK`, or `B_ERROR` when nothing matches. `event` is dereferenced with no `NULL` check.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:241`

### RemoveFirstEvent

```cpp
status_t RemoveFirstEvent(media_timed_event* _event = …);
```

Unlinks the earliest event. An empty queue returns `B_ERROR`. When `_event` is non-`NULL` the event is copied there and no cleanup runs. The default `NULL` discards the event through the cleanup rules: `B_RECYCLE_BUFFER` on a `B_HANDLE_BUFFER` calls `BBuffer::Recycle`, `B_EXPIRE_TIMER` does nothing here, and `B_USER_CLEANUP` or greater calls the hook. The keyboard code `B_DELETE` (0x7f) is treated as `B_USER_CLEANUP` on this path. Returns `B_OK`.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:265`

### HasEvents

```cpp
bool HasEvents() const;
```

True when the event count is not 0.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:372`

### EventCount

```cpp
int32 EventCount() const;
```

Returns the number of events currently linked.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:382`

### FirstEvent

```cpp
const media_timed_event* FirstEvent() const;
```

Returns the earliest event, or `NULL` when the queue is empty. The pointer is into the queue.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:392`

### FirstEventTime

```cpp
bigtime_t FirstEventTime() const;
```

Returns the earliest `event_time`, or `B_INFINITE_TIMEOUT` when the queue is empty.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:405`

### LastEvent

```cpp
const media_timed_event* LastEvent() const;
```

Returns the latest event, or `NULL` when the queue is empty. The pointer is into the queue.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:418`

### LastEventTime

```cpp
bigtime_t LastEventTime() const;
```

Returns the latest `event_time`, or `B_INFINITE_TIMEOUT` when the queue is empty.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:431`

### FindFirstMatch

```cpp
const media_timed_event* FindFirstMatch(bigtime_t eventTime, time_direction direction, bool inclusive = …, int32 eventType = …);
```

Walks from earliest to latest. `B_BEFORE_TIME` stops once an event is past `eventTime`. `B_AT_TIME` returns only an equal time. `B_AFTER_TIME` skips earlier times. `B_ALWAYS` ignores the time. `inclusive` defaults to true and decides whether an equal time counts for before and after. `eventType` defaults to `B_ANY_EVENT`. Any other type must match `event.type`. Returns the first match, or `NULL`. The pointer is into the queue.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:444`

### DoForEach

```cpp
status_t DoForEach(for_each_hook hook, void* context, bigtime_t eventTime = …, time_direction direction = …, bool inclusive = …, int32 eventType = …);
```

Calls `hook` for each match, with the lock held. The same thread can lock the queue again. Another thread blocks until this returns. The defaults are time 0, `B_ALWAYS`, inclusive, and `B_ANY_EVENT`, so a default call visits every event. `B_DONE` stops the walk. `B_REMOVE_EVENT` unlinks that event and runs cleanup. `B_RESORT_QUEUE` rebuilds the order after the walk, using whatever `event_time` values the hook wrote. Always returns `B_OK`.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:466`

### FlushEvents

```cpp
status_t FlushEvents(bigtime_t eventTime, time_direction direction, bool inclusive = …, int32 eventType = …);
```

Removes every match and runs cleanup. The direction rules are the same as `FindFirstMatch`. `inclusive` defaults to true and `eventType` defaults to `B_ANY_EVENT`. Always returns `B_OK`. The destructor flushes with time 0 and `B_ALWAYS`.

Source: `src/kanso/kits/media/TimedEventQueue.cpp:517`
