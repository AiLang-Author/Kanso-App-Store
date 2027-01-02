# BContinuousParameter

- Header: `<ParameterWeb.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BParameter` of type `B_CONTINUOUS_PARAMETER` with a minimum, a maximum, and a step. `BParameterGroup::MakeContinuousParameter` creates it. The response starts as `B_LINEAR`, the factor as 1, and the offset as 0. The group owns the object.

## Methods

### ValueType

```cpp
virtual type_code ValueType();
```

Returns `B_FLOAT_TYPE`. The value is not read by `GetValue` or `SetValue`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1860`

### MinValue

```cpp
float MinValue();
```

Returns the minimum stored at construction. Nothing in this class compares a `SetValue` against it.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1867`

### MaxValue

```cpp
float MaxValue();
```

Returns the maximum stored at construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1874`

### ValueStep

```cpp
float ValueStep();
```

Returns the step stored at construction.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1881`

### SetResponse

```cpp
void SetResponse(int response, float factor, float offset);
```

Stores `response` cast to the `response` enum, plus `factor` and `offset`. The enum is `B_UNKNOWN` (0), `B_LINEAR`, `B_POLYNOMIAL`, `B_EXPONENTIAL`, and `B_LOGARITHMIC`. Other integers are stored as that enum. Nothing else reads these fields except flatten and `GetResponse`.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1888`

### GetResponse

```cpp
void GetResponse(int* _response, float* factor, float* offset);
```

Writes the stored response, factor, and offset. Each pointer that is `NULL` is skipped.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1897`

### FlattenedSize

```cpp
virtual ssize_t FlattenedSize() const;
```

Returns `BParameter::FlattenedSize()` plus the six fixed fields: three floats for the range, the response, the factor, and the offset.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1909`

### Flatten

```cpp
virtual status_t Flatten(void* buffer, ssize_t size) const;
```

A `NULL` buffer returns `B_NO_INIT`. A buffer shorter than `FlattenedSize` returns `B_NO_MEMORY`. It flattens the base parameter, then writes minimum, maximum, step, response, factor, and offset.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1919`

### Unflatten

```cpp
virtual status_t Unflatten(type_code code, const void* buffer, ssize_t size);
```

A wrong type returns `B_BAD_TYPE`. A `NULL` buffer returns `B_NO_INIT`. A buffer shorter than the base header returns `B_ERROR`. It unflattens the base parameter, skips that base size, and reads the six tail fields. A tail that does not fit returns `B_BAD_VALUE`. The base method records whether the magic was byte-swapped, and the tail uses that.

Source: `src/kanso/kits/media/ParameterWeb.cpp:1959`
