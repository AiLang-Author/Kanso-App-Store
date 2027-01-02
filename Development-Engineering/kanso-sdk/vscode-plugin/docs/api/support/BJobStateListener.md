# BJobStateListener

- Header: `<Job.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Callback for one `BSupportKit::BJob`. The type is a struct in namespace
`BSupportKit`, with an empty virtual destructor and five empty virtual
methods. Override the ones you care about. `BJob` does not own the listener.
The job pointer passed in is the job that notified, and these base methods
ignore it. The call is synchronous on the thread that called
`NotifyStateListeners()` or `Run()`.

## Methods

### Destructor

```cpp
virtual ~BJobStateListener();
```

Does nothing. It is virtual so a subclass can be deleted through this type.

Source: `src/kanso/kits/support/Job.cpp:19`

### JobStarted

```cpp
virtual void JobStarted(BJob* job);
```

Does nothing. `Run()` calls it when the state has just become
`B_JOB_STATE_STARTED`, before `Execute()`.

Source: `src/kanso/kits/support/Job.cpp:25`

### JobProgress

```cpp
virtual void JobProgress(BJob* job);
```

Does nothing. `Run()` does not call it. It runs only when
`NotifyStateListeners()` sees `B_JOB_STATE_IN_PROGRESS`, which a subclass
does by calling that after `SetState()`.

Source: `src/kanso/kits/support/Job.cpp:31`

### JobSucceeded

```cpp
virtual void JobSucceeded(BJob* job);
```

Does nothing. `Run()` calls it after `Cleanup()` when `Execute()` returned
`B_OK`. The state is already `B_JOB_STATE_SUCCEEDED`.

Source: `src/kanso/kits/support/Job.cpp:37`

### JobFailed

```cpp
virtual void JobFailed(BJob* job);
```

Does nothing. `Run()` calls it after `Cleanup()` when `Execute()` returned
a status other than `B_OK` and other than `B_CANCELED`. The state is already
`B_JOB_STATE_FAILED`.

Source: `src/kanso/kits/support/Job.cpp:43`

### JobAborted

```cpp
virtual void JobAborted(BJob* job);
```

Does nothing. `Run()` calls it after `Cleanup()` when `Execute()` returned
`B_CANCELED`. `BSupportKit::BPrivate::JobQueue` also calls it, through
`BJob::Private`, for a job that was waiting on one that failed. In that
path `Run()` was not called.

Source: `src/kanso/kits/support/Job.cpp:49`
