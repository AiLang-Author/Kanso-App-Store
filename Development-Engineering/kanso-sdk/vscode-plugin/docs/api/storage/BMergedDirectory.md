# BMergedDirectory

- Header: `<MergedDirectory.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Reads several directories as one `BEntryList`. Directories are visited in the
order they were added. `.` and `..` are skipped. The object owns every
`BDirectory` it holds and deletes them from `Init()` and from its destructor.

`Init()` has to run before `B_ALWAYS_FIRST` or `B_COMPARE` can hide a repeated
name. The constructor does not call it. `Init()` also deletes directories
already added, so add them after `Init()`.

## Methods

### Constructor

```cpp
BMergedDirectory(BPolicy policy = B_ALWAYS_FIRST);
```

Stores `policy` and an empty directory list. The visited-name set is not
created yet, so duplicate names are not hidden until `Init()`.

`B_ALLOW_DUPLICATES` returns every name. `B_ALWAYS_FIRST` keeps the first
directory's copy. `B_COMPARE` does that too, unless a subclass makes
`ShallPreferFirstEntry()` return false for a later copy.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:30`

### Init

```cpp
status_t Init();
```

Deletes every directory already added and replaces the visited-name set.
Call it once, before `AddDirectory()`.

Returns `B_OK`, or `B_NO_MEMORY` when the name set cannot be allocated. On
that failure the directories are already gone and the set is `NULL`.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:48`

### Policy

```cpp
BPolicy Policy() const;
```

Returns the policy stored by the constructor or the last `SetPolicy()`.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:59`

### SetPolicy

```cpp
void SetPolicy(BPolicy policy);
```

Stores `policy` for later reads. Does not rewind and does not clear names
already visited, so a change in the middle of a walk still skips names the
old policy recorded.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:66`

### AddDirectory

```cpp
status_t AddDirectory(BDirectory* directory);
status_t AddDirectory(const char* path);
```

The pointer form stores `directory` and takes ownership. It is not checked
for `NULL` or for `InitCheck()`. The list deletes it later. Returns `B_OK`,
or `B_NO_MEMORY` when the list cannot grow.

The path form allocates a `BDirectory`, and on `InitCheck()` failure deletes
it and returns that status. On success the merged directory owns it. Returns
`B_NO_MEMORY` when the allocation or the list fails. A failure to add deletes
the new directory.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:73`, `src/kanso/kits/storage/MergedDirectory.cpp:80`

### GetNextEntry

```cpp
virtual status_t GetNextEntry(BEntry* entry, bool traverse = false);
```

Reads the next ref and sets `entry` from it. `traverse` is passed to
`BEntry::SetTo()`. `entry` must not be `NULL`.

Returns the status from `GetNextRef()` when that fails, including
`B_ENTRY_NOT_FOUND` at the end. Otherwise returns the status from `SetTo()`.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:100`

### GetNextRef

```cpp
virtual status_t GetNextRef(entry_ref* ref);
```

Reads one dirent and fills `ref` from its device, parent inode, and name.
`ref` must not be `NULL`.

Returns a negative error from `GetNextDirents()`, `B_ENTRY_NOT_FOUND` when
there is nothing left, or the status from `ref->set_name()`.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:112`

### GetNextDirents

```cpp
virtual int32 GetNextDirents(struct dirent* direntBuffer, size_t bufferSize, int32 maxEntries = INT_MAX);
```

Returns at most one entry. `maxEntries` is not a count: any positive value
still asks the current directory for one dirent. `bufferSize` is passed
through. The buffer must be large enough for that dirent.

Returns `B_BAD_VALUE` when `maxEntries` is less than or equal to 0. Returns a
negative error from a directory as soon as one fails, without moving on to
the next directory. Returns 0 when every directory is exhausted. Returns 1
with one name written into `direntBuffer`.

Under `B_ALWAYS_FIRST` and `B_COMPARE`, a name already returned is skipped.
That memory exists only after a successful `Init()`. `B_COMPARE` then calls
`ShallPreferFirstEntry()` for each later directory that has the same name,
and may rewrite the device and inode fields. `B_ALLOW_DUPLICATES` returns
the name as the current directory has it.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:128`

### Rewind

```cpp
virtual status_t Rewind();
```

Rewinds every directory, clears the visited names, and starts again at the
first directory. A failure from a directory's own `Rewind()` is ignored.
Returns `B_OK`.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:181`

### CountEntries

```cpp
virtual int32 CountEntries();
```

Counts by calling `GetNextDirents()` until it does not return 1. It does not
rewind first and does not rewind after, so it consumes whatever was left and
the next read returns `B_ENTRY_NOT_FOUND` until `Rewind()`. An error from a
directory stops the count and is discarded; the return is the number of
names seen before that, not the error.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:194`

### ShallPreferFirstEntry

```cpp
virtual bool ShallPreferFirstEntry(const entry_ref& entry1, int32 index1, const entry_ref& entry2, int32 index2);
```

Protected. Called only for `B_COMPARE`, and only with `index1 < index2`,
when a later directory also has the name. The base returns true, which keeps
the earlier entry. A subclass returns false to take `entry2` instead. The
arguments are not read here.

Source: `src/kanso/kits/storage/MergedDirectory.cpp:205`
