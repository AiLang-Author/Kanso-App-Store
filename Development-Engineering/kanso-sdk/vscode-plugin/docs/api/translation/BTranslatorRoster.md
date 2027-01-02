# BTranslatorRoster

- Header: `<TranslatorRoster.h>`
- Kit: translation
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BTranslatorRoster`
leaves out.

## Methods

### AcquireTranslator

```cpp
BTranslatorReleaseDelegate* AcquireTranslator(int32 translatorID);
```

Locks `fPrivate` and looks up `translatorID`. An unknown id returns
`NULL`. Otherwise it calls `Acquire()` on that translator and returns
`new BTranslatorReleaseDelegate(translator)`. The `new` result is not
checked here.

Source: `src/kanso/kits/translation/TranslatorRoster.cpp:1791`
