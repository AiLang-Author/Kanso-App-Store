# BDiscreteParameter

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BParameter` of type `B_DISCRETE_PARAMETER` with a list of integer values and names. `BParameterGroup::MakeDiscreteParameter` creates it empty. The group owns the object. Each item is an owned `int32` and a `strndup` of the name, at most 255 bytes.

## Methods

### ValueType

```cpp
virtual type_code ValueType();
```

Returns `B_INT32_TYPE`. The value is not read by `GetValue` or `SetValue`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2038`

### CountItems

```cpp
int32 CountItems();
```

Returns the number of value and name pairs.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2045`

### ItemNameAt

```cpp
const char* ItemNameAt(int32 index);
```

Returns the name at `index`. An index outside the list returns `NULL`. The pointer is owned by the parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2052`

### ItemValueAt

```cpp
int32 ItemValueAt(int32 index);
```

Returns the integer at `index`. An index outside the list returns 0, which is also a legal stored value.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2059`

### AddItem

```cpp
status_t AddItem(int32 value, const char* name);
```

Copies `value` and `name` and appends both. A failed allocation returns `B_NO_MEMORY` and adds nothing. `strndup` is called on `name` before the `NULL` test, so a `NULL` name does not reach that test. Returns `B_OK` after both list inserts succeed.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2070`

### MakeItemsFromInputs

```cpp
status_t MakeItemsFromInputs();
```

For each input, calls `AddItem` with the input's index and `Name()`. Existing items are left in place. The `AddItem` status is ignored. Always returns `B_OK`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2099`

### MakeItemsFromOutputs

```cpp
status_t MakeItemsFromOutputs();
```

Same as `MakeItemsFromInputs`, using outputs instead of inputs. Always returns `B_OK`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2114`

### MakeEmpty

```cpp
void MakeEmpty();
```

Deletes every value and frees every name, then clears both lists.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2129`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns the base parameter size plus a count and, for each item, a string length, the name up to 255 bytes, and the integer.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2146`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_NO_MEMORY`. It flattens the base parameter, then the item count and each name and value. A missing value pointer writes 0.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2169`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_ERROR` or `B_BAD_VALUE`. It unflattens the base parameter, calls `MakeEmpty`, and appends each pair from the buffer. A truncated pair returns `B_BAD_DATA`. Items already appended stay in the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2213`
