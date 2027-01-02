# BTextParameter

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BParameter` of type `B_TEXT_PARAMETER` that stores a maximum byte count. `BParameterGroup::MakeTextParameter` creates it and keeps ownership. The count is kept as a `uint32`. This class does not allocate a text buffer and does not check `SetValue` against the maximum.

## Methods

### ValueType

```cpp
virtual type_code ValueType();
```

Returns `B_FLOAT_TYPE`. The same code is what `BContinuousParameter::ValueType` returns.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2313`

### MaxBytes

```cpp
size_t MaxBytes() const;
```

Returns the maximum stored at construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2306`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns `BParameter::FlattenedSize()` plus `sizeof` of the stored maximum.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2320`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A buffer shorter than the base parameter plus the maximum field returns `B_NO_MEMORY`. The error text names `BContinuousParameter`. It flattens the base parameter, then writes the maximum as a `uint32`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2327`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A buffer shorter than the maximum field returns `B_ERROR`. It unflattens the base parameter and then reads the maximum. A buffer that cannot hold the base plus that field returns `B_BAD_VALUE`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:2360`
