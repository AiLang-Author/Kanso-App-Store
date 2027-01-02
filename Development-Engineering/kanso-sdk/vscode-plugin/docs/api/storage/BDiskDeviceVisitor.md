# BDiskDeviceVisitor

- Header: `<DiskDeviceVisitor.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base for a walk over disks and partitions. `BDiskDeviceRoster` and
`BPartition` call `Visit` and stop when it returns true. The base returns
false, so a walk that uses it unchanged visits everything and finds nothing.
Subclass it and return true for the node you want. The nodes are owned by
the `BDiskDevice` that holds them. Do not keep a pointer from a visit that
used a temporary device.

## Methods

### Constructor

```cpp
BDiskDeviceVisitor();
```

Does nothing. Both `Visit` methods stay the ones that return false until a
subclass overrides them.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2149`

### Visit

```cpp
virtual bool Visit(BDiskDevice* device);
virtual bool Visit(BPartition* partition, int32 level);
```

The disk form is what a walk calls for a `BDiskDevice`, instead of the
partition form at level 0. The partition form is used for every other node.
`level` is 0 for a partition that has no parent and increases by one for
each step down. A disk's children are level 1.

Both base methods ignore their arguments and return false, which means
"keep walking". Return true to stop. The walker then returns that partition.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2160`, `src/kanso/kits/storage/linux/DiskDevice.cpp:2167`
