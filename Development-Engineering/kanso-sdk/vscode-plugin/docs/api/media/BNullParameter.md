# BNullParameter

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BParameter` of type `B_NULL_PARAMETER` with no extra fields. `BParameterGroup::MakeNullParameter` creates it. The group owns the object. Flatten and unflatten are the base parameter methods.

## Methods

### ValueType

```cpp
virtual type_code ValueType();
```

Returns 0. A null parameter has no value type of its own.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2421`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns `BParameter::FlattenedSize()`. There is no extra tail for a null parameter.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2429`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

Calls `BParameter::Flatten`. A `NULL` buffer returns `B_NO_INIT`. A short buffer returns `B_NO_MEMORY`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2436`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

Calls `BParameter::Unflatten`. A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2443`
