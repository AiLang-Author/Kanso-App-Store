# BFdIO

- Header: `<FdIO.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BPositionIO` over one POSIX file descriptor. The object does not duplicate
the descriptor. `Read()`, `Write()`, `Seek()`, and `Position()` share its
offset with every other user. `ReadAt()` and `WriteAt()` use `pread` and
`pwrite` and leave the offset alone. A negative return is a negated errno.
The descriptor is not locked.

## Methods

### Constructor

```cpp
BFdIO();
BFdIO(int fd, bool keepFd);
```

The empty constructor stores descriptor -1 and does not own it. The other
stores `fd` as given. When `keepFd` is true, `Unset()` and the destructor
close it. When `keepFd` is false, the caller keeps it and must close it,
including after this object is gone.

Source: `src/kanso/kits/storage/FdIO.cpp:15`, `src/kanso/kits/storage/FdIO.cpp:24`

### SetTo

```cpp
void SetTo(int fd, bool keepFd);
```

Closes the previous descriptor when this object owned it and it was
non-negative, then stores `fd` and `keepFd`. Passing the same owned
descriptor closes it and then uses that closed number.

Source: `src/kanso/kits/storage/FdIO.cpp:40`

### Unset

```cpp
void Unset();
```

Closes the descriptor when this object owns it and it is non-negative, then
stores -1 and does not own it. A descriptor the caller kept is not closed.

Source: `src/kanso/kits/storage/FdIO.cpp:50`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Reads up to `size` bytes at the current offset and moves the offset forward.
Returns the count from `read`, or a negated errno. `buffer` is not checked.

Source: `src/kanso/kits/storage/FdIO.cpp:61`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Writes up to `size` bytes at the current offset and moves the offset
forward. Returns the count from `write`, or a negated errno. `buffer` is not
checked.

Source: `src/kanso/kits/storage/FdIO.cpp:70`

### ReadAt

```cpp
virtual ssize_t ReadAt(off_t position, void* buffer, size_t size);
```

Reads up to `size` bytes at `position` without moving the descriptor's
offset. Returns the count from `pread`, or a negated errno.

Source: `src/kanso/kits/storage/FdIO.cpp:77`

### WriteAt

```cpp
virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size);
```

Writes up to `size` bytes at `position` without moving the descriptor's
offset. Returns the count from `pwrite`, or a negated errno.

Source: `src/kanso/kits/storage/FdIO.cpp:85`

### Seek

```cpp
virtual off_t Seek(off_t position, uint32 seekMode);
```

Passes `position` and `seekMode` to `lseek` unchanged. Returns the new offset, or a
negated errno.

Source: `src/kanso/kits/storage/FdIO.cpp:93`

### Position

```cpp
virtual off_t Position() const;
```

Returns `Seek(0, SEEK_CUR)`: the current offset, or a negated errno. That
seek does not move a valid descriptor.

Source: `src/kanso/kits/storage/FdIO.cpp:101`

### SetSize

```cpp
virtual status_t SetSize(off_t size);
```

Sets the size with `ftruncate`. The offset is left where it was. Returns
`B_OK`, or a negated errno. Growing a regular file is allowed by
`ftruncate`.

Source: `src/kanso/kits/storage/FdIO.cpp:108`

### GetSize

```cpp
virtual status_t GetSize(off_t* _size) const;
```

Writes `st_size` from `fstat` to `_size`. `_size` is not checked. For a
block device `st_size` is often 0; this method does not ask the disk for its
size. Returns `B_OK`, or a negated errno from `fstat`.

Source: `src/kanso/kits/storage/FdIO.cpp:115`
