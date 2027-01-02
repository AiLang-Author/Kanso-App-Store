# BDataPositionIOWrapper

- Header: `<DataPositionIOWrapper.h>`
- Kit: support
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BPositionIO` view of a sequential `BDataIO`. The cursor starts at 0 and
moves forward by the number of bytes this object successfully reads or
writes. It does not ask the target for a position, and it cannot move
backward. The wrapper does not own `io`. The destructor does not delete it.
`io` is not checked for `NULL`.

`Read()` and `Write()` are overridden, so they do not go through
`BPositionIO`'s read-at-current-position path. A positive count advances
the cursor. A 0 or a negative result leaves it where it was.

## Methods

### Constructor

```cpp
BDataPositionIOWrapper(BDataIO* io);
```

Stores `io` and sets the cursor to 0. The destructor does nothing.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:12`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Calls `io->Read` and, when that returns a positive count, adds it to the
cursor. The return is whatever `io->Read` returned, including a short
count, 0, or an error.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:27`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Calls `io->Write` and, when that returns a positive count, adds it to the
cursor. The return is whatever `io->Write` returned.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:38`

### ReadAt

```cpp
virtual ssize_t ReadAt(off_t position, void* buffer, size_t size);
```

If `position` is the current cursor, calls `Read()`. Any other position
returns `B_NOT_SUPPORTED` and does not read.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:49`

### WriteAt

```cpp
virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size);
```

If `position` is the current cursor, calls `Write()`. Any other position
returns `B_NOT_SUPPORTED` and does not write.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:59`

### Seek

```cpp
virtual off_t Seek(off_t position, uint32 seekMode);
```

Does not move the cursor. `SEEK_CUR` with `position == 0`, and `SEEK_SET`
with `position` equal to the cursor, return `B_OK`. `B_OK` is 0, so the
return is 0 and not the cursor. After the first byte, a successful seek
reports offset 0 while `Position()` still reports the real cursor.
`SEEK_END`, a non-zero `SEEK_CUR`, and a `SEEK_SET` to any other offset
return `B_NOT_SUPPORTED`. Any other `seekMode` returns `B_BAD_VALUE`.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:70`

### Position

```cpp
virtual off_t Position() const;
```

Returns the cursor. It starts at 0 and changes only in `Read()` and
`Write()` when the target returns a positive count.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:86`

### SetSize

```cpp
virtual status_t SetSize(off_t size);
```

Returns `B_OK` when `size` equals the cursor, and `B_NOT_SUPPORTED`
otherwise. It does not call the target and does not change the cursor. The
`B_OK` case is not a resize.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:93`

### GetSize

```cpp
virtual status_t GetSize(off_t* size) const;
```

Returns `B_NOT_SUPPORTED` and does not write `*size`. A `NULL` `size` is
not touched, so it does not crash and it does not return `B_BAD_VALUE`.
The base `BPositionIO::GetSize()` would seek to the end. This override
does not.

Source: `src/kanso/kits/support/DataPositionIOWrapper.cpp:100`
