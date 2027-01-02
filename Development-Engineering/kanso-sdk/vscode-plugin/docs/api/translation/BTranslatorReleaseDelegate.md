# BTranslatorReleaseDelegate

- Header: `<TranslatorRoster.h>`
- Kit: translation
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Holds one reference to a `BTranslator` and drops it in `Release()`.
`BTranslatorRoster::AcquireTranslator()` is the usual way to get one: it
locks the roster, finds the translator by id, calls `BTranslator::Acquire()`,
and returns `new BTranslatorReleaseDelegate(translator)`. An unknown id
returns `NULL` and does not construct a delegate.

The delegate does not own the translator beyond that one reference. It does
own itself: `Release()` deletes the delegate. There is no other destructor
work. Skipping `Release()` leaks the delegate and leaves the reference
held. Calling `Release()` twice uses the object after it was deleted.

## Methods

### Constructor

```cpp
BTranslatorReleaseDelegate(BTranslator* translator);
```

Stores `translator` and does not call `Acquire()`. A `NULL` pointer is
stored. `Release()` then crashes on that pointer. Use this constructor
only when the caller has already acquired, which `AcquireTranslator()` has
done. Constructing one around a translator you did not acquire still drops
a reference in `Release()`, and that can delete the translator.

Source: `src/kanso/kits/translation/TranslatorRoster.cpp:1257`

### Release

```cpp
void Release();
```

Calls `BTranslator::Release()` and then `delete this`. The translator's
`Release()` drops the refcount. If the count stays above zero it returns
the translator and the object stays. If the count hits zero and the
translator was never given to a roster, `BTranslator::Release()` deletes
it. If it has a roster, it sends that roster `B_DELETE_TRANSLATOR` with
the pointer and the id, ignores the `SendMessage` result, and does not
delete itself. The roster's handler, `BTranslatorRoster::Private`, removes
the id, `delete`s the translator, and unloads the add-on image when that
was the last translator from it. The delegate is already deleting itself
either way, so it must not be used again.

Source: `src/kanso/kits/translation/TranslatorRoster.cpp:1265`
