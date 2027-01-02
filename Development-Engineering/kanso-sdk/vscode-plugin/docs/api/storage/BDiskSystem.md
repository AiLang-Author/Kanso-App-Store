# BDiskSystem

- Header: `<DiskSystem.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A file system or a partition map that this process can create. A default
object is empty. `BDiskDeviceRoster` fills one from the `mkfs` and `parted`
programs it finds. The name pointers belong to the object and die when it
changes or is destroyed. Which flags are true is fixed by that roster fill:
file systems that have `mkfs` can initialize, carry a content name, and
write; GPT and Intel maps can initialize, create and delete children, set a
partition name, and write. Nothing here defragments, repairs, resizes, or
moves.

`BPartition::CanResize()` can still be true for a GPT child. This object's
resize methods do not say so. `BPartition::CanSetContentName()` is always
false even when `SupportsContentName()` is true. The label is applied by
`BPartition::Initialize()`, not by a content-name call.

## Methods

### Constructor

```cpp
BDiskSystem();
BDiskSystem(const BDiskSystem& other);
```

The empty constructor leaves `InitCheck()` at `B_NO_INIT` and every support
flag false. The names are empty strings. The copy constructor copies the
status, names, and flags from `other`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1690`, `src/kanso/kits/storage/linux/DiskDevice.cpp:1704`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns `B_OK` after the roster has filled this object. Returns `B_NO_INIT`
for a default object and after a lookup that did not match.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1718`

### Name

```cpp
const char* Name() const;
```

Returns the system name, such as `ext4` or `GPT Partition Map`. An empty
object returns `""`, not `NULL`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1725`

### ShortName

```cpp
const char* ShortName() const;
```

Returns the short name, such as `ext4`, `vfat`, `gpt`, or `msdos`. An empty
object returns `""`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1732`

### PrettyName

```cpp
const char* PrettyName() const;
```

Returns the name shown to people, such as `EXT4 File System` or
`GUID Partition Map`. An empty object returns `""`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1739`

### SupportsDefragmenting

```cpp
bool SupportsDefragmenting(bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1746`

### SupportsRepairing

```cpp
bool SupportsRepairing(bool checkOnly, bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.
`checkOnly` is ignored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1754`

### SupportsResizing

```cpp
bool SupportsResizing(bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.
This does not look at `BPartition::CanResize()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1764`

### SupportsResizingChild

```cpp
bool SupportsResizingChild() const;
```

Returns false. A GPT child can still report `CanResize()` true.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1773`

### SupportsMoving

```cpp
bool SupportsMoving(bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1780`

### SupportsMovingChild

```cpp
bool SupportsMovingChild() const;
```

Returns false. Moving a child is not implemented.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1789`

### SupportsName

```cpp
bool SupportsName() const;
```

Returns true for a GPT or Intel map filled by the roster. Returns false for
a file system and for an empty object. This is the same flag as
`SupportsSettingName()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1796`

### SupportsContentName

```cpp
bool SupportsContentName() const;
```

Returns true for a file system the roster filled from an installed `mkfs`.
Returns false for a partition map and for an empty object.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1803`

### SupportsSettingName

```cpp
bool SupportsSettingName() const;
```

Returns the same flag as `SupportsName()`. `BPartition::CanSetName()` is
still false on an Intel child; only GPT children accept `SetName()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1810`

### SupportsSettingContentName

```cpp
bool SupportsSettingContentName(bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`. Returns the same flag
as `SupportsContentName()`. `BPartition::CanSetContentName()` does not use
this flag and returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1816`

### SupportsSettingType

```cpp
bool SupportsSettingType() const;
```

Returns false. The type is chosen by initializing or by creating a child.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1825`

### SupportsSettingParameters

```cpp
bool SupportsSettingParameters() const;
```

Returns false. Parameter strings are not stored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1833`

### SupportsSettingContentParameters

```cpp
bool SupportsSettingContentParameters(bool* whileMounted) const;
```

Writes false to `whileMounted` when it is not `NULL`, and returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1840`

### SupportsCreatingChild

```cpp
bool SupportsCreatingChild() const;
```

Returns true for a GPT or Intel map filled by the roster. Returns false for
a file system and for an empty object. The partition must also pass
`BPartition::CanCreateChild()`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1849`

### SupportsDeletingChild

```cpp
bool SupportsDeletingChild() const;
```

Returns true for a GPT or Intel map filled by the roster. Returns false
otherwise.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1856`

### SupportsInitializing

```cpp
bool SupportsInitializing() const;
```

Returns true for every system the roster fills, both file systems with
`mkfs` and maps with `parted`. Returns false for an empty object.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1863`

### SupportsWriting

```cpp
bool SupportsWriting() const;
```

Returns true for every system the roster fills. Returns false for an empty
object. The boot disk is still refused when a job runs.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1870`

### GetTypeForContentType

```cpp
status_t GetTypeForContentType(const char* contentType, BString* type) const;
```

Returns `B_NOT_SUPPORTED`. `contentType` and `type` are not read, and `type`
is not written.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1877`

### IsPartitioningSystem

```cpp
bool IsPartitioningSystem() const;
```

Returns true when `InitCheck()` is `B_OK` and this is not a file system.
That is the GPT and Intel entries. An empty object returns false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1884`

### IsFileSystem

```cpp
bool IsFileSystem() const;
```

Returns true when `InitCheck()` is `B_OK` and the roster marked this as a
file system. An empty object and a partition map return false.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1891`
