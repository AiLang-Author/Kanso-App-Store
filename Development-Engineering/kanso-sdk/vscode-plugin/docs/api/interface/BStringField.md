# BStringField

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The cell value for a `BStringColumn`. It keeps the full string, a clipped copy used while drawing, and the cell width that clipped copy was built for. The row that holds the field owns the field object. This class does not own anything beyond those three `BString` and `float` members.

## Methods

### Constructor

```cpp
BStringField(const char* string);
```

Copies `string` into both the full text and the clipped text, and sets the cached width to 0. A `NULL` pointer is stored as an empty string, because `BString`'s constructor replaces `NULL` with `""`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:131`

### SetString

```cpp
void SetString(const char* string);
```

Replaces the full text, clears the clipped text, and sets the cached width to 0 so the next draw rebuilds the clip. A `NULL` pointer is stored as an empty string.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:141`

### String

```cpp
const char* String() const;
```

Returns the full text. The pointer is into the field's own `BString` and is valid until the next call that changes that string, or until the field is deleted.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:150`

### SetClippedString

```cpp
void SetClippedString(const char* string);
```

Replaces the clipped text only. It does not change the full text or the cached width. A `NULL` pointer is stored as an empty string. `BStringColumn::DrawField()` is the caller that fills this in.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:171`

### HasClippedString

```cpp
bool HasClippedString() const;
```

Returns true when the clipped text is not empty. An empty clipped string means the draw path should use `String()` instead.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:178`

### ClippedString

```cpp
const char* ClippedString();
```

Returns the clipped text. The pointer is into the field's own `BString`. This method is not `const`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:185`

### SetWidth

```cpp
void SetWidth(float);
```

Stores the width argument and nothing else. `BStringColumn::DrawField()` passes the cell width minus the two 8-pixel margins, and treats a later cell of a different width as stale.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:157`

### Width

```cpp
float Width();
```

Returns the width stored by `SetWidth()`, or 0 until that has been called. This method is not `const`.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:164`
