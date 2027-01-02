# BDiskDeviceRoster

- Header: `<DiskDeviceRoster.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Walks the disks this process can see and the file systems and partition maps
it can create. Block disks come from `/sys/class/block`. Names that start with
`loop`, `ram`, `dm-`, `zram`, `nbd`, or `fd` are left out, and so is a
non-optical disk whose size is 0. A regular file passed to
`RegisterFileDevice()` is listed after those disks. The object does not own
the `BDiskDevice`, `BDiskSystem`, or `BPartition` you pass in. Two threads must
not share one roster: both cursors live on the object, and the catalog itself
is one process-wide list.

## Methods

### Constructor

```cpp
BDiskDeviceRoster();
```

Starts both cursors at the first item. It does not scan until a method asks
for a disk or a disk system.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2173`

### GetNextDevice

```cpp
status_t GetNextDevice(BDiskDevice* device);
```

Fills `device` with the next disk and moves the cursor forward. Each call
scans again and uses the cursor as an index into that scan, so a disk that
appears or disappears between calls can be skipped or visited twice.

Returns `B_BAD_VALUE` when `device` is `NULL`. Returns `B_ENTRY_NOT_FOUND`
when the cursor is past the end. Otherwise returns what `BDiskDevice::SetTo()`
returns for that disk's id. The cursor moves even when `SetTo()` fails, and
the device is then left unset.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2187`

### RewindDevices

```cpp
status_t RewindDevices();
```

Puts the device cursor back at the first disk. Returns `B_OK`. It does not
scan.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2201`

### GetNextDiskSystem

```cpp
status_t GetNextDiskSystem(BDiskSystem* system);
```

Fills `system` from the next creatable system and moves that cursor. The list
is built on each call. A file system is included only when its `mkfs` program
is executable in `/usr/sbin`, `/sbin`, `/usr/bin`, or `/bin`: ext2, ext3,
ext4, vfat (pretty name "FAT32 File System"), and ntfs, in that order. When
`parted` is found in those directories, "GUID Partition Map" (`gpt`) and
"Intel Partition Map" (`msdos`) follow.

Returns `B_BAD_VALUE` when `system` is `NULL`, and `B_ENTRY_NOT_FOUND` past
the end. On success `InitCheck()` is `B_OK`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2209`

### RewindDiskSystems

```cpp
status_t RewindDiskSystems();
```

Puts the disk-system cursor back at the first system. Returns `B_OK`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2227`

### GetDiskSystem

```cpp
status_t GetDiskSystem(BDiskSystem* system, const char* name);
```

Looks up `name` as a pretty name, a name, or a short name, in the same list
as `GetNextDiskSystem()`. Does not move the cursor.

Returns `B_BAD_VALUE` when `system` or `name` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when nothing matches, and then `system` is cleared
(`InitCheck()` is `B_NO_INIT`). Returns `B_OK` and fills `system` on a match.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2235`

### RegisterFileDevice

```cpp
partition_id RegisterFileDevice(const char* filename);
```

Remembers a regular file so later scans treat it as a disk. The path is
canonicalized. Returns the new disk's id, which is positive.

Returns `B_BAD_VALUE` when `filename` is `NULL`. Returns a negative errno when
the path is missing, not a regular file, or the scan does not show it after
it was added. A negative value is not an id.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2255`

### UnregisterFileDevice

```cpp
status_t UnregisterFileDevice(const char* filename);
status_t UnregisterFileDevice(partition_id device);
```

Drops a file registered with `RegisterFileDevice()`. The path form
canonicalizes `filename`. The id form scans for a file disk with that id and
then drops that path. An id that belongs to a block disk is not a file disk.

Returns `B_BAD_VALUE` when `filename` is `NULL`. Returns `B_ENTRY_NOT_FOUND`
when that file is not registered. Returns `B_OK` when it was removed. Other
failures are a negated errno.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2264`, `src/kanso/kits/storage/linux/DiskDevice.cpp:2273`

### VisitEachDevice

```cpp
bool VisitEachDevice(BDiskDeviceVisitor* visitor, BDiskDevice* device = NULL);
```

Calls `visitor->Visit()` on each disk, from the start, and restores this
roster's device cursor afterwards. When `device` is `NULL` a temporary disk
is used and destroyed before the call returns, so the visitor must not keep
pointers into it.

Returns false when `visitor` is `NULL` or no visit returned true. Returns
true when a visit returned true. The `device` you passed is left on that
disk. When nothing returned true, that device is unset. A `SetTo()` failure
stops the walk and is reported as false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2280`

### VisitEachPartition

```cpp
bool VisitEachPartition(BDiskDeviceVisitor* visitor, BDiskDevice* device = NULL, BPartition** _partition = NULL);
```

Walks every disk and its children from the start, using
`BPartition::VisitEachDescendant()`. The device cursor is restored afterwards.
On a disk, the visitor's `Visit(BDiskDevice*)` runs first.

Returns false when `visitor` is `NULL` or every visit returned false. The
device you passed is then unset, and `_partition` is not written. Returns
true when a visit returned true. When `device` is not `NULL` and `_partition`
is not `NULL`, `_partition` is set to that partition (or to the device
itself, when the device visit stopped the walk). The pointer stays valid
until that device is unset or destroyed.

When `device` is `NULL`, a temporary disk is used. A true visit still returns
true, but `_partition` is not written, and the temporary disk is destroyed on
return.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2300`

### VisitEachMountedPartition

```cpp
bool VisitEachMountedPartition(BDiskDeviceVisitor* visitor, BDiskDevice* device = NULL, BPartition** _partition = NULL);
```

Same as `VisitEachPartition()`, but a partition is offered only when
`IsMounted()` is true. A disk with a mounted file system and no partition
table is offered through `Visit(BDiskDevice*)`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2383`

### VisitEachMountablePartition

```cpp
bool VisitEachMountablePartition(BDiskDeviceVisitor* visitor, BDiskDevice* device = NULL, BPartition** _partition = NULL);
```

Same as `VisitEachPartition()`, but a partition is offered only when
`ContainsFileSystem()` is true and `IsMounted()` is false. That file-system
check is the fixed list in `BPartition::ContainsFileSystem()`, not "anything
the kernel can mount".

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2394`

### FindPartitionByVolume

```cpp
status_t FindPartitionByVolume(const BVolume& volume, BDiskDevice* device, BPartition** _partition);
```

Scans and compares `volume.Device()` with `stat()` of each mounted disk and
its direct children. The mount-point string is the one the scan stored.

Returns `B_BAD_VALUE` when `device` or `_partition` is `NULL`, or when
`volume.InitCheck()` is not `B_OK`. Returns `B_ENTRY_NOT_FOUND` when no mount
matches. On success `device` is that disk and `_partition` points into it.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2405`

### FindPartitionByMountPoint

```cpp
status_t FindPartitionByMountPoint(const char* mountPoint, BDiskDevice* device, BPartition** _partition);
```

Scans for a disk or a direct child whose stored mount point equals
`mountPoint`. The string is not canonicalized and a trailing slash is not
stripped.

Returns `B_BAD_VALUE` when any argument is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when nothing matches. On success `device` is that disk
and `_partition` points into it.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2431`

### GetDeviceWithID

```cpp
status_t GetDeviceWithID(partition_id id, BDiskDevice* device) const;
```

Loads the disk that contains `id`. A partition id is accepted: the device is
the parent disk, and `device->ID()` is the disk's id, not `id`, when `id`
named a child.

Returns `B_BAD_VALUE` when `device` is `NULL`. Returns `B_ENTRY_NOT_FOUND`
when the id is not a disk or a direct child in the scan. Returns `B_OK`
otherwise. This method does not use the cursor.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2450`

### GetPartitionWithID

```cpp
status_t GetPartitionWithID(partition_id id, BDiskDevice* device, BPartition** _partition) const;
```

Loads the disk that contains `id` and sets `_partition` to the partition with
that id. When `id` is the disk itself, `_partition` points at `device`.

Returns `B_BAD_VALUE` when `device` or `_partition` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when the id is missing. Returns `B_OK` on success. The
partition pointer is invalid after the device is unset or destroyed.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2459`

### GetDeviceForPath

```cpp
status_t GetDeviceForPath(const char* filename, BDiskDevice* device);
```

Finds a disk whose path, or one direct child's path, equals `filename`. The
comparison is the path string from the scan (`/dev/` plus the sysfs name, or
the canonical path of a registered file), not another spelling of the same
file. A child match still loads the parent disk.

Returns `B_BAD_VALUE` when `filename` or `device` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when nothing matches. Returns `B_OK` when the disk was
loaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2475`

### GetPartitionForPath

```cpp
status_t GetPartitionForPath(const char* filename, BDiskDevice* device, BPartition** _partition);
```

Finds a direct child whose path equals `filename` and is not the same string
as its disk, and publishes that child. If none matches, a disk with that
path is published instead. Children of a registered file share the file's
path, so this returns the file disk, not a partition inside the file.

Returns `B_BAD_VALUE` when any argument is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when nothing matches. On success `_partition` points into
`device`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2493`

### GetFileDeviceForPath

```cpp
status_t GetFileDeviceForPath(const char* filename, BDiskDevice* device);
```

Loads a registered file disk whose path equals `filename`. Block disks are
ignored, and so are partitions inside a file.

Returns `B_BAD_VALUE` when `filename` or `device` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when no registered file has that path. Returns `B_OK`
when it was loaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2512`

### StartWatching

```cpp
status_t StartWatching(BMessenger target, uint32 eventMask = B_DEVICE_REQUEST_ALL);
```

Registers `target` for disk changes. `eventMask` is ignored. Every watcher
gets the same `B_DEVICE_UPDATE` message with no fields. The message is sent
without waiting for a reply, and the send status is ignored. The send timeout
is infinite, so a target that does not accept messages can stall the watcher
thread.

The first successful registration starts one detached thread. It watches
`/sys/class/block` and `/dev` with inotify. A name is reported only when it
starts with `sd`, `nvme`, `mmcblk`, `sr`, `vd`, `hd`, `xvd`, or `loop`.
Events are coalesced and delivered after about 200 ms of quiet. Mount and
unmount that do not create, delete, or change the attributes of such a name
are not watched. The thread is not started again if it exits. A later
`StartWatching` of a target already in the list returns `B_OK` and does not
add it twice.

Returns `B_BAD_VALUE` when `target` is not valid. Returns `B_OK` when the
target was added or was already there. When `pthread_create` fails, the
target is still added and the method still returns `B_OK`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2527`

### StopWatching

```cpp
status_t StopWatching(BMessenger target);
```

Removes `target` from the watcher list. Returns `B_OK` even when it was not
registered. The thread keeps running.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2552`
