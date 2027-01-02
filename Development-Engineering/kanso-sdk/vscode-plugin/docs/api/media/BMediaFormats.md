# BMediaFormats

- Header: `<MediaFormats.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Looks up `media_format` values and family descriptions in one
process-wide list. The list is filled from `FormatManager` after
`AddOnManager::RegisterAddOns()`. These methods do not send the media
server's file-type or format-description codes.

`GetCodeFor()`, `GetFormatFor()`, and the three static helpers lock
that list themselves. `RewindFormats()` and `GetNextFormat()` require
the caller to hold it on this thread. `Lock()` and `Unlock()` are that
lock.

## Methods

### Constructor

```cpp
BMediaFormats();
```

Sets this object's iterator index to 0. It does not build or refresh
the process-wide list. `InitCheck()` is the locker's status, not a
result of this constructor.

Source: `src/kanso/kits/media/MediaFormats.cpp:423`

### Destructor

```cpp
virtual ~BMediaFormats();
```

Does nothing. The body is empty. The process-wide list and its lock
stay in place.

Source: `src/kanso/kits/media/MediaFormats.cpp:430`

### InitCheck

```cpp
status_t InitCheck();
```

Returns `sLock.InitCheck()`. It is not const. It does not look at the
format list.

Source: `src/kanso/kits/media/MediaFormats.cpp:436`

### MakeFormatFor

```cpp
status_t MakeFormatFor(const media_format_description* descriptions, int32 descriptionCount, media_format* _inOutFormat, uint32 flags = 0, void* _reserved = 0);
status_t MakeFormatFor(const media_format_description& description, const media_format& inFormat, media_format* _outFormat);
```

The description-and-format overload copies `inFormat` into `*_outFormat`
with no `NULL` check, then calls the array overload with that one
description, count 1, and the default `flags` and `_reserved`.

The array overload passes the caller's format through to
`FormatManager::MakeFormatFor`. `flags` and `_reserved` are not read.
`B_EXCLUSIVE`, `B_NO_MERGE`, and `B_SET_DEFAULT` have no effect.

Raw audio and raw video are inserted as they are, with no new encoding
id. Encoded audio, encoded video, and multistream with a zero encoding
(or a zero multistream format) write the current next-id counter into
that field and advance the counter. A nonzero encoding is left unchanged
and the counter does not advance; the function prints `UNIMPLEMENTED`
and still continues. Any other `media_type` returns `B_OK` immediately
and inserts nothing.

For the types that continue, it inserts one row per description into
the format manager's list. The row's id is the next-id counter from
before the switch, so a freshly assigned encoding matches that id, and
a preexisting encoding does not. A failed allocation or a failed insert
returns `B_NO_MEMORY` and stops. `descriptions` is indexed with no
`NULL` check when `descriptionCount` is greater than 0.

Source: `src/kanso/kits/media/MediaFormats.cpp:620`, `src/kanso/kits/media/MediaFormats.cpp:635`

### GetFormatFor

```cpp
status_t GetFormatFor(const media_format_description& description, media_format* _outFormat);
```

Locks the process-wide list, refreshes it, and binary-searches
descriptions. A miss calls `Clear()` on `_outFormat`, which zeroes that
struct, and returns `B_MEDIA_BAD_FORMAT`. A hit copies the stored
`media_format` into `_outFormat` and returns `B_OK`. `_outFormat` is
not checked for `NULL` on either path. A failed refresh returns that
status and does not write `_outFormat`.

Source: `src/kanso/kits/media/MediaFormats.cpp:469`

### GetCodeFor

```cpp
status_t GetCodeFor(const media_format& format, media_format_family family, media_format_description* _outDescription);
```

Locks the list, refreshes it, and scans from the end. A row matches
when its family equals `family` and its format matches `format`. The
first match copies that description into `_outDescription` and returns
`B_OK`. `_outDescription` is not checked for `NULL`. No match returns
`B_MEDIA_BAD_FORMAT` and does not write the pointer. A failed refresh
returns that status.

Source: `src/kanso/kits/media/MediaFormats.cpp:443`

### RewindFormats

```cpp
status_t RewindFormats();
```

Returns `B_NOT_ALLOWED` unless `Lock()` is held by this thread. Otherwise
sets this object's iterator index to 0 and returns `B_OK`. It does not
refresh the list. The next `GetNextFormat()` does, because the index
is 0.

Source: `src/kanso/kits/media/MediaFormats.cpp:568`

### GetNextFormat

```cpp
status_t GetNextFormat(media_format* _outFormat, media_format_description* _outDescription);
```

Returns `B_NOT_ALLOWED` unless `Lock()` is held by this thread. When
the iterator index is 0 it refreshes the list and returns the refresh
error on failure. It then takes the row at the current index and
increments the index. A missing row returns `B_BAD_INDEX`. The index
has already moved, so a later call does not refresh again.

A row that exists returns `B_OK` and does not write `_outFormat` or
`_outDescription`.

Source: `src/kanso/kits/media/MediaFormats.cpp:581`

### Lock

```cpp
bool Lock();
```

Returns `sLock.Lock()`. The locker is the process-wide one, shared by
every `BMediaFormats` in the team. `GetCodeFor()` and `GetFormatFor()`
lock it themselves, so holding this across those calls nests. The
default `BLocker` is recursive.

Source: `src/kanso/kits/media/MediaFormats.cpp:606`

### Unlock

```cpp
void Unlock();
```

Calls `sLock.Unlock()` with no check that this thread holds the lock.
`BLocker::Unlock()` prints a warning to stderr when the locker is not
held and still decrements its recursive count.

Source: `src/kanso/kits/media/MediaFormats.cpp:613`

### GetBeOSFormatFor

```cpp
static status_t GetBeOSFormatFor(uint32 fourcc, media_format* _outFormat, media_type type = B_MEDIA_UNKNOWN_TYPE);
```

Builds a `B_BEOS_FORMAT_FAMILY` description whose format is `fourcc`,
then calls `GetFormatFor()`. A failed lookup returns that status. When
`type` is not `B_MEDIA_UNKNOWN_TYPE` and it differs from
`_outFormat->type`, returns `B_BAD_TYPE`. Otherwise returns `B_OK`.

Source: `src/kanso/kits/media/MediaFormats.cpp:503`

### GetAVIFormatFor

```cpp
static status_t GetAVIFormatFor(uint32 fourcc, media_format* _outFormat, media_type type = B_MEDIA_UNKNOWN_TYPE);
```

Prints `UNIMPLEMENTED` and then does the lookup. It builds a
`B_AVI_FORMAT_FAMILY` description whose codec is `fourcc`, calls
`GetFormatFor()`, and applies the same `type` check as
`GetBeOSFormatFor()`. The print is not a stub. The return is the
lookup's status, `B_BAD_TYPE`, or `B_OK`.

Source: `src/kanso/kits/media/MediaFormats.cpp:524`

### GetQuicktimeFormatFor

```cpp
static status_t GetQuicktimeFormatFor(uint32 vendor, uint32 fourcc, media_format* _outFormat, media_type type = B_MEDIA_UNKNOWN_TYPE);
```

Builds a `B_QUICKTIME_FORMAT_FAMILY` description with `vendor` and
`fourcc` as the codec, calls `GetFormatFor()`, and applies the same
`type` check as `GetBeOSFormatFor()`.

Source: `src/kanso/kits/media/MediaFormats.cpp:546`
