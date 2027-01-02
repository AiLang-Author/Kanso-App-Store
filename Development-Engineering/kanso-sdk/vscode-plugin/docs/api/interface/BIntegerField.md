# BIntegerField

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The cell value for a `BIntegerColumn`. It stores one `int32`. The row that holds the field owns the field object. `GraphColumn` (not a page in this lane) also reads this class and treats the number as a percentage.

## Methods

### Constructor

```cpp
BIntegerField(int32 number);
```

Stores `number` and nothing else.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:495`

### SetValue

```cpp
void SetValue(int32);
```

Replaces the stored number. It does not notify a column list, so a visible cell keeps the old text until something else invalidates it.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:503`

### Value

```cpp
int32 Value();
```

Returns the stored number. This method is not `const`. `BIntegerColumn` reads it for both drawing and sorting.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:510`
