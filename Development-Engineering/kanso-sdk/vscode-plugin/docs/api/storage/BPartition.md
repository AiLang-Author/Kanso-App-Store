# BPartition

- Header: `<Partition.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One disk or one piece of a disk, filled in by a `BDiskDevice`. The device owns
the child objects and deletes them on `Unset()`, `SetTo()`, `Update()`, or
destruction. Do not delete a pointer from `ChildAt()`. Strings returned as
`const char*` point into the partition and die with the next reload.

Changes such as `Initialize()`, `CreateChild()`, `DeleteChild()`, `Resize()`,
and `SetName()` only queue a job. The sizes and names on the object stay as
they were until `BDiskDevice::CommitModifications()` runs the tools and scans
again. The boot disk is treated as read-only. When the boot partition cannot
be identified, every block device is refused for writes.

The scan is one level deep: a disk's children have no children of their own.

## Methods

### Constructor

```cpp
BPartition();
```

Protected. Leaves the partition with no device, no parent, and no scanned
state. `BDiskDevice` is what fills one in. An empty partition reports size 0,
id -1, and read-only.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:505`

### Offset

```cpp
off_t Offset() const;
```

Returns 0 for a disk, or when there is no state. For a child, returns the
byte offset from the start of the parent disk.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:521`

### Size

```cpp
off_t Size() const;
```

Returns the size in bytes, or 0 when there is no state. A queued resize does
not change this until commit reloads the disk.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:530`

### ContentSize

```cpp
off_t ContentSize() const;
```

Returns `Size()` when the probed Linux type is one of ext2, ext3, ext4, vfat,
fat, msdos, ntfs, ntfs3, iso9660, udf, btrfs, exfat, or xfs. Returns 0
otherwise, including a partition table with no file system and an empty
partition.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:537`

### BlockSize

```cpp
uint32 BlockSize() const;
```

Returns the logical block size from the scan, or 512 when that size was 0 or
there is no state. The scan reads `logical_block_size`, then
`hw_sector_size`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:546`

### PhysicalBlockSize

```cpp
uint32 PhysicalBlockSize() const;
```

Returns `BlockSize()`. No separate physical size is stored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:555`

### Index

```cpp
int32 Index() const;
```

Returns the child's place in its parent's list at the last scan, starting at
0. A disk's index is 0. Returns 0 when there is no state. This is not the
partition number `parted` uses.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:562`

### Status

```cpp
uint32 Status() const;
```

Returns `B_PARTITION_UNRECOGNIZED` when there is no state. Returns
`B_PARTITION_VALID` for a disk, a partition table, or a file system named by
`ContainsFileSystem()`. Returns `B_PARTITION_UNINITIALIZED` when a child has
an empty probed type. Any other probed type, such as swap, is
`B_PARTITION_UNRECOGNIZED`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:569`

### ContainsFileSystem

```cpp
bool ContainsFileSystem() const;
```

Returns true for the same Linux type list as `ContentSize()`. Swap, LUKS,
and an empty type are false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:582`

### ContainsPartitioningSystem

```cpp
bool ContainsPartitioningSystem() const;
```

Returns true when the scan found a partition table on this node. Children of
a table are not themselves tables in this scan.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:589`

### IsDevice

```cpp
bool IsDevice() const;
```

Returns true for a whole disk, including a registered file. Returns false for
a child and for an empty partition.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:596`

### IsReadOnly

```cpp
bool IsReadOnly() const;
```

Returns true when there is no state, when sysfs says the device is read-only,
when the type is iso9660 or udf, or when this node is the boot disk or the
boot partition. Optical drives are marked read-only at scan time.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:603`

### IsMounted

```cpp
bool IsMounted() const;
```

Returns the mounted flag from the last scan or the last successful `Mount()`
or `Unmount()` on this object. It is not a fresh read of `/proc/mounts`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:612`

### IsBusy

```cpp
bool IsBusy() const;
```

Returns false. A queued job and a running `CommitModifications()` do not set
this flag.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:619`

### Flags

```cpp
uint32 Flags() const;
```

ORs `B_PARTITION_IS_DEVICE`, `B_PARTITION_FILE_SYSTEM`,
`B_PARTITION_PARTITIONING_SYSTEM`, `B_PARTITION_READ_ONLY`, and
`B_PARTITION_MOUNTED` from the methods above. `B_PARTITION_BUSY` is never set.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:626`

### Name

```cpp
const char* Name() const;
```

Returns the partition label when the scan stored one. Otherwise a disk
returns its model string, and anything else returns the kernel name (`sda1`,
or the file name). Returns `""` when none of those is set. The pointer is
invalid after the device is reloaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:644`

### ContentName

```cpp
BString ContentName() const;
```

Returns a copy of the file-system label from the scan. The copy is empty when
there is no label or no state.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:659`

### RawContentName

```cpp
const char* RawContentName() const;
```

Returns the file-system label, or `""` when there is none. The pointer is
invalid after the device is reloaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:668`

### Type

```cpp
const char* Type() const;
```

Returns a pretty type string, or `""` when there is no state. A partition
table becomes "GUID Partition Map", "Intel Partition Map", or the raw table
kind. A probed file system becomes its pretty name ("EXT4 File System", and
the other names in the catalog). A disk with neither is "Optical Media",
"File", or "Hard Disk Media". Anything left over is "Unrecognized".

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:677`

### ContentType

```cpp
const char* ContentType() const;
```

Returns the pretty file-system name, or `""` when the probe stored no type.
A partition table's type is not repeated here.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:686`

### ID

```cpp
partition_id ID() const;
```

Returns the id assigned in this process for the path, or -1 when there is no
state. The same path keeps the same id until the process exits. It is not a
kernel device number, and it is not kept across runs.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:695`

### Parameters

```cpp
const char* Parameters() const;
```

Returns `NULL`. There is no parameter string.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:702`

### ContentParameters

```cpp
const char* ContentParameters() const;
```

Returns `NULL`. There is no content-parameter string.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:709`

### GetDiskSystem

```cpp
status_t GetDiskSystem(BDiskSystem* diskSystem) const;
```

Fills `diskSystem` by name. A partition table is looked up by `Type()`.
Anything else is looked up by `ContentType()`, which may be empty.

Returns `B_BAD_VALUE` when `diskSystem` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when the roster has no system of that name, and clears
`diskSystem`. Returns `B_OK` on a match. See `BDiskDeviceRoster::GetDiskSystem()`
for which names exist.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:716`

### GetPath

```cpp
virtual status_t GetPath(BPath* path) const;
```

Copies the device path (`/dev/sda1`, or the registered file's path) into
`path`. Children of a file image share the image path.

Returns `B_BAD_VALUE` when `path` is `NULL`. Returns `B_ENTRY_NOT_FOUND` when
there is no path. Otherwise returns what `BPath::SetTo()` returns. A failure
there unsets `path`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:726`

### GetVolume

```cpp
status_t GetVolume(BVolume* volume) const;
```

`Unset()`s `volume`, then `stat()`s the stored mount point and sets the
volume from `st_dev`.

Returns `B_BAD_VALUE` when `volume` is `NULL`. Returns `B_ENTRY_NOT_FOUND`
when this partition is not mounted or has no mount point. Returns a negated
errno when `stat()` fails. Otherwise returns what `BVolume::SetTo(dev_t)`
returns.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:737`

### GetIcon

```cpp
status_t GetIcon(BBitmap* icon, icon_size which) const;
status_t GetIcon(uint8** _data, size_t* _size, type_code* _type) const;
```

Both return `B_NOT_SUPPORTED`. Neither writes through its pointers. No icon
is loaded.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:752`, `src/kanso/kits/storage/linux/DiskDevice.cpp:759`

### GetMountPoint

```cpp
status_t GetMountPoint(BPath* mountPoint) const;
```

Copies the mount point stored on this object.

Returns `B_BAD_VALUE` when `mountPoint` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when it is not mounted or the point is empty. Otherwise
returns what `BPath::SetTo()` returns.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:766`

### Mount

```cpp
status_t Mount(const char* mountPoint = NULL, uint32 mountFlags = 0, const char* parameters = NULL);
```

Mounts this partition. `mountPoint`, `mountFlags`, and `parameters` are
ignored. The call blocks.

Returns `B_NO_INIT` when there is no state. Returns `B_OK` when the object
already says it is mounted, without looking at the requested point.

Otherwise the catalog mounts it. For a non-root caller and a `/dev/` path
that is not a file, that is a `MOUNT` request to the `kanso-disk` helper,
which mounts at `/run/kanso/volumes/<uid>/<name>` with `MS_NOSUID`,
`MS_NODEV`, and `MS_NOEXEC`. A root caller, or a file image, mounts under
the same volumes directory for the uid in `/run/kanso/active-uid`. iso9660
and udf are mounted read-only. ntfs3 and exfat are tried again read-only
after a failed read-write mount, and that success is still `B_OK`. The
read-only fallback is not told apart from a normal mount.

The boot disk is refused. Swap, LUKS, LVM, and raid are refused. A missing
helper or a missing signed-in user is `EPERM`.

Returns a negated errno on failure. On success it scans again and, when the
same id is still there, copies the mounted flag and mount point. When the id
is gone it still returns `B_OK` and leaves the old flags.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:777`

### Unmount

```cpp
status_t Unmount(uint32 unmountFlags = 0);
```

Unmounts this partition. The call blocks. `B_FORCE_UNMOUNT` (the value 1) is
the only flag that is read. It is passed on only for a root caller, or for a
path that is not a `/dev/` node. The helper path ignores it.

Returns `B_NO_INIT` when there is no state. Returns `B_BAD_VALUE` when the
object is not mounted and has no mount point.

The helper `UMOUNT` request returns success when `/proc/mounts` does not list
the device. The root path syncs first unless forced, retries a busy unmount,
and with force uses `MNT_FORCE` and then `MNT_DETACH`. `/`, `/run/live`, and
the boot disk are refused.

Returns a negated errno on failure and leaves the flags as they were. On
success it clears the mounted flag and the mount point on this object.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:798`

### Device

```cpp
BDiskDevice* Device() const;
```

Returns the `BDiskDevice` this partition belongs to. A `BDiskDevice` returns
itself. An empty partition returns `NULL`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:815`

### Parent

```cpp
BPartition* Parent() const;
```

Returns the parent, or `NULL` for a disk and for an empty partition.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:822`

### ChildAt

```cpp
BPartition* ChildAt(int32 index) const;
```

Returns the child at `index`, or `NULL` when the index is out of range or
there is no state. The device owns the object.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:829`

### CountChildren

```cpp
int32 CountChildren() const;
```

Returns the number of direct children, or 0 when there is no state.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:839`

### CountDescendants

```cpp
int32 CountDescendants() const;
```

Returns the number of children and their children. The partition itself is
not counted. With the current scan that is the same as `CountChildren()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:848`

### FindDescendant

```cpp
BPartition* FindDescendant(partition_id id) const;
```

Returns this partition when its id is `id`, otherwise a child with that id,
or `NULL`. The pointer is owned by the device.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:860`

### GetPartitioningInfo

```cpp
status_t GetPartitioningInfo(BPartitioningInfo* info) const;
```

Clears `info`, stores this partition's id, and when this node has a table
adds each free gap. Gaps start at 1 MiB. On an Intel map they run to the end
of the disk; otherwise they stop 1 MiB short of the end. A gap is kept only
when at least 8 MiB remains after aligning both ends to 1 MiB. The gaps come
from the children on this object, not a new scan.

Returns `B_BAD_VALUE` when `info` is `NULL`. Returns `B_NO_INIT` when there
is no state. Returns `B_OK` when there is no table, with an id and no gaps,
and when the gaps were added.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:873`

### VisitEachChild

```cpp
BPartition* VisitEachChild(BDiskDeviceVisitor* visitor) const;
```

Calls `visitor->Visit(child, level)` on each direct child. `level` is this
partition's depth plus one. A disk is depth 0, so its children are visited
at 1.

Returns `NULL` when `visitor` is `NULL` or every visit returned false.
Returns the child whose visit returned true. Does not visit this partition
itself.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:892`

### VisitEachDescendant

```cpp
virtual BPartition* VisitEachDescendant(BDiskDeviceVisitor* visitor) const;
```

Walks this partition and then its children. On a `BDiskDevice` the first call
is `Visit(BDiskDevice*)`, not `Visit(BPartition*, 0)`. On any other partition
the first call is `Visit(this, level)`. A true return stops the walk.

Returns `NULL` when `visitor` is `NULL` or nothing returned true. Returns the
partition where the visit returned true. The default visitor returns false,
so it walks the whole tree and returns `NULL`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:907`

### CanDefragment

```cpp
bool CanDefragment(bool* whileMounted = NULL) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.
Defragmenting is not implemented.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:916`

### Defragment

```cpp
status_t Defragment() const;
```

Returns `B_NOT_SUPPORTED`. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:925`

### CanRepair

```cpp
bool CanRepair(bool checkOnly, bool* whileMounted = NULL) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.
`checkOnly` is ignored. Repair is not implemented.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:932`

### Repair

```cpp
status_t Repair(bool checkOnly) const;
```

Returns `B_NOT_SUPPORTED`. `checkOnly` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:941`

### CanResize

```cpp
bool CanResize(bool* canResizeContents = NULL, bool* whileMounted = NULL) const;
```

Writes false to `whileMounted` when it is not `NULL`. A mounted partition
cannot be resized. The call can block: the catalog measures ext and NTFS.

Returns true when a resize is allowed. Then `canResizeContents`, when not
`NULL`, is true only for ext2, ext3, ext4, ntfs, and ntfs3. An empty file
system can still return true, with `canResizeContents` false, meaning only
the table entry would move. Any other file system returns false.

Also returns false for a disk, a partition number of 0, a read-only or boot
disk, no media, a parent with no table, a write-protected path, or when
there is not at least 1 MiB of room to grow or shrink inside the 1 MiB grid.
The minimum size used here is at least 8 MiB.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:948`

### GetResizeLimits

```cpp
status_t GetResizeLimits(off_t* minimum, off_t* maximum) const;
```

Writes the minimum and maximum byte sizes from the same rules as
`CanResize()`. Both pointers are required. On failure they are set to 0
before the error returns. The call can block on the file-system measure.

Returns `B_BAD_VALUE` when either pointer is `NULL`. Returns `B_NOT_ALLOWED`
when a resize is not allowed. Returns a negated errno from the measure.
Returns `B_OK` and writes both limits on success.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:963`

### ValidateResize

```cpp
status_t ValidateResize(off_t* size) const;
```

Checks `*size` against `GetResizeLimits()`. When it already equals the
current size, returns `B_OK` and does not change it. Otherwise aligns it
down to 1 MiB, then clamps it into the limits. The call can block.

Returns `B_BAD_VALUE` when `size` is `NULL`. The limits already leave out sizes
below 8 MiB. Returns the error from the limits. On success writes the aligned
size and returns `B_OK`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:972`

### Resize

```cpp
status_t Resize(off_t size);
```

Queues a resize of this child to `size`, after the same alignment as
`ValidateResize()`. The `size` you passed is not modified; the queued size
may differ. `Size()` does not change until commit. Nothing is queued when
the size already matches.

Returns `B_NO_INIT` when the device has not had `PrepareModifications()`.
Returns `B_ERROR` when this partition has no parent state. Returns whatever
`ValidateResize()` returns when that fails. Returns `B_OK` when the job was
queued or the size was unchanged.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:996`

### CanMove

```cpp
bool CanMove() const;
```

Returns false. Moving a partition is not implemented.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1080`

### ValidateMove

```cpp
status_t ValidateMove(off_t* newOffset) const;
```

Returns `B_NOT_SUPPORTED`. `newOffset` is not written.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1087`

### Move

```cpp
status_t Move(off_t newOffset);
```

Returns `B_NOT_SUPPORTED`. `newOffset` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1094`

### CanSetName

```cpp
bool CanSetName() const;
```

Returns true only for a child of a GPT table that is not read-only and whose
path is not write-protected. A disk, an Intel map, and a boot disk return
false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1101`

### ValidateSetName

```cpp
status_t ValidateSetName(BString* name) const;
```

When the name can be set, strips characters below 0x20 and `/`, `"`, and
`:`, and keeps at most 36 characters. The cleaned name is written back.

Returns `B_NOT_ALLOWED` when `CanSetName()` is false. Returns `B_BAD_VALUE`
when `name` is `NULL` or empty after cleaning. Returns `B_OK` otherwise.
Does not need `PrepareModifications()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1115`

### SetName

```cpp
status_t SetName(const char* name);
```

Queues a GPT rename to `name`, using the cleaned string from
`ValidateSetName()`. `Name()` does not change until commit. A `NULL` name is
cleaned as an empty string and then rejected.

Returns `B_NO_INIT` without `PrepareModifications()`. Returns the status from
`ValidateSetName()`, which is `B_NOT_ALLOWED` when the parent is gone. Returns
`B_OK` when the job was queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1129`

### CanSetContentName

```cpp
bool CanSetContentName(bool* whileMounted = NULL) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.
The file-system label is not edited through this method. `Initialize()` is
what passes a label to `mkfs`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1150`

### ValidateSetContentName

```cpp
status_t ValidateSetContentName(BString* name) const;
```

Returns `B_NOT_SUPPORTED`. `name` is not read or written.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1159`

### SetContentName

```cpp
status_t SetContentName(const char* name);
```

Returns `B_NOT_SUPPORTED`. `name` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1166`

### CanSetType

```cpp
bool CanSetType() const;
```

Returns false. The partition type is not changed except by `Initialize()`
and by creating a child.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1173`

### ValidateSetType

```cpp
status_t ValidateSetType(const char* type) const;
```

Returns `B_NOT_SUPPORTED`. `type` is ignored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1180`

### SetType

```cpp
status_t SetType(const char* type);
```

Returns `B_NOT_SUPPORTED`. `type` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1187`

### CanEditParameters

```cpp
bool CanEditParameters() const;
```

Returns false. There is no parameter editor.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1194`

### GetParameterEditor

```cpp
status_t GetParameterEditor(B_PARAMETER_EDITOR_TYPE type, BPartitionParameterEditor** editor);
```

Sets `*editor` to `NULL` when `editor` is not `NULL`, and returns
`B_NOT_SUPPORTED`. `type` is ignored. No editor object is allocated.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1201`

### SetParameters

```cpp
status_t SetParameters(const char* parameters);
```

Returns `B_NOT_SUPPORTED`. `parameters` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1211`

### CanEditContentParameters

```cpp
bool CanEditContentParameters(bool* whileMounted = NULL) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1218`

### SetContentParameters

```cpp
status_t SetContentParameters(const char* parameters);
```

Returns `B_NOT_SUPPORTED`. `parameters` is ignored. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1227`

### GetNextSupportedType

```cpp
status_t GetNextSupportedType(int32* cookie, BString* type) const;
```

Asks the parent for its next child type. A disk has no parent.

Returns `B_ENTRY_NOT_FOUND` when there is no parent. Otherwise returns what
`GetNextSupportedChildType()` returns on the parent.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1234`

### GetNextSupportedChildType

```cpp
status_t GetNextSupportedChildType(int32* cookie, BString* type) const;
```

Lists file systems that can be created, not partition-map names. The order
is the `mkfs` tools that are installed: ext2, ext3, ext4, FAT32 (`vfat`),
and NTFS. `*cookie` starts at 0. Each success writes the pretty name and
adds one to the cookie.

Returns `B_BAD_VALUE` when `cookie` or `type` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when this node has no table, or when the cookie is past
the last tool. Returns `B_OK` with the next pretty name.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1243`

### IsSubSystem

```cpp
bool IsSubSystem(const char* diskSystem) const;
```

Returns false. `diskSystem` is ignored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1266`

### CanInitialize

```cpp
bool CanInitialize(const char* diskSystem) const;
```

Returns true when `diskSystem` names a creatable system, the node has media,
it is not read-only, and the path is not write-protected. A partition map
(GPT or Intel) is allowed only on a whole disk. A file system is allowed
only when this node has no children, so a disk that already has partitions
cannot be formatted in place. An unknown name returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1273`

### ValidateInitialize

```cpp
status_t ValidateInitialize(const char* diskSystem, BString* name, const char* parameters);
```

Checks `CanInitialize(diskSystem)`. When `name` is not `NULL`, strips
characters below 0x20 and `/`, `"`, and `:`, and keeps at most 32 characters.
An empty result is still accepted. `parameters` is ignored.

Returns `B_NOT_ALLOWED` when initialization is not allowed. Returns `B_OK`
otherwise. Does not need `PrepareModifications()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1291`

### Initialize

```cpp
status_t Initialize(const char* diskSystem, const char* name, const char* parameters);
```

Queues a format when `diskSystem` is a file system, or a new partition table
when it is a map. `parameters` is ignored. `name` is stored as given,
including `NULL` as an empty label. It is not passed through
`ValidateInitialize()`, so this method does not clean it and does not reject
an empty name. `mkfs` clips the label later (16 bytes for ext, 11 for FAT,
32 for NTFS). An empty GPT or Intel name is not used as a label; the table
job only selects the map.

The type and children on this object do not change until commit.

Returns `B_NO_INIT` without `PrepareModifications()`. Returns `B_NOT_ALLOWED`
when `CanInitialize()` is false, which includes a name that matches no system.
Returns `B_OK` when the job was queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1303`

### Uninitialize

```cpp
status_t Uninitialize();
```

Returns `B_NOT_SUPPORTED`. Nothing is queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1329`

### CanCreateChild

```cpp
bool CanCreateChild() const;
```

Returns true when this node has a partition table, has media, is not
read-only, and the path is not write-protected.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1336`

### ValidateCreateChild

```cpp
status_t ValidateCreateChild(off_t* start, off_t* size, const char* type, BString* name, const char* parameters) const;
```

Checks that the range `[*start, *start + *size)` sits inside one free gap
from `GetPartitioningInfo()`. Aligns the start up and the end down to 1 MiB
and writes those values back. When `name` is not `NULL`, cleans it the same
way as `ValidateSetName()` (36 characters). An empty name is allowed.
`parameters` is ignored. A `NULL` or empty `type` is allowed and later
becomes `ext4`. Any other type string is accepted here.

Returns `B_BAD_VALUE` when `start` or `size` is `NULL`, or when the range is
not inside a gap. Returns `B_NOT_ALLOWED` when `CanCreateChild()` is false.
Returns `B_DEVICE_FULL` when the aligned length is below 8 MiB. Returns
`B_OK` after writing the aligned start and size.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1345`

### CreateChild

```cpp
status_t CreateChild(off_t start, off_t size, const char* type, const char* name, const char* parameters, BPartition** child = NULL);
```

Queues a new child with the aligned start and size from
`ValidateCreateChild()`. When `child` is not `NULL` it is set to `NULL` and
left there, including on success. No `BPartition` is created. The child shows
up only after commit scans again. A `NULL` name is treated as empty. At
commit, an empty name becomes "Partition", and an empty type becomes `ext4`.

Returns `B_NO_INIT` without `PrepareModifications()`. Returns the status from
`ValidateCreateChild()` when that fails. Returns `B_OK` when the job was
queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1380`

### CanDeleteChild

```cpp
bool CanDeleteChild(int32 index) const;
```

Returns true when the child at `index` exists, this node has a table, the
child is not mounted and not a disk, neither side is read-only, the child's
partition number is greater than 0, and the path is not write-protected.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1408`

### DeleteChild

```cpp
status_t DeleteChild(int32 index);
```

Queues deletion of the child at `index`. The child object stays in the list
until commit scans again.

Returns `B_NO_INIT` without `PrepareModifications()`. Returns `B_NOT_ALLOWED`
when `CanDeleteChild()` is false. Returns `B_OK` when the job was queued.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1424`

### SupportsChildName

```cpp
bool SupportsChildName() const;
```

Returns true when this node has a GPT table. Intel maps return false, which
matches `CanSetName()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1442`
