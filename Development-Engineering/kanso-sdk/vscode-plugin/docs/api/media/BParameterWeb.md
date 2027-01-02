# BParameterWeb

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The top of a parameter tree. It owns its groups. Destroying the web deletes every group, and each group deletes its parameters and nested groups. A new web has a null `media_node`. `BControllable::SetParameterWeb` and a web snapshot from the node both store the live node so `BParameter::GetValue` can address that port.

`CountParameters` and `ParameterAt` walk every group, then the subgroups of those groups, and so on. Direct children of earlier groups come before nested groups.

## Methods

### Constructor

```cpp
BParameterWeb();
```

Sets the node to `media_node::null` and allocates three lists: groups, and the old and new pointers used to retie inputs after `Unflatten`. The destructor deletes every group, then those lists.

Source: `src/kanso/kits/media/ParameterWeb.cpp:355`

### Node

```cpp
media_node Node();
```

Returns the stored node. A web that has not been attached still returns the null node.

Source: `src/kanso/kits/media/ParameterWeb.cpp:383`

### MakeGroup

```cpp
BParameterGroup* MakeGroup(const char* name);
```

Allocates a group with this web and `name`, and appends it. Returns `NULL` if the allocation fails or the list cannot hold it. In that second case the group is deleted. The web owns a group that is returned. `name` is copied with `strndup` inside the group constructor, which does not accept a `NULL` name.

Source: `src/kanso/kits/media/ParameterWeb.cpp:390`

### CountGroups

```cpp
int32 CountGroups();
```

Returns the number of groups created by `MakeGroup` on this web. Nested groups are not included.

Source: `src/kanso/kits/media/ParameterWeb.cpp:408`

### GroupAt

```cpp
BParameterGroup* GroupAt(int32 index);
```

Returns the group at `index`, or `NULL` when the index is outside the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:415`

### CountParameters

```cpp
int32 CountParameters();
```

Sums `CountParameters` of every group and every nested group. A group's own count is only its direct parameters.

Source: `src/kanso/kits/media/ParameterWeb.cpp:422`

### ParameterAt

```cpp
BParameter* ParameterAt(int32 index);
```

Returns the parameter at `index` in the same order `CountParameters` uses, or `NULL` when the index is past the end. The pointer is owned by its group.

Source: `src/kanso/kits/media/ParameterWeb.cpp:447`

### IsFixedSize

```cpp
virtual bool IsFixedSize() const;
```

Returns false. The flattened size depends on the groups in the web.

Source: `src/kanso/kits/media/ParameterWeb.cpp:479`

### TypeCode

```cpp
virtual type_code TypeCode() const;
```

Returns `B_MEDIA_PARAMETER_WEB_TYPE`. `AllowsTypeCode` accepts only that code.

Source: `src/kanso/kits/media/ParameterWeb.cpp:486`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns the byte count `Flatten` writes: a magic, a version, the group count, the `media_node`, and for each top-level group a size plus that group's flattened bytes.

Source: `src/kanso/kits/media/ParameterWeb.cpp:493`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A `size` below `FlattenedSize` returns `B_NO_MEMORY`. Otherwise it writes magic `0x01030506`, version 1, the group count, the node, and each group. A group that will not fit returns `B_BAD_VALUE`. A group's flatten error is returned as-is.

Source: `src/kanso/kits/media/ParameterWeb.cpp:528`

### AllowsTypeCode

```cpp
virtual bool AllowsTypeCode(type_code code) const;
```

True only when `code` is `TypeCode()`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:581`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A buffer shorter than the header returns `B_ERROR`. The magic may be byte-swapped. A bad magic returns `B_BAD_DATA`. A version other than 1 returns `B_ERROR`. Existing groups are deleted first. Each group is rebuilt and its input and output pointers are retied to the new objects. A group that fails to unflatten is deleted and the error is returned, leaving the groups already added in place.

Source: `src/kanso/kits/media/ParameterWeb.cpp:588`
