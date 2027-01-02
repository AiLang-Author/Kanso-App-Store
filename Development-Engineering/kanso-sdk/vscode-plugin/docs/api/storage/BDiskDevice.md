# BDiskDevice

- Header: `<DiskDevice.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A whole disk, and the only `BPartition` you construct. It is a `BPartition`,
so the partition methods work on it. `SetTo()` and the roster fill in the
children. The object owns those children.

`PrepareModifications()` opens a change set. `Initialize()`, `CreateChild()`,
`DeleteChild()`, `Resize()`, and `SetName()` on this disk or its children only
append jobs. `CommitModifications()` runs them, in order, in this call, then
scans again and replaces the children. Pointers returned before that commit
are not valid afterwards. `CancelModifications()` drops the jobs and does not
rebuild the tree, because the jobs never changed it.

Copying a device is not allowed.

## Methods

### Constructor

```cpp
BDiskDevice();
```

Creates an empty device. `InitCheck()` is `B_NO_INIT`, `IsModified()` is
false, and `Device()` returns this object. No scan yet.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1473`

### HasMedia

```cpp
bool HasMedia() const;
```

Returns true when the last scan stored media. That flag is set when the size
is greater than 0, and also for every optical drive, including one whose size
is 0. Returns false when the device is empty.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1492`

### IsRemovableMedia

```cpp
bool IsRemovableMedia() const;
```

Returns true when sysfs says the disk is removable, or when it is optical.
Returns false when the device is empty.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1499`

### IsReadOnlyMedia

```cpp
bool IsReadOnlyMedia() const;
```

Returns `IsReadOnly()`. An empty device is read-only. So is the boot disk,
the boot partition, a sysfs read-only disk, and iso9660, udf, and optical
media.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1506`

### IsWriteOnceMedia

```cpp
bool IsWriteOnceMedia() const;
```

Returns false. Write-once media is not detected.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1513`

### Eject

```cpp
status_t Eject(bool update = false);
```

Ejects an optical tray with `CDROMEJECT`. The call blocks on the ioctl.

Returns `B_NO_INIT` when the device is not set. Returns a negated errno when
the node is not optical (`EINVAL`), when the boot disk is refused (`EPERM`),
or when the ioctl fails. When `update` is false, a successful eject returns
`B_OK` and does not rescan, so `HasMedia()` can stay true. When `update` is
true, it returns whatever `Update()` returns.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1520`

### SetTo

```cpp
status_t SetTo(partition_id id);
```

Drops the previous tree and jobs, scans, and loads the disk that contains
`id`. A child id loads the parent disk, not a device whose `ID()` is `id`.
The call blocks. It can run `blkid` and `parted` while it reads tables.

Returns `B_ENTRY_NOT_FOUND` when the id is not in the scan, and leaves the
device unset. Returns `B_OK` when the disk is loaded. `InitCheck()` matches
that status.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1534`

### Update

```cpp
status_t Update(bool* updated = NULL);
```

Scans again and rebuilds this device from the same path. Children from before
the call are deleted. The call blocks the same way `SetTo()` does.

When `updated` is not `NULL` it is set to true, whether the disk was found
or has disappeared. It is never set to false. When the path is gone, the
device is unset.

Returns `B_NO_INIT` when the device is not set, and then `updated` is not
written. Returns `B_ENTRY_NOT_FOUND` when the path is gone. Returns `B_OK`
when it was reloaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1550`

### Unset

```cpp
void Unset();
```

Deletes the children, drops queued jobs, clears the prepared flag, and sets
`InitCheck()` to `B_NO_INIT`. The object itself stays usable for another
`SetTo()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1560`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns `B_NO_INIT` before the first `SetTo()`, after `Unset()`, and after an
`Update()` that could not find the disk, although `Update()` itself returned
`B_ENTRY_NOT_FOUND`. Returns `B_OK` while a disk is loaded. Returns
`B_ENTRY_NOT_FOUND` after a `SetTo()` that could not find the disk.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1572`

### GetPath

```cpp
virtual status_t GetPath(BPath* path) const;
```

Same as `BPartition::GetPath()`: the `/dev` node, or the registered file.
Returns `B_BAD_VALUE` when `path` is `NULL`, `B_ENTRY_NOT_FOUND` when the
device is empty, or the status from `BPath::SetTo()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1579`

### IsModified

```cpp
bool IsModified() const;
```

Returns true when at least one job is queued. Creating, deleting, resizing,
renaming, and initializing queue jobs. `CommitModifications()` and
`CancelModifications()` clear them, so this is false again after either call,
including when a job failed.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1586`

### PrepareModifications

```cpp
status_t PrepareModifications();
```

Allows jobs to be queued. Does not check whether the disk is writable. A
second call while a set is already open fails; commit or cancel first.

Returns `B_NO_INIT` when the device is not set. Returns `B_DEVICE_NOT_FOUND`
when `HasMedia()` is false. Returns `B_BAD_VALUE` when a set is already
prepared. Returns `B_OK` when the set is open.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1593`

### CommitModifications

```cpp
status_t CommitModifications(bool synchronously = true, BMessenger progressMessenger = BMessenger(), bool receiveCompleteProgressUpdates = true);
```

Runs every queued job in this call, then drops the whole queue and scans the
disk again. `synchronously`, `progressMessenger`, and
`receiveCompleteProgressUpdates` are ignored. The call blocks even when
`synchronously` is false. No progress message is sent.

Jobs are format (`mkfs`), a new partition table (`parted mklabel`), create,
delete, GPT rename, and resize. The boot disk is refused before the tool
runs. A missing `parted` or `mkfs` fails that job. The first failure stops
the loop. Jobs after it are discarded and not run. The reload still happens,
so old child pointers are invalid either way.

Returns `B_NO_INIT` when the device is not set or `PrepareModifications()`
was not called. When a job fails, returns that negated errno and ignores the
reload status. When every job was run, returns the reload status (`B_OK`, or
`B_ENTRY_NOT_FOUND` if the path is gone and the device was unset).

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1607`

### CancelModifications

```cpp
status_t CancelModifications();
```

Drops queued jobs and clears the prepared flag. Does not scan and does not
change children. Returns `B_OK` even when nothing was prepared.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1632`

### IsFile

```cpp
bool IsFile() const;
```

Returns true when this disk is a file registered with
`BDiskDeviceRoster::RegisterFileDevice()`. Returns false for a block disk
and for an empty device.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1641`

### GetFilePath

```cpp
status_t GetFilePath(BPath* path) const;
```

Returns `B_BAD_VALUE` when this is not a file disk, including when `path` is
`NULL` on a block disk. Otherwise returns `GetPath()`, which is the
registered file.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1648`
