# BMediaFile

- Header: `<MediaFile.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Reads or writes one media file. A read is an extractor and one `BMediaTrack`
per stream from `TrackAt()`. A write is a writer plugin: `CreateTrack()`,
`CommitHeader()`, write the tracks, then `CloseFile()`.

An `entry_ref` opened for reading is mapped whole into memory. A readahead
thread faults the next 16 MiB ahead of the read cursor. The `BDataIO` you
pass in is not deleted. An `entry_ref` or a `BUrl` opened by this class is
deleted with the object, except `SetTo(const BUrl&)`, which does not.

`B_MEDIA_FILE_REPLACE_MODE`, `B_MEDIA_FILE_NO_READ_AHEAD`,
`B_MEDIA_FILE_UNBUFFERED`, and `B_MEDIA_FILE_BIG_BUFFERS` are not read.
Every `flags` argument is ignored.

## Methods

### Constructor

```cpp
BMediaFile(const entry_ref* ref);
BMediaFile(BDataIO* source);
BMediaFile(const entry_ref* ref, int32 flags);
BMediaFile(BDataIO* source, int32 flags);
BMediaFile(const entry_ref* ref, const media_file_format* mfi, int32 flags = 0);
BMediaFile(BDataIO* destination, const media_file_format* mfi, int32 flags = 0);
BMediaFile(const media_file_format* mfi, int32 flags = 0);
BMediaFile(const BUrl& url);
BMediaFile(const BUrl& url, int32 flags);
BMediaFile(const BUrl& destination, const media_file_format* mfi, int32 flags = 0);
```

The six constructors without a `media_file_format` open for reading.
`entry_ref` NULL is `B_BAD_VALUE` from the map. A NULL `BDataIO` is stored
as no source and `InitCheck()` is `B_NO_MEMORY`. A directory, or
anything else that is not a regular file, is `B_IS_A_DIRECTORY`. A missing file is `B_ENTRY_NOT_FOUND`, a permission
failure is `B_PERMISSION_DENIED`, and other open or map failures are
`B_NO_MEMORY` or `B_FILE_ERROR`. An empty file is mapped as success and
then handed to the extractor. A `BUrl` builds a streamer plugin and reads
through its adapter.

The constructors that take a `media_file_format` open for writing. A NULL
format pointer gives `B_BAD_VALUE`. The `entry_ref` form creates a `BFile`
with `B_CREATE_FILE | B_ERASE_FILE | B_WRITE_ONLY` and deletes that object
later. It does not check `BFile::InitCheck()`. The `BDataIO` form writes
to the caller's object and does not delete it. A NULL destination with no
URL is `B_NO_MEMORY`.

`BMediaFile(const media_file_format*, int32)` calls `debugger()` with
`BMediaFile::BMediaFile not implemented` and does not initialize the
object. The URL write constructor still builds a streamer and a writer.
The source comment after that call says server-side streaming is not
implemented.

`InitCheck()` is the extractor's status for a read and the writer plugin's
`Init()` for a write. No plugin is `B_NO_INIT`. A failed allocation is
`B_NO_MEMORY`.

Source: `src/kanso/kits/media/MediaFile.cpp:269`, `src/kanso/kits/media/MediaFile.cpp:278`, `src/kanso/kits/media/MediaFile.cpp:286`, `src/kanso/kits/media/MediaFile.cpp:295`, `src/kanso/kits/media/MediaFile.cpp:303`, `src/kanso/kits/media/MediaFile.cpp:314`, `src/kanso/kits/media/MediaFile.cpp:324`, `src/kanso/kits/media/MediaFile.cpp:330`, `src/kanso/kits/media/MediaFile.cpp:339`, `src/kanso/kits/media/MediaFile.cpp:348`

### Destructor

```cpp
virtual ~BMediaFile();
```

Releases every track, deletes an owned source, and deletes the extractor,
writer, and streamer. A `BDataIO` the caller passed in is not deleted.

Source: `src/kanso/kits/media/MediaFile.cpp:405`

### SetTo

```cpp
status_t SetTo(const entry_ref* ref);
status_t SetTo(BDataIO* destination);
status_t SetTo(const BUrl& url);
```

Drops the current file and opens another for reading. All three call the
reader path. `SetTo(BDataIO*)` does not write, and it does not delete
`destination`. NULL `ref` or NULL `BDataIO` returns `B_BAD_VALUE` and
leaves the previous file in place, because the check happens before the
teardown. `SetTo(const BUrl&)` always tears down first. The new streamer
adapter is not marked for deletion, so it is leaked when this object is
destroyed or set again.

Returns the new `InitCheck()` value.

Source: `src/kanso/kits/media/MediaFile.cpp:362`, `src/kanso/kits/media/MediaFile.cpp:378`, `src/kanso/kits/media/MediaFile.cpp:393`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the status stored by the last open. `B_OK` means a reader or a
writer was created. It does not mean a later `CloseFile()` succeeded.

Source: `src/kanso/kits/media/MediaFile.cpp:414`

### GetFileFormatInfo

```cpp
status_t GetFileFormatInfo(media_file_format* mfi) const;
```

Copies the format stored at open. Returns `B_BAD_VALUE` when `mfi` is
NULL. When `InitCheck()` is not `B_OK`, returns `B_ERROR` rather than that
status. A writer stores the format you passed in. A reader stores the
extractor's format.

Source: `src/kanso/kits/media/MediaFile.cpp:422`

### GetMetaData

```cpp
status_t GetMetaData(BMessage* _data) const;
```

Empties `_data` and fills it from the extractor. Returns `B_NO_INIT` when
there is no extractor, including a file opened for writing, and
`B_BAD_VALUE` when `_data` is NULL. Otherwise returns the reader's status.

Source: `src/kanso/kits/media/MediaFile.cpp:435`

### Copyright

```cpp
const char* Copyright() const;
```

Returns `fExtractor->Copyright()` and does not check the pointer. A write
file, or a read that failed before the extractor existed, dereferences
NULL. The characters belong to the reader plugin and are not valid after
this file releases that reader.

Source: `src/kanso/kits/media/MediaFile.cpp:449`

### CountTracks

```cpp
int32 CountTracks() const;
```

Returns the stream count for a reader, or the number of `CreateTrack()`
calls that got as far as growing the list for a writer. A failed reader
usually returns 0. It does not look at `InitCheck()`.

Source: `src/kanso/kits/media/MediaFile.cpp:456`

### TrackAt

```cpp
BMediaTrack* TrackAt(int32 index);
```

Returns the track for a read stream, creating it on first use. The same
index returns the same object until `ReleaseTrack()`. Returns NULL when
the index is outside `0 .. CountTracks()-1`, when the file is not a
reader, or when the track object cannot be allocated. A writer keeps
tracks in the same list, but this method requires an extractor, so it
returns NULL for a file opened for writing. Keep the pointer from
`CreateTrack()` instead.

The file owns the object. Release it with `ReleaseTrack()` or destroy the
file. Do not `delete` it yourself.

Source: `src/kanso/kits/media/MediaFile.cpp:465`

### ReleaseTrack

```cpp
status_t ReleaseTrack(BMediaTrack* track);
```

Deletes `track` and clears its slot. The pointer must not be used again.
`TrackAt()` with the same index builds a new one. Returns `B_ERROR` when
`track` is NULL, when this file has no list, or when the pointer is not in
the list. A miss also prints to stderr.

Source: `src/kanso/kits/media/MediaFile.cpp:487`

### ReleaseAllTracks

```cpp
status_t ReleaseAllTracks();
```

Deletes every track. The destructor calls this. Returns `B_ERROR` when
there is no list, and `B_OK` when the list exists, including when it was
already empty.

Source: `src/kanso/kits/media/MediaFile.cpp:507`

### CreateTrack

```cpp
BMediaTrack* CreateTrack(media_format* mf, const media_codec_info* mci, uint32 flags = 0);
BMediaTrack* CreateTrack(media_format* mf, uint32 flags = 0);
```

Appends a write track and returns it. The second form calls the first with
a NULL codec. NULL `mf` returns NULL. `flags` is not passed on. A NULL
codec builds a track with no encoder: `WriteChunk()` can store already
encoded bytes, and `WriteFrames()` returns `B_NO_INIT`.

There is no check that this file has a writer. On a reader, a non-NULL
codec uses the writer pointer inside the track constructor. A failed
allocation of the list returns NULL and does not change `CountTracks()`.
If the track object itself cannot be allocated, the count has already
grown and that slot stays NULL.

The file owns the returned track.

Source: `src/kanso/kits/media/MediaFile.cpp:526`, `src/kanso/kits/media/MediaFile.cpp:557`

### AddCopyright

```cpp
status_t AddCopyright(const char* data);
```

Forwards to the writer plugin. Returns `B_NO_INIT` when this file was not
opened for writing. A NULL `data` is forwarded as well.

Source: `src/kanso/kits/media/MediaFile.cpp:587`

### AddChunk

```cpp
status_t AddChunk(int32 type, const void* data, size_t size);
```

Prints `UNIMPLEMENTED` and returns `B_OK`. `type`, `data`, and `size` are
not written anywhere.

Source: `src/kanso/kits/media/MediaFile.cpp:598`

### CommitHeader

```cpp
status_t CommitHeader();
```

Tells the writer plugin to commit the header. Returns `B_NO_INIT` when
there is no writer, otherwise the plugin's status. Call it after the
tracks exist and before writing frames.

Source: `src/kanso/kits/media/MediaFile.cpp:606`

### CloseFile

```cpp
status_t CloseFile();
```

Calls the writer plugin's `Close()` and returns that status, or
`B_NO_INIT` when there is no writer. It does not record that the file was
closed, so a second call invokes the plugin again. It does not release
tracks and it does not delete the `BDataIO`.

Source: `src/kanso/kits/media/MediaFile.cpp:617`

### GetParameterWeb

```cpp
status_t GetParameterWeb(BParameterWeb** outWeb);
```

Prints `UNIMPLEMENTED` and returns `B_ERROR`. `outWeb` is not written.

Source: `src/kanso/kits/media/MediaFile.cpp:630`

### GetParameterValue

```cpp
status_t GetParameterValue(int32 id, void* value, size_t* size);
```

Prints `UNIMPLEMENTED` and returns `B_OK`. `value` and `size` are not
written.

Source: `src/kanso/kits/media/MediaFile.cpp:647`

### SetParameterValue

```cpp
status_t SetParameterValue(int32 id, const void* value, size_t size);
```

Prints `UNIMPLEMENTED` and returns `B_OK`. Nothing is stored.

Source: `src/kanso/kits/media/MediaFile.cpp:655`

### GetParameterView

```cpp
BView* GetParameterView();
```

Prints `UNIMPLEMENTED` and returns NULL.

Source: `src/kanso/kits/media/MediaFile.cpp:663`

### Perform

```cpp
virtual status_t Perform(int32 selector, void* data);
```

Prints `UNIMPLEMENTED` and returns `B_OK`. `selector` and `data` are
ignored.

Source: `src/kanso/kits/media/MediaFile.cpp:671`
