# BRegion

- Header: `<Region.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BRegion` leaves out.

## Methods

### MoveFrom

```cpp
void MoveFrom(BRegion& other);
```

If `other.CountRects()` is `0` or less, calls `MakeEmpty()` on this
region and returns. `other` is left as it was. `MakeEmpty()` sets the
bounds and the count to zero and does not free `fData`.

If the count is `1`, calls `Set(other.FrameInt())` and then
`other.MakeEmpty()`.

If the count is greater than `1`, copies `other`'s count, data size,
bounds, and `fData` pointer, then sets `other`'s count and data size to
`0`, its bounds to `{0, 0, 0, 0}`, and its `fData` to `NULL`. The
destination's previous `fData` is not freed. A move from the same region
in this branch writes that pointer onto itself and then stores `NULL`
through `other`, so the array is leaked and the region is left with
count `0`.

Source: `src/kanso/kits/interface/Region.cpp:156`
