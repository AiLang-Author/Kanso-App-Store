# BTranslationUtils

- Header: `<TranslationUtils.h>`
- Kit: translation
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BTranslationUtils`
leaves out. Both are declared and have no function body in this commit.

## Methods

### SetBitmapColorSpace

```cpp
static void SetBitmapColorSpace(color_space space);
```

Declared on `BTranslationUtils` and not defined under `src/kanso` or
`src/haiku-upstream`. A program that calls it does not link.

Unknown: which color space a body would store.

Source: `src/kanso/libs/include/kanso/translation/TranslationUtils.h:50`

### BitmapColorSpace

```cpp
static color_space BitmapColorSpace();
```

Declared on `BTranslationUtils` and not defined under `src/kanso` or
`src/haiku-upstream`. A program that calls it does not link.

Unknown: what color space a body would return.

Source: `src/kanso/libs/include/kanso/translation/TranslationUtils.h:51`
