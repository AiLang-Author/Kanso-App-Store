# BPartitioningInfo

- Header: `<PartitioningInfo.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A list of byte ranges that are free for a new child. `BPartition::GetPartitioningInfo()`
fills one from the partition's current children. You can also build a list
with `SetTo()` and cut pieces out with `ExcludeOccupiedSpace()`. The object
owns the range array. Copying is not allowed.

## Methods

### Constructor

```cpp
BPartitioningInfo();
```

Starts with partition id -1 and no ranges.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1953`

### SetTo

```cpp
status_t SetTo(off_t offset, off_t size);
```

Drops whatever was stored, including the partition id, and keeps one range
of `offset` and `size`. `offset` is not checked. A size of 0 is stored.

Returns `B_BAD_VALUE` when `size` is negative, and leaves the object empty.
Returns `B_OK` after the range is stored.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1970`

### Unset

```cpp
void Unset();
```

Deletes the ranges, sets the count to 0, and sets the partition id to -1.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1981`

### ExcludeOccupiedSpace

```cpp
status_t ExcludeOccupiedSpace(off_t offset, off_t size);
```

Cuts the half-open range `[offset, offset + size)` out of every stored
range. A stored range that only touches that edge is kept whole. A range
that overlaps is split into the pieces that stick out. The pieces stay in
the old order and are not merged when they meet. The partition id is not
changed.

Returns `B_OK` when `size` is less than or equal to 0, and changes nothing.
Returns `B_OK` after the cut. A failed allocation throws `std::bad_alloc`;
it is not turned into `B_NO_MEMORY`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:1992`

### PartitionID

```cpp
partition_id PartitionID() const;
```

Returns the id stored by `BPartition::GetPartitioningInfo()`, or -1 after
the constructor, `SetTo()`, or `Unset()`. `SetTo()` clears the id.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2031`

### GetPartitionableSpaceAt

```cpp
status_t GetPartitionableSpaceAt(int32 index, off_t* offset, off_t* size) const;
```

Writes the free range at `index`.

Returns `B_BAD_VALUE` when `offset` or `size` is `NULL`. Returns
`B_ENTRY_NOT_FOUND` when `index` is negative or past the last range. Returns
`B_OK` after writing both values.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2038`

### CountPartitionableSpaces

```cpp
int32 CountPartitionableSpaces() const;
```

Returns how many free ranges are stored, or 0 when the object is empty.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2052`

### PrintToStream

```cpp
void PrintToStream() const;
```

Prints the partition id, the range count, and each `offset + size` to
stdout. There is no other output.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2059`
