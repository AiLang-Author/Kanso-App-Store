# BMediaEventLooper

- Header: `<MediaEventLooper.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A media node with a control thread. The thread waits on the node port and on two `BTimedEventQueue` objects: one ordered by performance time, one by real time. `NodeRegistered` starts that thread. A subclass implements `HandleEvent`. The destructor prints a line and calls `Quit` if the thread is still running.

## Methods

### Constructor

```cpp
BMediaEventLooper(uint32 apiVersion = …);
```

Protected. The virtual `BMediaNode` base receives the name `"called by BMediaEventLooper"` when this constructor initializes it. The run state starts at `B_UNREGISTERED`. Priority starts at `B_URGENT_PRIORITY` (110). Latency, buffer duration, and offline time start at 0. Both queues use this object as their cleanup hook. The default `apiVersion` is `B_BEOS_VERSION`. The value is stored and not read by these methods.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:55`

### NodeRegistered

```cpp
virtual void NodeRegistered();
```

Calls `Run()`. A derived `NodeRegistered` that does not call this one does not start the thread unless it calls `Run` itself.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:73`

### Start

```cpp
virtual void Start(bigtime_t performanceTime);
```

Queues a `B_START` event at `performanceTime`. The control thread later calls `HandleEvent` and then sets the run state to `B_STARTED`.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:85`

### Stop

```cpp
virtual void Stop(bigtime_t performanceTime, bool immediate);
```

Queues a `B_STOP` event. When `immediate` is true the event time is 0, so it sorts before events with a later time and after events already queued at a time less than or equal to 0. The thread then calls `HandleEvent` and sets the run state to `B_STOPPED`. This return does not wait for that.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:97`

### Seek

```cpp
virtual void Seek(bigtime_t mediaTime, bigtime_t performanceTime);
```

Queues a `B_SEEK` event at `performanceTime` with `bigdata` set to `mediaTime` and cleanup `B_NO_CLEANUP`. Dispatch does not change the run state for a seek.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:120`

### TimeWarp

```cpp
virtual void TimeWarp(bigtime_t atRealTime, bigtime_t toPerformanceTime);
```

Queues a `B_WARP` event on the real-time queue at `atRealTime`, with `bigdata` set to `toPerformanceTime`. It also calls `BMediaNode::TimeWarp`, whose body only traces.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:134`

### AddTimer

```cpp
virtual status_t AddTimer(bigtime_t atPerformanceTime, int32 cookie);
```

Queues a `B_TIMER` event at `atPerformanceTime` with cleanup `B_EXPIRE_TIMER` and `data` set to `cookie`. Returns the queue's add status. When the thread dispatches it, `BMediaNode::TimerExpired` writes `B_OK` to that port id.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:157`

### SetRunMode

```cpp
virtual void SetRunMode(run_mode mode);
```

Stores the mode on `BMediaNode`. `B_OFFLINE` drops the thread priority to `min(B_NORMAL_PRIORITY, requested)`. Any other mode restores the priority from `SetPriority`, or the constructor default. A live thread is rescheduled and the scheduling latency is measured again.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:171`

### HandleEvent

```cpp
virtual void HandleEvent(const media_timed_event* event, bigtime_t lateness, bool realTimeEvent = …);
```

Pure virtual. `DispatchEvent` calls it before updating the run state or expiring a timer. The default of `realTimeEvent` is false. The control thread passes true when the event came from the real-time queue.

Source: `src/kanso/libs/include/kanso/media/MediaEventLooper.h:54`

### CleanUpEvent

```cpp
virtual void CleanUpEvent(const media_timed_event* event);
```

Empty. Called for an event whose cleanup value is `B_USER_CLEANUP` (0x4000) or greater, both when the queue drops the event and after `DispatchEvent`. `B_RECYCLE_BUFFER` is not in that range. The dispatch path does not recycle a buffer.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:194`

### OfflineTime

```cpp
virtual bigtime_t OfflineTime();
```

Returns the value last stored by `SetOfflineTime`. The control loop does not read it.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:204`

### ControlLoop

```cpp
virtual void ControlLoop();
```

Runs on the control thread until the run state is `B_QUITTING` or `WaitForMessage` returns an error other than a timeout. The next performance event is waited as `TimeSource()->RealTimeFor(eventTime, eventLatency + schedulingLatency)`. A real-time event is waited as its time minus scheduling latency. The earlier of the two is used. `TimeSource()` is not checked for `NULL`.

A timeout or `B_WOULD_BLOCK` pops that event and dispatches it. Lateness is `system_time()` minus the deadline that was waited. A deadline already in the past uses `WaitForMessage(0)`, an absolute timeout at 0, which returns `B_TIMED_OUT` when the port is empty. No events means an infinite wait. `SetEventLatency` posts `GENERAL_PURPOSE_WAKEUP` so the loop recomputes the deadline. After the loop, the port is drained until a timeout, a closed port, or `B_WOULD_BLOCK`.

If the chosen queue's `RemoveFirstEvent` fails, the error is kept and the next iteration leaves the loop. The thread then marks itself `B_QUITTING` even though `Quit` was not called.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:212`

### ControlThread

```cpp
thread_id ControlThread();
```

Returns the spawned thread id, or -1 before `Run` and after `Quit`. A failed `spawn_thread` stores the negative error instead of -1.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:291`

### EventQueue

```cpp
BTimedEventQueue* EventQueue();
```

Returns the performance-time queue owned by this object. Do not delete it.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:303`

### RealTimeQueue

```cpp
BTimedEventQueue* RealTimeQueue();
```

Returns the real-time queue owned by this object. Do not delete it.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:311`

### Priority

```cpp
int32 Priority() const;
```

Returns the priority currently applied, after the offline clamp. This is not necessarily the value last passed to `SetPriority`.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:319`

### RunState

```cpp
int32 RunState() const;
```

Returns `B_UNREGISTERED`, `B_STOPPED`, `B_STARTED`, `B_QUITTING`, or `B_TERMINATED`. The header also defines `B_IN_DISTRESS` and `B_USER_RUN_STATES`. This class does not set those two.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:327`

### EventLatency

```cpp
bigtime_t EventLatency() const;
```

Returns the latency added to performance-time waits. It starts at 0.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:335`

### BufferDuration

```cpp
bigtime_t BufferDuration() const;
```

Returns the duration last stored by `SetBufferDuration`. The control loop does not read it.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:343`

### SchedulingLatency

```cpp
bigtime_t SchedulingLatency() const;
```

Returns the last `estimate_max_scheduling_latency` result. That call ignores the thread id and returns the process `SCHED_RR` quantum, or 10000 microseconds when the quantum is 0 or the query fails.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:351`

### SetPriority

```cpp
status_t SetPriority(int32 priority);
```

Clamps `priority` to 5..120, stores it, and applies the offline clamp. A live thread is rescheduled. `set_thread_priority` asks `SCHED_FIFO` at or above `B_FIRST_REAL_TIME_PRIORITY` (100) and `SCHED_OTHER` below that. A refused raise still leaves the requested value stored. Always returns `B_OK`.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:359`

### SetRunState

```cpp
void SetRunState(run_state state);
```

Stores `state`. While the current state is `B_QUITTING`, the only accepted new state is `B_TERMINATED`.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:385`

### SetEventLatency

```cpp
void SetEventLatency(bigtime_t latency);
```

A negative latency is stored as 0. Then `GENERAL_PURPOSE_WAKEUP` is written to the control port with a relative timeout of 0. A full port drops that write. The return is ignored. The running loop uses the new latency on its next wait.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:399`

### SetBufferDuration

```cpp
void SetBufferDuration(bigtime_t duration);
```

A negative duration is stored as 0. Only `BufferDuration()` reads it. The control loop does not.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:412`

### SetOfflineTime

```cpp
void SetOfflineTime(bigtime_t offTime);
```

Stores `offTime` for `OfflineTime`. There is no clamp.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:424`

### Run

```cpp
void Run();
```

Returns immediately when a control thread id is already stored, including a negative spawn error from an earlier call. Otherwise sets the run state to `B_STOPPED`, spawns a thread named from the first 20 characters of `Name()` plus `" control"`, and resumes it. The thread sets `B_STOPPED` again, runs `ControlLoop`, then sets `B_QUITTING`. Scheduling latency is measured after the spawn.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:432`

### Quit

```cpp
void Quit();
```

Returns if the state is already `B_TERMINATED`. Otherwise sets `B_QUITTING`, closes the control port, and waits for the control thread when the stored id is not -1. The thread id is then set back to -1 and the state becomes `B_TERMINATED`. `DeleteHook` calls this before the base delete hook.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:453`

### DispatchEvent

```cpp
void DispatchEvent(const media_timed_event* event, bigtime_t lateness, bool realTimeEvent = …);
```

Calls `HandleEvent`, then updates state for start and stop, and for `B_TIMER` calls `TimerExpired(event_time, data)` which writes `B_OK` to that port. User-cleanup events are passed to `CleanUpEvent`. The default of `realTimeEvent` is false.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:472`

### DeleteHook

```cpp
virtual status_t DeleteHook(BMediaNode* node);
```

Calls `Quit()` and then `BMediaNode::DeleteHook`. That unregisters the node and deletes it.

Source: `src/kanso/kits/media/MediaEventLooper.cpp:555`
