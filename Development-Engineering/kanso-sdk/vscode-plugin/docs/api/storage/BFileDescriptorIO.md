# BFileDescriptorIO

- Header: `<FileDescriptorIO.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BPositionIO` over one POSIX file descriptor, without `SetTo()`. The object
does not duplicate the descriptor. `Read()`, `Write()`, `Seek()`, and
`Position()` share its offset. `ReadAt()` and `WriteAt()` use `pread` and
`pwrite` and leave the offset alone. A negative return is a negated errno.
There is no lock around the calls.

## Methods

### Constructor

```cpp
BFileDescriptorIO(int fd, bool takeOverOwnership = false);
```

Stores `fd`. When `takeOverOwnership` is true, the destructor closes it,
including when `fd` is negative. When it is false, the caller closes it and
this object must not outlive the descriptor. There is no later call to take
or drop ownership.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:15`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Reads up to `size` bytes at the current offset and moves the offset.
Returns the count from `read`, or a negated errno. `buffer` is not checked.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:31`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Writes up to `size` bytes at the current offset and moves the offset.
Returns the count from `write`, or a negated errno. `buffer` is not checked.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:38`

### ReadAt

```cpp
virtual ssize_t ReadAt(off_t position, void* buffer, size_t size);
```

Reads up to `size` bytes at `position` without moving the offset. Returns
the count from `pread`, or a negated errno.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:47`

### WriteAt

```cpp
virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size);
```

Writes up to `size` bytes at `position` without moving the offset. Returns
the count from `pwrite`, or a negated errno.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:54`

### Seek

```cpp
virtual off_t Seek(off_t position, uint32 seekMode);
```

Passes `position` and `seekMode` to `lseek`. Returns the new offset, or a
negated errno. `SEEK_SET`, `SEEK_CUR`, and `SEEK_END` are the modes that
succeed.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:63`

### Position

```cpp
virtual off_t Position() const;
```

Returns `lseek(fd, 0, SEEK_CUR)`. That does not move a valid descriptor.
Returns a negated errno when `lseek` fails.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:70`

### SetSize

```cpp
virtual status_t SetSize(off_t size);
```

Sets the size with `ftruncate` and leaves the offset where it was. Returns
`B_OK`, or a negated errno.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:79`

### GetSize

```cpp
virtual status_t GetSize(off_t* size) const;
```

Writes `st_size` from `fstat` to `size`. `size` is not checked. On a block
device that value is often 0. Returns `B_OK`, or a negated errno from
`fstat`.

Source: `src/kanso/kits/storage/FileDescriptorIO.cpp:86`
