# BFileIO

- Header: `<FileIO.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BPositionIO` over a `FILE`. The object does not duplicate the stream.
`ReadAt()` and `WriteAt()` move the stream and then seek back, so they are
not safe at the same time as another use of the same `FILE` or of this
object. `SetSize()` does not change the file. A `NULL` `FILE` is not checked.

## Methods

### Constructor

```cpp
BFileIO(FILE* file, bool takeOverOwnership = false);
```

Stores `file`. When `takeOverOwnership` is true, the destructor calls
`fclose` if `file` is not `NULL`. When it is false, the caller closes the
stream and this object must not outlive it. A failed `fclose` is ignored.

Source: `src/kanso/kits/storage/FileIO.cpp:13`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Clears `errno` and calls `fread`. Returns the byte count `fread` returned.
That count is 0 both at end of file and when `fread` fails, and a short
count is returned as success. `ferror` is not checked, so a read error is
not returned as a status.

Source: `src/kanso/kits/storage/FileIO.cpp:29`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Clears `errno` and calls `fwrite`. Returns the byte count `fwrite` returned.
A failure that writes nothing returns 0, the same as a zero-length write.
`ferror` is not checked.

Source: `src/kanso/kits/storage/FileIO.cpp:37`

### ReadAt

```cpp
virtual ssize_t ReadAt(off_t position, void* buffer, size_t size);
```

Seeks to `position`, reads with `Read()`, then seeks back to the old offset.
Returns a negated errno when the first seek fails. Returns whatever `Read()`
returns after that. When the seek back fails, that error is ignored and the
stream is left away from the old offset.

Source: `src/kanso/kits/storage/FileIO.cpp:46`

### WriteAt

```cpp
virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size);
```

Seeks to `position`, writes with `Write()`, then seeks back. Returns a
negated errno when the first seek fails, otherwise whatever `Write()`
returns. A failed seek back is ignored.

Source: `src/kanso/kits/storage/FileIO.cpp:64`

### Seek

```cpp
virtual off_t Seek(off_t position, uint32 seekMode);
```

Calls `fseeko` with `position` and `seekMode`, then returns `Position()`.
`SEEK_SET`, `SEEK_CUR`, and `SEEK_END` are the modes `fseeko` accepts.
Returns a negated errno when `fseeko` fails.

Source: `src/kanso/kits/storage/FileIO.cpp:83`

### Position

```cpp
virtual off_t Position() const;
```

Returns `ftello`, or a negated errno when that fails.

Source: `src/kanso/kits/storage/FileIO.cpp:93`

### SetSize

```cpp
virtual status_t SetSize(off_t size);
```

Returns `B_UNSUPPORTED`. `size` is ignored. The stream and the file are not
changed. This is `B_UNSUPPORTED`, not `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/storage/FileIO.cpp:101`

### GetSize

```cpp
virtual status_t GetSize(off_t* size) const;
```

Seeks to the end, then seeks back to the old offset, and writes the end
offset to `size`. `size` is not checked. Returns a negated errno when either
seek fails. On the second failure the stream can be left at the end. Returns
`B_OK` after writing the size.

Source: `src/kanso/kits/storage/FileIO.cpp:108`
