# BMediaFiles

- Header: `<MediaFiles.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Looks up named media files and per-item audio gain through the media
server port. `B_SOUNDS` is the static string `"Sounds"`, not a method.
Every query in this class uses `QueryServer()` on that port.
`QueryPort()` returns the server's `reply.result` when the read
succeeds, and the port error when the write or the read fails.

The media server in this tree has no handler for
`SERVER_GET_MEDIA_FILE_TYPES`, `SERVER_GET_MEDIA_FILE_ITEMS`,
`SERVER_GET_REF_FOR`, `SERVER_SET_REF_FOR`,
`SERVER_INVALIDATE_MEDIA_ITEM`, `SERVER_REMOVE_MEDIA_ITEM`,
`SERVER_GET_ITEM_AUDIO_GAIN`, or `SERVER_SET_ITEM_AUDIO_GAIN`. Its
default case, for every code between `SERVER_MESSAGE_START` and
`SERVER_MESSAGE_END`, replies `B_NOT_SUPPORTED`. These methods return
that status and do not fill the caller's outputs. Names are copied with
`strlcpy` into a 64-byte field (`B_MEDIA_NAME_LENGTH`).

## Methods

### Constructor

```cpp
BMediaFiles();
```

Sets the type index and the item index to -1. It does not talk to the
server. The type and item lists start empty.

Source: `src/kanso/kits/media/MediaFiles.cpp:21`

### Destructor

```cpp
~BMediaFiles();
```

Deletes every `BString` in the type list and the item list and empties
both lists. It does not send a server message.

Source: `src/kanso/kits/media/MediaFiles.cpp:30`

### RewindTypes

```cpp
virtual status_t RewindTypes();
```

Clears the type list, then sends `SERVER_GET_MEDIA_FILE_TYPES` with the
current team id. On any status other than `B_OK` it returns that status
and leaves the list empty. The server in this tree replies
`B_NOT_SUPPORTED`, so that is the status this method returns. On `B_OK`
it would copy `reply.count` names of 64 bytes from the returned area,
delete the area, and set the type index to 0.

Source: `src/kanso/kits/media/MediaFiles.cpp:38`

### GetNextType

```cpp
virtual status_t GetNextType(BString* _type);
```

When the type index is negative or past the list, clears the list, sets
the index to -1, and returns `B_BAD_INDEX`. It does not write `_type`.
After `RewindTypes()` returns `B_NOT_SUPPORTED` the list is empty, so
this is the result. Otherwise it assigns the current `BString` through
`_type` with no `NULL` check, increments the index, and returns `B_OK`.

Source: `src/kanso/kits/media/MediaFiles.cpp:68`

### RewindRefs

```cpp
virtual status_t RewindRefs(const char* type);
```

Clears the item list, then copies `type` into the request with no
`NULL` check. A `NULL` `type` crashes in `strlcpy`. It sends
`SERVER_GET_MEDIA_FILE_ITEMS`. The server in this tree replies
`B_NOT_SUPPORTED`, and this method returns that status with the item
list still empty. On `B_OK` it would copy the names from the returned
area, delete the area, store `type` as the current type, and set the
item index to 0.

Source: `src/kanso/kits/media/MediaFiles.cpp:85`

### GetNextRef

```cpp
virtual status_t GetNextRef(BString* _type, entry_ref* _ref = NULL);
```

When the item index is negative or past the list, clears the item list,
sets the index to -1, and returns `B_BAD_INDEX`. After a failed
`RewindRefs()` that is the result, and `_type` and `_ref` are left
alone.

Otherwise it writes the current item name through `_type` with no
`NULL` check. The value written is the item name, not the type passed
to `RewindRefs()`. It then calls `GetRefFor()` with the stored type,
that item name, and `_ref`, ignores the status, increments the index,
and returns `B_OK`. A `GetRefFor()` of `B_BAD_VALUE` or
`B_NOT_SUPPORTED` still produces `B_OK` here.

Source: `src/kanso/kits/media/MediaFiles.cpp:122`

### GetRefFor

```cpp
virtual status_t GetRefFor(const char* type, const char* item, entry_ref* _ref);
```

Returns `B_BAD_VALUE` when `type`, `item`, or `_ref` is `NULL`.
Otherwise sends `SERVER_GET_REF_FOR`. The server in this tree replies
`B_NOT_SUPPORTED`, and this method returns that status without writing
`_ref`. On `B_OK` it would copy `reply.ref` into `_ref`.

Source: `src/kanso/kits/media/MediaFiles.cpp:140`

### SetRefFor

```cpp
virtual status_t SetRefFor(const char* type, const char* item, const entry_ref& ref);
```

Copies `type` and `item` with no `NULL` check, stores `ref` in the
request, and sends `SERVER_SET_REF_FOR`. A `NULL` name crashes in
`strlcpy`. The server in this tree replies `B_NOT_SUPPORTED`, which
this method returns. On `B_OK` it returns `B_OK` and does nothing else
with the reply.

Source: `src/kanso/kits/media/MediaFiles.cpp:190`

### GetAudioGainFor

```cpp
status_t GetAudioGainFor(const char* type, const char* item, float* _gain);
```

Returns `B_BAD_VALUE` when `type`, `item`, or `_gain` is `NULL`.
Otherwise sends `SERVER_GET_ITEM_AUDIO_GAIN`. The server in this tree
replies `B_NOT_SUPPORTED`, and this method returns that status without
writing `_gain`. The failure log in this function prints the name
`GetRefFor`. On `B_OK` it would store `reply.gain`.

Source: `src/kanso/kits/media/MediaFiles.cpp:165`

### SetAudioGainFor

```cpp
status_t SetAudioGainFor(const char* type, const char* item, float gain);
```

Copies `type` and `item` with no `NULL` check, stores `gain`, and sends
`SERVER_SET_ITEM_AUDIO_GAIN`. A `NULL` name crashes in `strlcpy`. The
server in this tree replies `B_NOT_SUPPORTED`, which this method
returns.

Source: `src/kanso/kits/media/MediaFiles.cpp:213`

### RemoveRefFor

```cpp
virtual status_t RemoveRefFor(const char* type, const char* item, const entry_ref& ref);
```

Copies `type` and `item` with no `NULL` check and sends
`SERVER_INVALIDATE_MEDIA_ITEM`. `ref` is not copied into the request and
is not sent. A `NULL` name crashes in `strlcpy`. The server in this
tree replies `B_NOT_SUPPORTED`, which this method returns.

Source: `src/kanso/kits/media/MediaFiles.cpp:235`

### RemoveItem

```cpp
virtual status_t RemoveItem(const char* type, const char* item);
```

Copies `type` and `item` with no `NULL` check and sends
`SERVER_REMOVE_MEDIA_ITEM`. A `NULL` name crashes in `strlcpy`. The
server in this tree replies `B_NOT_SUPPORTED`, which this method
returns.

Source: `src/kanso/kits/media/MediaFiles.cpp:257`
