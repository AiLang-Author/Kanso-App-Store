# BDateField

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The cell value for a `BDateColumn`. It keeps a `tm`, the `time_t` the caller passed, a `time_t` from `mktime`, a clipped date string, and the width that string was built for. The row owns the field object.

## Methods

### Constructor

```cpp
BDateField(time_t* t);
```

Copies `*localtime(t)` into `fTime`, stores `*t` as the Unix time, then sets the seconds value to `mktime` of that `tm`. The clipped string starts empty and the cached width starts at 0. It does not check `t` or the `localtime` result for `NULL`. See `docs/findings/BDateField-localtime.md`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:254`

### SetWidth

```cpp
void SetWidth(float);
```

Stores the width argument. `BDateColumn::DrawField()` writes the cell width minus 16 here, and compares a later cell against the full rectangle width.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:267`

### Width

```cpp
float Width();
```

Returns the width stored by `SetWidth()`, or 0 until that has been called. This method is not `const`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:274`

### SetClippedString

```cpp
void SetClippedString(const char*);
```

Replaces the clipped date text. A `NULL` pointer is stored as an empty string. It does not change the time values or the cached width.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:281`

### ClippedString

```cpp
const char* ClippedString();
```

Returns the clipped date text. The pointer is into the field's own `BString`. This method is not `const`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:288`

### Seconds

```cpp
time_t Seconds();
```

Returns the `time_t` that `mktime` produced in the constructor. Nothing else writes this value. `BDateColumn::CompareFields()` sorts on it.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:295`

### UnixTime

```cpp
time_t UnixTime();
```

Returns the `time_t` copied from the pointer passed to the constructor. `BDateColumn::DrawField()` formats this value, not `Seconds()`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:302`
