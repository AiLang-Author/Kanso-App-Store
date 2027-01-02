# BField

- Header: `<ColumnListView.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One cell of a `BColumnListView`: the value where one row meets one logical column. The base object holds nothing. A row stores the pointer and deletes it. Subclasses in `ColumnTypes.h` carry the actual value.

## Methods

### Constructor

```cpp
BField();
```

Does nothing. The row that receives this field in `BRow::SetField()` owns it and deletes it, including when the row itself is deleted.

Source: `src/kanso/kits/interface/ColumnListView.cpp:519`
