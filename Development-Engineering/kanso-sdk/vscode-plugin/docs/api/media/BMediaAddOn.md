# BMediaAddOn

- Header: `<MediaAddOn.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The base of a media add-on. These methods are the defaults a subclass inherits. `CountFlavors` returns 0 and the flavor, node, and sniff methods return `B_ERROR` or `NULL` without writing their output pointers. `DormantNodeManager` is what stores the add-on id after `make_media_addon` returns. A `BMediaAddOn` built only with this constructor keeps id 0.

## Methods

### Constructor

```cpp
BMediaAddOn(image_id image);
```

Stores `image` and sets the add-on id to 0. The destructor does not unload the image and does not free anything else.

Source: `src/kanso/kits/media/MediaAddOn.cpp:483`

### InitCheck

```cpp
virtual status_t InitCheck(const char** _failureText);
```

Writes `"no error"` through `_failureText` and returns `B_OK`. The pointer is not checked for `NULL`.

Source: `src/kanso/kits/media/MediaAddOn.cpp:499`

### CountFlavors

```cpp
virtual int32 CountFlavors();
```

Returns 0. A subclass that publishes flavors replaces this.

Source: `src/kanso/kits/media/MediaAddOn.cpp:509`

### GetFlavorAt

```cpp
virtual status_t GetFlavorAt(int32 index, const flavor_info** _info);
```

Returns `B_ERROR`. `index` is ignored and `_info` is not written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:518`

### InstantiateNodeFor

```cpp
virtual BMediaNode* InstantiateNodeFor(const flavor_info* info, BMessage* config, status_t* _error);
```

Returns `NULL`. `info`, `config`, and `_error` are not read or written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:527`

### GetConfigurationFor

```cpp
virtual status_t GetConfigurationFor(BMediaNode* yourNode, BMessage* intoMessage);
```

Returns `B_ERROR`. Neither pointer is read, and `intoMessage` is not filled.

Source: `src/kanso/kits/media/MediaAddOn.cpp:537`

### WantsAutoStart

```cpp
virtual bool WantsAutoStart();
```

Returns false. The base add-on does not ask to be started with the media server.

Source: `src/kanso/kits/media/MediaAddOn.cpp:546`

### AutoStart

```cpp
virtual status_t AutoStart(int index, BMediaNode** _node, int32* _internalID, bool* _hasMore);
```

Returns `B_ERROR`. `index` is ignored and the three output pointers are not written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:555`

### SniffRef

```cpp
virtual status_t SniffRef(const entry_ref& file, BMimeType* ioMimeType, float* _quality, int32* _internalID);
```

Returns `B_ERROR`. The file is not opened, and the output pointers are not written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:565`

### SniffType

```cpp
virtual status_t SniffType(const BMimeType& type, float* _quality, int32* _internalID);
```

Returns `B_ERROR`. The type is not read, and the output pointers are not written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:575`

### GetFileFormatList

```cpp
virtual status_t GetFileFormatList(int32 forNodeFlavorID, media_file_format* _writableFormats, int32 writableFormatsCount, int32* _writableFormatsTotalCount, media_file_format* _readableFormats, int32 readableFormatsCount, int32* _readableFormatsTotalCount, void* _reserved);
```

Returns `B_ERROR`. The counts and the buffers are not read or written. `_reserved` is not read.

Source: `src/kanso/kits/media/MediaAddOn.cpp:585`

### SniffTypeKind

```cpp
virtual status_t SniffTypeKind(const BMimeType& type, uint64 kinds, float* _quality, int32* _internalID, void* _reserved);
```

Returns `B_ERROR`. The type, the kinds, and `_reserved` are not read, and the output pointers are not written.

Source: `src/kanso/kits/media/MediaAddOn.cpp:597`

### ImageID

```cpp
image_id ImageID();
```

Returns the image id stored by the constructor, or the id `DormantNodeManager` wrote when it loaded the add-on.

Source: `src/kanso/kits/media/MediaAddOn.cpp:607`

### AddonID

```cpp
media_addon_id AddonID();
```

Returns the add-on id. The constructor stores 0. `DormantNodeManager::LoadAddon` replaces it after `make_media_addon` returns.

Source: `src/kanso/kits/media/MediaAddOn.cpp:614`

### NotifyFlavorChange

```cpp
status_t NotifyFlavorChange();
```

An add-on id of 0 returns `B_ERROR`. Otherwise it writes `ADD_ON_SERVER_RESCAN_ADD_ON_FLAVORS` to the add-on server port and returns that write status. The server handler for that code returns without a reply and without scanning flavors.

Source: `src/kanso/kits/media/MediaAddOn.cpp:624`
