# BSizeField

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The cell value for a `BSizeColumn`. It stores one `off_t` byte count. The row that holds the field owns the field object. Negative sizes are stored as given. `BSizeColumn` draws a value under 1024 in bytes, and divides a larger one by 1024 for each step up to KiB, MiB, GiB or TiB.

## Methods

### Constructor

```cpp
BSizeField(off_t size);
```

Stores `size` and nothing else.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:381`

### SetSize

```cpp
void SetSize(off_t);
```

Replaces the stored byte count. It does not notify a column list, so a visible cell keeps the old text until something else invalidates it.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:389`

### Size

```cpp
off_t Size();
```

Returns the stored byte count. This method is not `const`. `BSizeColumn` reads it for both drawing and sorting.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:396`
