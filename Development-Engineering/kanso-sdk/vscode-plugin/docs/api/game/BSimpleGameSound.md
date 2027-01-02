# BSimpleGameSound

- Header: `<SimpleGameSound.h>`
- Kit: game
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BSimpleGameSound`
leaves out.

## Methods

### Perform

```cpp
virtual status_t Perform(int32 selector, void* data);
```

Returns `B_ERROR`. `selector` and `data` are not read. This does not
call `BGameSound::Perform()`. The parameter type is `int32`, not
`perform_code`.

Source: `src/kanso/kits/game/SimpleGameSound.cpp:237`
