# BParameter

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One control in a `BParameterGroup`. The group owns it. The name, kind, and unit are copies of at most 255 bytes. A `NULL` string is stored as `NULL`. The type is `B_NULL_PARAMETER`, `B_DISCRETE_PARAMETER`, `B_CONTINUOUS_PARAMETER`, or `B_TEXT_PARAMETER`. Channel count starts at 1 and flags start at 0.

`GetValue` and `SetValue` send to the node stored on the web. That node is null until `BControllable::SetParameterWeb` or an unflatten from a live node fills it in.

## Methods

### Type

```cpp
media_parameter_type Type() const;
```

Returns the type stored at construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1248`

### Web

```cpp
BParameterWeb* Web() const;
```

Returns the web this parameter was created with.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1255`

### Group

```cpp
BParameterGroup* Group() const;
```

Returns the group that created this parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1262`

### Name

```cpp
const char* Name() const;
```

Returns the copied name, or `NULL` when none was given.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1269`

### Kind

```cpp
const char* Kind() const;
```

Returns the copied kind, or `NULL` when none was given.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1276`

### Unit

```cpp
const char* Unit() const;
```

Returns the copied unit, or `NULL` when none was given. Discrete, text, and null parameters are constructed with no unit.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1283`

### ID

```cpp
int32 ID() const;
```

Returns the id passed to the group when the parameter was made. `GetValue` and `SetValue` send this id to the node.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1290`

### SetFlags

```cpp
void SetFlags(uint32 flags);
```

Stores `flags`. The header defines `B_HIDDEN_PARAMETER` and `B_ADVANCED_PARAMETER`. This method does not interpret them.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1297`

### Flags

```cpp
uint32 Flags() const;
```

Returns the flags last stored by `SetFlags`. A new parameter starts at 0.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1304`

### ValueType

```cpp
virtual type_code ValueType();
```

Pure virtual. `BContinuousParameter` and `BTextParameter` return `B_FLOAT_TYPE`. `BDiscreteParameter` returns `B_INT32_TYPE`. `BNullParameter` returns 0.

Source: `src/kanso/libs/include/kanso/media/ParameterWeb.h:222`

### GetValue

```cpp
status_t GetValue(void* buffer, size_t* _size, bigtime_t* _when);
```

A `NULL` buffer or `NULL` `_size` returns `B_BAD_VALUE`. A size of 0 returns `B_NO_MEMORY`. No web, or a null node on the web, returns `B_NO_INIT`. Otherwise it sends `CONTROLLABLE_GET_PARAMETER_DATA` to the node's port and waits up to 15 seconds. On `B_OK` it copies `min(*_size, reply size)` bytes into `buffer`, stores the reply size in `*_size`, and if `_when` is not `NULL` stores the last-change time.

A request of at most `MAX_PARAMETER_DATA` (`B_MEDIA_MESSAGE_SIZE - 100`) travels in the reply message. A larger request creates an area in this process and sends that area id. The node clones the id in its own process. An id from another team is not in that table, so a large get from another team fails at the clone. The area is deleted before this returns.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1311`

### SetValue

```cpp
status_t SetValue(const void* buffer, size_t size, bigtime_t when);
```

A `NULL` buffer returns `B_BAD_VALUE`. A size of 0 or less returns `B_NO_MEMORY`. No web, or a null node, returns `B_NO_INIT`. Otherwise it copies `size` bytes and sends `CONTROLLABLE_SET_PARAMETER_DATA`. The node treats a `when` of -1 as `TimeSource()->Now()`. The same inline-or-area split as `GetValue` applies, and the area is deleted before this returns. The return is the port query status. The node's hook is `void`, and the node replies `B_OK` after calling it.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1384`

### CountChannels

```cpp
int32 CountChannels();
```

Returns the stored channel count. It starts at 1.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1444`

### SetChannelCount

```cpp
void SetChannelCount(int32 count);
```

Stores `count`. There is no range check.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1451`

### MediaType

```cpp
media_type MediaType();
```

Returns the media type stored at construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1458`

### SetMediaType

```cpp
void SetMediaType(media_type type);
```

Stores `type` in place of the media type from construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1465`

### CountInputs

```cpp
int32 CountInputs();
```

Returns the number of parameters linked with `AddInput`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1472`

### InputAt

```cpp
BParameter* InputAt(int32 index);
```

Returns the input at `index`, or `NULL` when the index is outside the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1479`

### AddInput

```cpp
void AddInput(BParameter* input);
```

A `NULL` input returns. An input already in the list returns. Otherwise the input is appended and `input->AddOutput(this)` runs. That call sees this parameter already recorded and does not recurse.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1486`

### CountOutputs

```cpp
int32 CountOutputs();
```

Returns the number of parameters linked with `AddOutput`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1506`

### OutputAt

```cpp
BParameter* OutputAt(int32 index);
```

Returns the output at `index`, or `NULL` when the index is outside the list.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1513`

### AddOutput

```cpp
void AddOutput(BParameter* output);
```

A `NULL` output returns. An output already in the list returns. Otherwise the output is appended and `output->AddInput(this)` runs, which stops once this parameter is recorded.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1520`

### IsFixedSize

```cpp
virtual bool IsFixedSize() const;
```

Returns false. The flattened size depends on the strings and the links.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1540`

### TypeCode

```cpp
virtual type_code TypeCode() const;
```

Returns `B_MEDIA_PARAMETER_TYPE`. `AllowsTypeCode` accepts only that code.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1547`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns the fixed header plus the name, kind, and unit lengths, plus one pointer per input and per output. Subclasses add their own tail after this size.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1554`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_NO_MEMORY`. Otherwise it writes magic `0x02040607`, this base size, the id, the three strings, the input pointers, the output pointers, the media type, the channel count, and the flags. Those pointers are the addresses in this process. `Unflatten` of a whole web replaces them.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1593`

### AllowsTypeCode

```cpp
virtual bool AllowsTypeCode(type_code code) const;
```

True only when `code` is `TypeCode()`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1645`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A short buffer or a bad size field returns `B_BAD_VALUE`. A magic other than `0x02040607` and its byte swap returns `B_BAD_TYPE`. A swapped magic is remembered for the subclass tail. The name, kind, and unit are replaced. A string that does not fit returns `B_NO_MEMORY`. Input and output lists are replaced with the raw pointers from the buffer. `BParameterWeb::Unflatten` later maps those pointers onto the new objects.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1652`
