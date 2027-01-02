# BShape

- Header: `<Shape.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BShape` leaves out.

## Methods

### MoveFrom

```cpp
void MoveFrom(BShape& other);
```

Copies `other.fState` and `other.fBuildingOp`, swaps `fPrivateData` with
`other`, then calls `other.Clear()`. `Clear()` frees the point and
opcode lists now held by `other` (the previous contents of this shape)
and sets that shape's counts and `fState` to zero. A move from the same
shape swaps the pointer with itself and then `Clear()` empties it.

Source: `src/kanso/kits/interface/Shape.cpp:348`
