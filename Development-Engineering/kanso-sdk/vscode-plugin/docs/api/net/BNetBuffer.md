# BNetBuffer

- Header: `<NetBuffer.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A byte queue for `BNetEndpoint`. `Append*` adds at the end. `Remove*` takes
bytes from the front and advances the read position. `Data()` and `Size()`
are the bytes not yet removed. `BytesRemaining()` is free space after the
end, not `Size()`.

Integers wider than one byte are stored big-endian and converted back on
remove. `float` and `double` are copied as host bytes and are not swapped.
A remove that asks for more bytes than `Size()` still consumes what is there,
copies that prefix, and returns `B_BUFFER_OVERFLOW`.

## Methods

### Constructor

```cpp
BNetBuffer(size_t size = 0);
BNetBuffer(const BNetBuffer& buffer);
BNetBuffer(BMessage* archive);
```

`size` is the initial capacity. `Size()` starts at 0. `InitCheck()` is
`B_NO_INIT` when the buffer cannot be allocated, and `B_OK` when it can.

The copy allocates a new buffer and copies the other buffer's bytes and
positions. `GetImpl()` of the source is not checked. A source whose
implementation pointer is `NULL` is not a valid copy.

`archive` is not checked for `NULL`. It looks for a raw `"buffer"` field,
allocates that many bytes, and writes them in. When the field is missing,
`fImpl` is never set. The destructor then deletes that uninitialized pointer.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:21`, `src/kanso/kits/network/libnetapi/NetBuffer.cpp:37`, `src/kanso/kits/network/libnetapi/NetBuffer.cpp:47`

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = true) const;
```

Returns `B_NO_INIT` when this buffer is not initialized. Otherwise adds a raw
`"buffer"` field of `Data()` for `BytesRemaining()` bytes, which is the free
capacity, not `Size()`. A full buffer archives no payload. An empty buffer
with spare capacity archives uninitialized bytes. It does not call
`BArchivable::Archive`, so there is no `"class"` field. `deep` is ignored.
`into` is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:82`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* archive);
```

Returns `NULL` unless `archive` contains the class name `BNetBuffer` and the
constructed buffer's `InitCheck()` is `B_OK`. The caller deletes a non-NULL
return. `Archive()` does not write the class name, so this returns `NULL`
for a message that only `Archive()` filled.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:95`

### InitCheck

```cpp
status_t InitCheck();
```

Returns the stored status, `B_OK` or `B_NO_INIT`, or the write error stored
by the archive constructor when that write failed.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:114`

### AppendInt8

```cpp
status_t AppendInt8(int8 data);
```

Appends one byte. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:121`

### AppendUint8

```cpp
status_t AppendUint8(uint8 data);
```

Appends one byte. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:127`

### AppendInt16

```cpp
status_t AppendInt16(int16 data);
```

Appends `data` as a big-endian int16. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:135`

### AppendUint16

```cpp
status_t AppendUint16(uint16 data);
```

Appends `data` as a big-endian uint16. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:143`

### AppendInt32

```cpp
status_t AppendInt32(int32 data);
```

Appends `data` as a big-endian int32. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:151`

### AppendUint32

```cpp
status_t AppendUint32(uint32 data);
```

Appends `data` as a big-endian uint32. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:159`

### AppendFloat

```cpp
status_t AppendFloat(float data);
```

Appends the host bytes of `data`. They are not byte-swapped. Returns what
`AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:167`

### AppendDouble

```cpp
status_t AppendDouble(double data);
```

Appends the host bytes of `data`. They are not byte-swapped. Returns what
`AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:174`

### AppendString

```cpp
status_t AppendString(const char* data);
```

Appends `strlen(data) + 1` bytes, including the NUL. `data` is not checked
for `NULL`. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:181`

### AppendData

```cpp
status_t AppendData(const void* data, size_t size);
```

Writes `size` bytes at the end, growing the allocation when it has to.
Returns `B_NO_INIT` when this buffer is not initialized, the error from the
grow, `B_OK` when every byte was written, or `B_ERROR` when the write was
short. `data` is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:188`

### AppendMessage

```cpp
status_t AppendMessage(const BMessage& data);
```

Flattens `data` and appends those bytes. A negative `FlattenedSize()` is
returned as that status. A size of 0 returns `B_ERROR`. A failed `Flatten`
returns `B_OK` and appends nothing.

A flatten of at most 2048 bytes is appended from a stack buffer. A larger
flatten is written to the heap, then `AppendData` is called on the address
of the local pointer, not on the heap bytes. It reads `dataSize` bytes from
that stack slot.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:203`

### AppendInt64

```cpp
status_t AppendInt64(int64 data);
```

Appends `data` as a big-endian int64. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:236`

### AppendUint64

```cpp
status_t AppendUint64(uint64 data);
```

Appends `data` as a big-endian uint64. Returns what `AppendData()` returns.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:244`

### RemoveInt8

```cpp
status_t RemoveInt8(int8& data);
```

Removes one byte into `data`. A short buffer returns `B_BUFFER_OVERFLOW`
after consuming what was there.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:252`

### RemoveUint8

```cpp
status_t RemoveUint8(uint8& data);
```

Removes one byte into `data`. A short buffer returns `B_BUFFER_OVERFLOW`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:259`

### RemoveInt16

```cpp
status_t RemoveInt16(int16& data);
```

Removes a big-endian int16 and stores the host value in `data`. On a short
read, `data` is not written and the status is `B_BUFFER_OVERFLOW`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:267`

### RemoveUint16

```cpp
status_t RemoveUint16(uint16& data);
```

Removes a big-endian uint16 and stores the host value in `data`. On a short
read, `data` is not written.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:281`

### RemoveInt32

```cpp
status_t RemoveInt32(int32& data);
```

Removes a big-endian int32 and stores the host value in `data`. On a short
read, `data` is not written.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:295`

### RemoveUint32

```cpp
status_t RemoveUint32(uint32& data);
```

Removes a big-endian uint32 and stores the host value in `data`. On a short
read, `data` is not written.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:309`

### RemoveFloat

```cpp
status_t RemoveFloat(float& data);
```

Copies the next host bytes into `data`. They are not byte-swapped. A short
read returns `B_BUFFER_OVERFLOW` and may have written a prefix into `data`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:322`

### RemoveDouble

```cpp
status_t RemoveDouble(double& data);
```

Copies the next host bytes into `data`. They are not byte-swapped. A short
read returns `B_BUFFER_OVERFLOW`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:329`

### RemoveString

```cpp
status_t RemoveString(char* data, size_t size);
```

Copies `size` bytes into `data`. It does not search for a NUL, including one
that `AppendString()` wrote. A short read returns `B_BUFFER_OVERFLOW`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:336`

### RemoveData

```cpp
status_t RemoveData(void* data, size_t size);
```

Copies up to `size` bytes from the front into `data` and advances past them.
Returns `B_NO_INIT` when this buffer is not initialized, `B_OK` when `size`
bytes were copied, or `B_BUFFER_OVERFLOW` when fewer were left. Those fewer
bytes are still consumed. `data` is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:345`

### RemoveMessage

```cpp
status_t RemoveMessage(BMessage& data);
```

Returns `B_NO_INIT` when this buffer is not initialized. It then reads an
int32 at `Data()` and returns `B_ERROR` unless that int32 is
`B_MESSAGE_TYPE` (`'MSGG'`). It does not check `Size()` first. A flattened
`BMessage` starts with `'1FMH'`, not `'MSGG'`, so a message written by
`AppendMessage()` makes this return `B_ERROR` and leaves the buffer
unchanged.

When the int32 does match, the next int32 is taken as a byte count.
`RemoveData` then copies that many bytes from the start of the data, which
includes those two int32s, and `Unflatten` is called on that copy.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:358`

### RemoveInt64

```cpp
status_t RemoveInt64(int64& data);
```

Removes a big-endian int64 and stores the host value in `data`. On a short
read, `data` is not written.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:384`

### RemoveUint64

```cpp
status_t RemoveUint64(uint64& data);
```

Removes a big-endian uint64 and stores the host value in `data`. On a short
read, `data` is not written.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:398`

### Data

```cpp
unsigned char* Data() const;
```

Returns the first byte not yet removed, or `NULL` when `InitCheck()` is not
`B_OK`. The pointer is invalidated by a later append that grows the buffer,
by a remove, and by destruction.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:412`

### Size

```cpp
size_t Size() const;
```

Returns how many bytes have been appended and not yet removed, or 0 when
`InitCheck()` is not `B_OK`.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:422`

### BytesRemaining

```cpp
size_t BytesRemaining() const;
```

Returns the free capacity after the last appended byte, or 0 when
`InitCheck()` is not `B_OK`. It is not the unread size. `Archive()` uses
this count as the payload length.

Source: `src/kanso/kits/network/libnetapi/NetBuffer.cpp:432`

### GetImpl

```cpp
DynamicBuffer* GetImpl() const;
```

Returns the internal buffer pointer. It is `NULL` when allocation failed.
The archive constructor can leave it uninitialized when `"buffer"` is
missing. Do not delete it. The `BNetBuffer` destructor does.

Source: `src/kanso/libs/include/kanso/net/NetBuffer.h:88`
