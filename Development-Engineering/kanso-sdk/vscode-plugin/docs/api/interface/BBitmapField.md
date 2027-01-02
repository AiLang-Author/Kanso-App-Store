# BBitmapField

- Header: `<ColumnTypes.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The cell value for a `BBitmapColumn`. It stores a `BBitmap` pointer and does not delete it. Replacing the pointer, or destroying the field, leaves the bitmap allocated. The caller owns the bitmap for the whole time the field can draw it. The row owns the field object.

## Methods

### Constructor

```cpp
BBitmapField(BBitmap* bitmap);
```

Stores `bitmap`, including `NULL`. It does not copy the pixels and it does not take ownership.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:595`

### Bitmap

```cpp
const BBitmap* Bitmap();
```

Returns the stored pointer, or `NULL` if that is what was stored. This method is not `const`. The caller still owns the bitmap.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:603`

### SetBitmap

```cpp
void SetBitmap(BBitmap* bitmap);
```

Replaces the stored pointer. It does not delete the previous bitmap, and it does not invalidate a column list that is showing this field.

Source: `src/kanso/kits/interface/ColumnTypes.cpp:610`
