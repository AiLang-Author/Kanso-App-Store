# BTimeSource

- Header: `<TimeSource.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A media node that publishes performance time. The system clock, node id 1, reads `system_time()` and does not use a shared page. Every other time source publishes into a one-page `TimeSourceTransmit` area: 128 slots of real time, performance time, and drift. Real time on that page is `CLOCK_MONOTONIC` in microseconds, the same clock as `system_time()`.

The protected constructor is what a real time source runs. It does not create the page. `BMediaRoster::RegisterNode` calls `FinishCreate()` after the server assigns an id, and that creates the area `__timesource_buf_<id>`. A shadow built for another node clones that area, or imports the memfd published as `timesource-<id>`.

## Methods

### SnoozeUntil

```cpp
virtual status_t SnoozeUntil(bigtime_t performanceTime, bigtime_t withLatency = …, bool retrySignals = …);
```

Converts `performanceTime` with `RealTimeFor(performanceTime, withLatency)` and sleeps until that real time on `B_SYSTEM_TIMEBASE`. The sleep can return `B_INTERRUPTED`. When `retrySignals` is true the call repeats until the sleep returns something else. The defaults are latency 0 and no retry. The return is the sleep status.

Source: `src/kanso/kits/media/TimeSource.cpp:130`

### Now

```cpp
bigtime_t Now();
```

Returns `PerformanceTimeFor(RealTime())`. That is the performance time estimated for the current monotonic clock.

Source: `src/kanso/kits/media/TimeSource.cpp:145`

### PerformanceTimeFor

```cpp
bigtime_t PerformanceTimeFor(bigtime_t realTime);
```

Reads the last published performance time, real time, and drift. The result is the published performance time plus `(realTime - published real time) * drift`. A difference of `1 << FLT_MANT_DIG` or more uses the integer difference when drift is `1.0f`. Any other large difference calls `debugger()`. `debugger()` prints and raises `SIGTRAP` unless the debugger is disabled, in which case it returns and this function continues with the float conversion. The three output pointers of the inner `GetTime` are not checked for `NULL`.

Source: `src/kanso/kits/media/TimeSource.cpp:153`

### RealTimeFor

```cpp
bigtime_t RealTimeFor(bigtime_t performanceTime, bigtime_t withLatency);
```

On the system clock this returns `performanceTime - withLatency` and does not read a page. Otherwise it reads the last published sample and returns the published real time minus `withLatency` plus `(performanceTime - published performance time) / drift`. The same large-difference rule as `PerformanceTimeFor` applies, with division by drift instead of multiplication. A drift of 0 is not rejected here.

Source: `src/kanso/kits/media/TimeSource.cpp:177`

### IsRunning

```cpp
bool IsRunning();
```

The system clock always returns true. Any other time source returns the `isrunning` flag in the transmit page, or `fStarted` when the page was never created. `PublishTime` with no page sets `fStarted`. `DirectStart` sets the flag and `DirectStop` clears it. Neither start nor stop looks at the requested time.

Source: `src/kanso/kits/media/TimeSource.cpp:207`

### GetTime

```cpp
status_t GetTime(bigtime_t* _performanceTime, bigtime_t* _realTime, float* _drift);
```

On the system clock both times are `system_time()` and drift is `1.0f`. Otherwise the last slot of the transmit page is copied out. There is no `NULL` check. If the page pointer is `NULL`, this calls `debugger("BTimeSource::GetTime: fBuf == NULL")` and then reads through that pointer. A shadow whose area import failed is in that state. The function returns `B_OK` on every path that returns.

Source: `src/kanso/kits/media/TimeSource.cpp:226`

### GetStartLatency

```cpp
status_t GetStartLatency(bigtime_t* _latency);
```

Writes 0 and returns `B_OK`. The pointer is not checked. The `TIMESOURCE_GET_START_LATENCY` message replies with this value.

Source: `src/kanso/kits/media/TimeSource.cpp:258`

### RealTime

```cpp
static bigtime_t RealTime();
```

Returns `system_time()`, which is `CLOCK_MONOTONIC` in microseconds.

Source: `src/kanso/kits/media/TimeSource.cpp:250`

### Constructor

```cpp
BTimeSource();
```

Protected. The virtual `BMediaNode` base receives the name `"This one is never called"` when this constructor is the one that initializes it. The node kind `B_TIME_SOURCE` is added. The slave list is created. The transmit page is not created here. `fIsRealtime` stays false. The system-clock shadow is a different, private constructor: it returns before making a page, and `TimeSourceObject` then sets the realtime flag for node id 1.

Source: `src/kanso/kits/media/TimeSource.cpp:270`

### HandleMessage

```cpp
virtual status_t HandleMessage(int32 message, const void* data, size_t size);
```

`TIMESOURCE_OP` calls `TimeSourceOp` and then still runs the matching direct operation. Start and stop update the running flag. Seek calls `DirectSeek`, which prints `UNIMPLEMENTED` and returns without writing the page. Add-slave and remove-slave update the local slave list. They do not test for the system clock, which has no list: `AddMe()` and `RemoveMe()` do that before they send. The first slave posts a start op to this node's control port. The last slave posts an immediate stop. The list holds at most 300 nodes and refuses this time source itself. `TIMESOURCE_GET_START_LATENCY` replies with `GetStartLatency`. Known messages return `B_OK` even when `TimeSourceOp` does not. Anything else returns `B_ERROR`.

Source: `src/kanso/kits/media/TimeSource.cpp:288`

### PublishTime

```cpp
void PublishTime(bigtime_t performanceTime, bigtime_t realTime, float drift);
```

With no page, sets the local started flag and drops the three values. A drift less than or equal to 0 calls `debugger()`. If that returns, the publish helper rejects the same drift and the page is unchanged. Otherwise the next of 128 slots is filled and the read index is advanced so readers observe that slot.

Source: `src/kanso/kits/media/TimeSource.cpp:354`

### BroadcastTimeWarp

```cpp
void BroadcastTimeWarp(bigtime_t atRealTime, bigtime_t newPerformanceTime);
```

Sends `NODE_TIME_WARP` to every slave port with the two times. Write errors are ignored. The slave list must exist. A shadow built from a node id has a null list, and this function asserts that the list is present. The system clock never records slaves.

Source: `src/kanso/kits/media/TimeSource.cpp:373`

### SendRunMode

```cpp
void SendRunMode(run_mode mode);
```

Sends `NODE_SET_RUN_MODE` to every slave port. Write errors are ignored. The same null-list assert as `BroadcastTimeWarp` applies.

Source: `src/kanso/kits/media/TimeSource.cpp:400`

### SetRunMode

```cpp
virtual void SetRunMode(run_mode mode);
```

Stores the mode on `BMediaNode` and then calls `SendRunMode`. It does not change the published clock.

Source: `src/kanso/kits/media/TimeSource.cpp:421`

### TimeSourceOp

```cpp
virtual status_t TimeSourceOp(const time_source_op_info& op, void* _reserved);
```

Pure virtual. `HandleMessage` calls it for every `TIMESOURCE_OP` and then performs the start, stop, or seek itself. The shadow object returns `B_OK` and does nothing. A real time source supplies the body. `_reserved` is passed as `NULL` from `HandleMessage`.

Source: `src/kanso/libs/include/kanso/media/TimeSource.h:77`
