# BInputAdapter

- Header: `<AdapterIO.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BDataIO` that appends bytes to one `BAdapterIO`. The only way to obtain
one is `BAdapterIO::BuildInputAdapter()`. That adapter owns the object and
deletes it. There is no public constructor.

## Methods

### Destructor

```cpp
virtual ~BInputAdapter();
```

Does nothing. `BAdapterIO` deletes the object from its own destructor.
Deleting it yourself while the adapter still holds the pointer leaves that
adapter with a dangling pointer.

Source: `src/kanso/kits/media/AdapterIO.cpp:484`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Calls `BAdapterIO::BackWrite()` with the same buffer and size. That appends
the bytes at the adapter's back position and advances that position by the
number of bytes the inner buffer reports. The return value is that count,
or the inner write's error. `buffer` is not checked for `NULL` here.

Source: `src/kanso/kits/media/AdapterIO.cpp:490`
