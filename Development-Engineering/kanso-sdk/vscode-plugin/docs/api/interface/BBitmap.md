# BBitmap

- Header: `<Bitmap.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BBitmap` leaves out.
The method is declared and has no function body in this commit.

## Methods

### SetDrawingFlags

```cpp
status_t SetDrawingFlags(uint32 flags);
```

Declared on `BBitmap` and not defined in this tree. A program that calls
it does not link. `Flags()` returns the creation flags stored when the
bitmap was built. Nothing in `Bitmap.cpp` assigns those flags after
construction except the constructors and the unarchive path.

Unknown: which bits a body would accept, and whether it would replace
the creation flags or only the view-drawing flags.

Source: `src/kanso/libs/include/kanso/interface/Bitmap.h:87`
