# BParameterGroup

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One level of a parameter web. The group owns the parameters and nested groups it creates, and deletes them in its destructor. `CountParameters` and `ParameterAt` see only the direct parameters. Nested groups are reached with `CountGroups` and `GroupAt`, or through `BParameterWeb::ParameterAt`, which walks them after the direct parameters of the groups already visited.

The name is a `strndup` of at most 255 bytes. The group constructor does not accept a `NULL` name.

## Methods

### Web

```cpp
BParameterWeb* Web() const;
```

Returns the web passed when the group was created. A group built by `BParameterWeb::MakeGroup` or by another group's `MakeGroup` points at that web.

Source: `src/kanso/kits/media/ParameterWeb.cpp:736`

### Name

```cpp
const char* Name() const;
```

Returns the copied name. The group frees it in the destructor.

Source: `src/kanso/kits/media/ParameterWeb.cpp:743`

### SetFlags

```cpp
void SetFlags(uint32 flags);
```

Stores `flags`. A non-zero value is written into the flattened group. Zero omits the flags field and writes a different magic.

Source: `src/kanso/kits/media/ParameterWeb.cpp:750`

### Flags

```cpp
uint32 Flags() const;
```

Returns the stored flags. A new group starts at 0.

Source: `src/kanso/kits/media/ParameterWeb.cpp:757`

### MakeNullParameter

```cpp
BNullParameter* MakeNullParameter(int32 id, media_type type, const char* name, const char* kind);
```

Allocates a null parameter, points it at this group and the group's web, and appends it. Returns `NULL` if the allocation fails. The list insert's result is ignored. The group owns the returned parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:764`

### MakeContinuousParameter

```cpp
BContinuousParameter* MakeContinuousParameter(int32 id, media_type type, const char* name, const char* kind, const char* unit, float min, float max, float step);
```

Allocates a continuous parameter with those limits and appends it. Returns `NULL` if the allocation fails. The group owns the returned parameter. The response starts at `B_LINEAR` with factor 1 and offset 0.

Source: `src/kanso/kits/media/ParameterWeb.cpp:782`

### MakeDiscreteParameter

```cpp
BDiscreteParameter* MakeDiscreteParameter(int32 id, media_type type, const char* name, const char* kind);
```

Allocates a discrete parameter with an empty item list and appends it. Returns `NULL` if the allocation fails. The group owns the returned parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:802`

### MakeTextParameter

```cpp
BTextParameter* MakeTextParameter(int32 id, media_type type, const char* name, const char* kind, size_t maxBytes);
```

Allocates a text parameter storing `maxBytes` as a `uint32` and appends it. Returns `NULL` if the allocation fails. The group owns the returned parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:820`

### MakeGroup

```cpp
BParameterGroup* MakeGroup(const char* name);
```

Allocates a nested group on the same web and appends it. Returns `NULL` if the allocation fails. The list insert's result is ignored. A `NULL` name is passed to `strndup`. The parent group owns the returned group.

Source: `src/kanso/kits/media/ParameterWeb.cpp:838`

### CountParameters

```cpp
int32 CountParameters();
```

Returns the number of parameters in this group. Nested groups are not included.

Source: `src/kanso/kits/media/ParameterWeb.cpp:851`

### ParameterAt

```cpp
BParameter* ParameterAt(int32 index);
```

Returns the direct parameter at `index`, or `NULL` when the index is outside the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:858`

### CountGroups

```cpp
int32 CountGroups();
```

Returns the number of groups in this group, from `MakeGroup()` or from `Unflatten()`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:865`

### GroupAt

```cpp
BParameterGroup* GroupAt(int32 index);
```

Returns the nested group at `index`, or `NULL` when the index is outside the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:872`

### IsFixedSize

```cpp
virtual bool IsFixedSize() const;
```

Returns false. The flattened size depends on the name and the children.

Source: `src/kanso/kits/media/ParameterWeb.cpp:879`

### TypeCode

```cpp
virtual type_code TypeCode() const;
```

Returns `B_MEDIA_PARAMETER_GROUP_TYPE`. `AllowsTypeCode` accepts only that code.

Source: `src/kanso/kits/media/ParameterWeb.cpp:886`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns the byte count of the magic, the optional flags, the name up to 255 bytes, each direct parameter, and each nested group.

Source: `src/kanso/kits/media/ParameterWeb.cpp:893`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_NO_MEMORY`. Flags of 0 write magic `0x03040507`. Any other flags write magic `0x03040509` and the flags. Then the name, each parameter, and each nested group. A child flatten error is returned as-is.

Source: `src/kanso/kits/media/ParameterWeb.cpp:955`

### AllowsTypeCode

```cpp
virtual bool AllowsTypeCode(type_code code) const;
```

True only when `code` is `TypeCode()`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1045`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type or a magic other than the two group magics returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_ERROR` or `B_BAD_VALUE`. Byte-swapped magics are accepted. Existing parameters and nested groups are deleted, then rebuilt. Each parameter's old pointer is recorded on the web so input and output links can be repaired after the whole web is unflattened. A child that fails is deleted and the error is returned. Parameters already added stay in the group.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1052`
