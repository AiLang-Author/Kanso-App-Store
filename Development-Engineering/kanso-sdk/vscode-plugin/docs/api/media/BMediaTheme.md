# BMediaTheme

- Header: `<MediaTheme.h>`
- Kit: media
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Draws a `BParameterWeb`. One process-wide theme is kept behind a mutex. `PreferredTheme` creates `DefaultMediaTheme` ("Kanso theme") the first time it is needed. `MakeControlFor` and `MakeViewFor` are pure virtual. The default theme's view is a slider, a checkbox, a popup, or a text control, chosen from the parameter type and kind.

## Methods

### Name

```cpp
const char* Name();
```

Returns the name copied in the constructor. The theme frees it in the destructor.

Source: `src/kanso/kits/media/MediaTheme.cpp:35`

### Info

```cpp
const char* Info();
```

Returns the info string copied in the constructor. The theme frees it in the destructor.

Source: `src/kanso/kits/media/MediaTheme.cpp:42`

### ID

```cpp
int32 ID();
```

Returns the id stored in the constructor. The default argument is 0.

Source: `src/kanso/kits/media/MediaTheme.cpp:49`

### GetRef

```cpp
bool GetRef(entry_ref* ref);
```

Returns false when this theme was constructed without an `entry_ref`, or when `ref` is `NULL`. Otherwise it copies the stored ref and returns true.

Source: `src/kanso/kits/media/MediaTheme.cpp:56`

### ViewFor

```cpp
static BView* ViewFor(BParameterWeb* web, const BRect* hintRect = …, BMediaTheme* usingTheme = …);
```

A `NULL` theme uses `PreferredTheme()`. If that is also `NULL`, this returns a new `BStringView` whose text is "No BMediaTheme available, sorry!". Otherwise it returns `usingTheme->MakeViewFor(web, hintRect)`. The caller owns the returned view. The preferred-theme lock is released before `MakeViewFor` runs.

Source: `src/kanso/kits/media/MediaTheme.cpp:67`

### SetPreferredTheme

```cpp
static status_t SetPreferredTheme(BMediaTheme* defaultTheme = …);
```

Takes ownership of `defaultTheme` and returns `B_OK`. A `NULL` argument keeps the current theme when it is a `DefaultMediaTheme`. When the current theme is anything else, including `NULL`, it stores a new `DefaultMediaTheme` and does not delete the previous object. A non-`NULL` argument deletes the previous theme when the pointers differ, then stores the new one. The default argument is `NULL`.

Source: `src/kanso/kits/media/MediaTheme.cpp:88`

### PreferredTheme

```cpp
static BMediaTheme* PreferredTheme();
```

Returns the process-wide theme, creating a `DefaultMediaTheme` when none is stored. The registry owns that object. `SetPreferredTheme` is what deletes it.

Source: `src/kanso/kits/media/MediaTheme.cpp:118`

### MakeControlFor

```cpp
virtual BControl* MakeControlFor(BParameter* control);
```

Pure virtual. `DefaultMediaTheme` forwards to its parameter view. `MakeFallbackViewFor` is the static path that builds that view without a theme instance.

Source: `src/kanso/libs/include/kanso/media/MediaTheme.h:35`

### BackgroundBitmapFor

```cpp
virtual BBitmap* BackgroundBitmapFor(bg_kind bg = …);
```

Prints `UNIMPLEMENTED` and returns `NULL`. `bg` is not read. The default argument is `B_GENERAL_BG`.

Source: `src/kanso/kits/media/MediaTheme.cpp:136`

### BackgroundColorFor

```cpp
virtual rgb_color BackgroundColorFor(bg_kind bg = …);
```

Prints `UNIMPLEMENTED` and returns `ui_color(B_PANEL_BACKGROUND_COLOR)`. `bg` is not read. The default argument is `B_GENERAL_BG`.

Source: `src/kanso/kits/media/MediaTheme.cpp:144`

### ForegroundColorFor

```cpp
virtual rgb_color ForegroundColorFor(fg_kind fg = …);
```

Prints `UNIMPLEMENTED` and returns the color 255, 255, 255. `fg` is not read. The default argument is `B_GENERAL_FG`.

Source: `src/kanso/kits/media/MediaTheme.cpp:152`

### Constructor

```cpp
BMediaTheme(const char* name, const char* info, const entry_ref* addOn = …, int32 themeID = …);
```

Protected. Copies `name` and `info` with `strdup`. A `NULL` string is not rejected. A non-`NULL` `addOn` is copied and `GetRef` can then return it. A `NULL` `addOn` marks the theme as not an add-on. The default id is 0.

Source: `src/kanso/kits/media/MediaTheme.cpp:162`

### MakeViewFor

```cpp
virtual BView* MakeViewFor(BParameterWeb* web, const BRect* hintRect = …);
```

Pure virtual. `ViewFor` is what calls it. The default argument of `hintRect` is `NULL`. `DefaultMediaTheme` returns `NULL` for a `NULL` web, and otherwise a scroll view or a tab view of one scroll view per group.

Source: `src/kanso/libs/include/kanso/media/MediaTheme.h:62`

### MakeFallbackViewFor

```cpp
static BControl* MakeFallbackViewFor(BParameter* control);
```

A `NULL` control returns `NULL`. Otherwise `DefaultMediaTheme::MakeViewFor` builds the control. A null parameter returns `NULL`. A discrete parameter becomes a checkbox when its kind is `B_ENABLE` or `B_MUTE` or it has no items, and a popup otherwise. A continuous gain or master gain becomes a channel slider. Any other continuous parameter becomes a slider. A text parameter becomes a text control. `Kind()` and `Unit()` are used with no `NULL` check.

Source: `src/kanso/kits/media/MediaTheme.cpp:181`
