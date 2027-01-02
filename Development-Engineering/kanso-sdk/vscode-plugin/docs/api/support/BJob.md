# BJob

- Header: `<Job.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One piece of work: a title, a state, jobs it waits for, and listeners. The class
is `BSupportKit::BJob`. `<Job.h>` does not add that name to the global
namespace. A subclass implements `Execute()`. `Run()` calls it. No method
locks. The job does not own its listeners, the jobs it waits for, or the jobs
that wait for it.

`BSupportKit::BPrivate::JobQueue` is a separate queue. It is the only caller
that sets the ticket, and on success or failure it walks jobs that depend on
the one that finished.

## Methods

### Constructor

```cpp
BJob(const BString& title);
```

Copies `title` and sets the state to `B_JOB_STATE_WAITING_TO_RUN`. The ticket
is `0xFFFFFFFF`. An empty title makes `InitCheck()` return `B_BAD_VALUE`; any
other length makes it `B_OK`. `Result()` is not set. `status_t` is an
`int32`, and this constructor leaves that field uninitialized.

Source: `src/kanso/kits/support/Job.cpp:57`

### Destructor

```cpp
~BJob();
```

Does nothing. Listeners are not told and not deleted. This job is not taken
out of any other job's dependency list or dependant list, so those lists
keep the pointer.

Source: `src/kanso/kits/support/Job.cpp:70`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns `B_BAD_VALUE` when the title passed to the constructor was empty, and
`B_OK` otherwise. `Run()` does not look at it. A job with an empty title
still runs.

Source: `src/kanso/kits/support/Job.cpp:76`

### Run

```cpp
virtual status_t Run();
```

Runs the job on the calling thread. If the state is not
`B_JOB_STATE_WAITING_TO_RUN`, it returns `B_NOT_ALLOWED` and leaves the state
and the result alone.

Otherwise it sets `B_JOB_STATE_STARTED` and notifies listeners, then sets
`B_JOB_STATE_IN_PROGRESS` without notifying. It stores `Execute()` in the
result, calls `Cleanup()` with that status while the state is still in
progress, then sets the final state: `B_JOB_STATE_SUCCEEDED` for `B_OK`,
`B_JOB_STATE_ABORTED` for `B_CANCELED`, and `B_JOB_STATE_FAILED` for every
other status. It notifies again and returns the result. It does not fill in
the error string.

A listener that calls `Run()` during that sequence gets `B_NOT_ALLOWED`,
unless it first puts the state back to `B_JOB_STATE_WAITING_TO_RUN`.

Source: `src/kanso/kits/support/Job.cpp:139`

### Title

```cpp
const BString& Title() const;
```

Returns the title stored by the constructor. The reference is the job's own
string and is valid as long as the job is.

Source: `src/kanso/kits/support/Job.cpp:83`

### State

```cpp
BJobState State() const;
```

Returns the current state: `B_JOB_STATE_WAITING_TO_RUN`,
`B_JOB_STATE_STARTED`, `B_JOB_STATE_IN_PROGRESS`,
`B_JOB_STATE_SUCCEEDED`, `B_JOB_STATE_FAILED`, or `B_JOB_STATE_ABORTED`.
`Run()` is what moves a job through those, except that a subclass or
`BJob::Private` can call `SetState()` itself.

Source: `src/kanso/kits/support/Job.cpp:90`

### Result

```cpp
status_t Result() const;
```

Returns the status stored by the last `Run()` that actually called
`Execute()`. Before that, the value was never written. A `Run()` that
returns `B_NOT_ALLOWED` does not change it.

Source: `src/kanso/kits/support/Job.cpp:97`

### ErrorString

```cpp
const BString& ErrorString() const;
```

Returns the string last passed to `SetErrorString()`. It starts empty.
`Run()` does not set it from the status `Execute()` returned.

Source: `src/kanso/kits/support/Job.cpp:104`

### TicketNumber

```cpp
uint32 TicketNumber() const;
```

Returns the ticket. The constructor and a cleared ticket both use
`0xFFFFFFFF`. The only writer is `BJob::Private`, and the only caller of
that is `BSupportKit::BPrivate::JobQueue`: `AddJob()` stores the next number
starting at 1, and `RemoveJob()` sets it back to `0xFFFFFFFF`.

Source: `src/kanso/kits/support/Job.cpp:111`

### AddStateListener

```cpp
status_t AddStateListener(BJobStateListener* listener);
```

Appends `listener`. Returns `B_OK`, or `B_ERROR` when the list cannot grow.
It does not reject `NULL` or a listener that is already there. A second add
of the same pointer means two calls. The job does not delete the listener.

Source: `src/kanso/kits/support/Job.cpp:169`

### RemoveStateListener

```cpp
status_t RemoveStateListener(BJobStateListener* listener);
```

Removes one entry equal to `listener`. Returns `B_OK`, or `B_ERROR` when
that pointer is not in the list. It does not delete the listener.

Source: `src/kanso/kits/support/Job.cpp:176`

### IsRunnable

```cpp
bool IsRunnable() const;
```

Returns true when this job has no dependencies. It does not look at the
state, the title, or whether those jobs have already finished. A job that
has already succeeded is still runnable by this test if its dependency list
is empty.

Source: `src/kanso/kits/support/Job.cpp:209`

### AddDependency

```cpp
status_t AddDependency(BJob* job);
```

Makes this job wait for `job`: `job` goes on this job's dependency list, and
this job goes on `job`'s dependant list. Returns `B_ERROR` when `job` is
already a dependency. Returns `B_OK` only when both lists accept the
pointer. If the first list accepts it and the second does not, the first
entry is left in place and the return is `B_ERROR`. `IsRunnable()` is then
false, and `job` has no record that this job is waiting.

`job` is not checked for `NULL`. A job can depend on itself. Cycles are not
rejected.

Source: `src/kanso/kits/support/Job.cpp:183`

### RemoveDependency

```cpp
status_t RemoveDependency(BJob* job);
```

Drops `job` from this job's dependency list and drops this job from `job`'s
dependant list. Returns `B_ERROR` when `job` is not a dependency. If the
first removal works and the second does not, the dependency is already gone
and the return is still `B_ERROR`. `job` is not checked for `NULL`.

Source: `src/kanso/kits/support/Job.cpp:196`

### CountDependencies

```cpp
int32 CountDependencies() const;
```

Returns how many jobs this one waits for. That is not the number of jobs
waiting for this one. Use `DependantJobAt()` for that list.

Source: `src/kanso/kits/support/Job.cpp:216`

### DependantJobAt

```cpp
BJob* DependantJobAt(int32 index) const;
```

Returns the job at `index` among the jobs that wait for this one, or `NULL`
when `index` is negative or past the end. There is no count method for that
list. The queue walks it from 0, and each `RemoveDependency()` shortens it.

Source: `src/kanso/kits/support/Job.cpp:223`

### Execute

```cpp
virtual status_t Execute();
```

Pure virtual. The header has no body, and the subclass implements it.
`Run()` calls it once the state is `B_JOB_STATE_IN_PROGRESS` and uses the
status as the result. `B_OK` becomes success, `B_CANCELED` becomes aborted,
and any other status becomes failed.

Source: `src/kanso/libs/include/kanso/support/Job.h:71`

### Cleanup

```cpp
virtual void Cleanup(status_t jobResult);
```

Called from `Run()` after `Execute()` returns and before listeners hear the
final state. The state during the call is still
`B_JOB_STATE_IN_PROGRESS`, and `Result()` is already `jobResult`. The base
ignores `jobResult`. It runs on failure and on abort as well as on success.

Source: `src/kanso/kits/support/Job.cpp:163`

### SetState

```cpp
void SetState(BJobState state);
```

Stores `state` and does not notify. Call `NotifyStateListeners()` afterwards
if listeners should see it. `BJob::Private::SetState()` is this method.
`JobQueue` uses it to mark a waiting job `B_JOB_STATE_ABORTED` when a job
it depended on fails, then notifies. That path does not call `Run()`.

Source: `src/kanso/kits/support/Job.cpp:230`

### SetErrorString

```cpp
void SetErrorString(const BString&);
```

Copies `error` into the string returned by `ErrorString()`. It does not
change the state or the result.

Source: `src/kanso/kits/support/Job.cpp:132`

### NotifyStateListeners

```cpp
void NotifyStateListeners();
```

Calls one listener method, chosen from the state at the time of the call.
`B_JOB_STATE_STARTED` calls `JobStarted`, `B_JOB_STATE_IN_PROGRESS` calls
`JobProgress`, `B_JOB_STATE_SUCCEEDED` calls `JobSucceeded`,
`B_JOB_STATE_FAILED` calls `JobFailed`, and `B_JOB_STATE_ABORTED` calls
`JobAborted`. `B_JOB_STATE_WAITING_TO_RUN` calls nothing. A `NULL` entry is
skipped. The calls are synchronous on this thread.

The number of entries is read once before the loop. A listener that is
added from inside a callback is not called this time. Removing one moves the later
ones down, so the next can be skipped.

Source: `src/kanso/kits/support/Job.cpp:237`
