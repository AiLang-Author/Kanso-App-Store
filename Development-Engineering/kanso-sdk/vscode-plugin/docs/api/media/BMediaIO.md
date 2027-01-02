# BMediaIO

- Header: `<MediaIO.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base of a positionable media source. It subclasses `BPositionIO` and adds a
flags word. The constructor and destructor in this class do no work.
`GetFlags()` is pure virtual, so a usable object is always a subclass such
as `BAdapterIO`.

## Methods

### Constructor

```cpp
BMediaIO();
```

Does not set flags, a size, or a buffer. The body is empty. A subclass
constructor supplies whatever state the source needs.

Source: `src/kanso/kits/media/MediaIO.cpp:10`

### Destructor

```cpp
virtual ~BMediaIO();
```

Does nothing. The body is empty. A subclass destructor releases whatever
that subclass owns.

Source: `src/kanso/kits/media/MediaIO.cpp:21`

### GetFlags

```cpp
virtual void GetFlags(int32* flags) const;
```

Has no body in this class. The subclass writes `media_io_flags` through
`flags`. `B_MEDIA_STREAMING`, `B_MEDIA_MUTABLE_SIZE`, and
`B_MEDIA_SEEKABLE` are the flags defined beside the class. This declaration
does not check `flags` for `NULL`.

Source: `src/kanso/libs/include/kanso/media/MediaIO.h:29`
