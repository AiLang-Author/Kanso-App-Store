# BAboutWindow

- Header: `<AboutWindow.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A modal window that shows an application name, a version line, an icon stripe, a read-only text view, and an OK button. OK posts `B_QUIT_REQUESTED`. The window is not zoomable, closes on Escape, updates its size limits, and uses asynchronous controls. It opens at 400 by 200 points and then moves itself.

The name and version shown in the window are not the window title. The title is set once, from the catalog string `"About %app%"` in the `"AboutWindow"` context, with `%app%` replaced by the application name.

## Methods

### Constructor

```cpp
BAboutWindow(const char* appName, const char* signature);
```

Creates a `B_MODAL_WINDOW` with the flags above and `appName` as the `BWindow` name. The title is the catalog string described above. The view looks up `signature` in the roster: a 64 by 64 icon becomes the stripe, and the version line is filled by `Version()`'s initial text. `signature` may be `NULL`, in which case there is no icon and the version line is empty. The window is then moved to `AboutPosition()` of its 400 by 200 frame. That call runs on the thread that constructs the window, which is not the window thread yet.

Source: `src/kanso/kits/interface/AboutWindow.cpp:385`

### Destructor

```cpp
~BAboutWindow();
```

Removes the about view from the window and deletes it, so the window destructor does not delete it again.

Source: `src/kanso/kits/interface/AboutWindow.cpp:407`

### Show

```cpp
virtual void Show();
```

If the window is hidden, sets its workspaces to `B_CURRENT_WORKSPACE`. Then calls `BWindow::Show()`. The first successful `Show()` runs the looper. If the window has no `app_server` port, `BWindow::Show()` prints `kanso window: show skipped, no server port` and returns without running.

Source: `src/kanso/kits/interface/AboutWindow.cpp:419`

### AboutPosition

```cpp
BPoint AboutPosition(float width, float height);
```

A point that centers `width` on a screen and places `height` above the vertical middle. The screen is the screen of the `BWindow` whose thread is the caller, if the caller's looper is a `BWindow`. Otherwise `BScreen` is built with a `NULL` window. If that screen is not valid, the frame used is `(0, 0, 640, 480)`.

`x` is `screen.left + screen.Width() / 2 - width / 2`. `y` is `screen.top + screen.Height() / 4 - ceil(height / 3)`.

Source: `src/kanso/kits/interface/AboutWindow.cpp:434`

### AddDescription

```cpp
void AddDescription(const char* description);
```

Does nothing when `description` is `NULL`. Otherwise `AddText(description)`, so the string is one paragraph, not bold, because no contents list is passed.

Source: `src/kanso/kits/interface/AboutWindow.cpp:458`

### AddCopyright

```cpp
void AddCopyright(int32 firstCopyrightYear, const char* copyrightHolder,
	const char** extraCopyrights = NULL);
```

Inserts a copyright block into the text view. If the view already has text, two newlines come first. The first line is the copyright sign, then the years, then `copyrightHolder`. A `NULL` holder is replaced with an empty string. The years are `firstCopyrightYear` alone when that number's decimal form is the current calendar year, and `firstCopyrightYear-year` otherwise. The current year is `strftime("%Y")` of `localtime()`. That pointer is not checked. A later year than the clock still prints `first-current`.

Each extra string is a further line, copyright sign plus the string. `extraCopyrights` must be `NULL` or terminated by a `NULL` entry. The strings are copied into the text view during the call. The block ends with four spaces and the catalog string `"All Rights Reserved."`.

Source: `src/kanso/kits/interface/AboutWindow.cpp:468`

### AddAuthors

```cpp
void AddAuthors(const char** authors);
```

Does nothing when `authors` is `NULL`. Otherwise `AddText()` of the catalog string `"Written by:"` and `authors`. The array must be `NULL`-terminated.

Source: `src/kanso/kits/interface/AboutWindow.cpp:512`

### AddSpecialThanks

```cpp
void AddSpecialThanks(const char** thanks);
```

Does nothing when `thanks` is `NULL`. Otherwise `AddText()` of the catalog string `"Special thanks:"` and `thanks`. The array must be `NULL`-terminated.

Source: `src/kanso/kits/interface/AboutWindow.cpp:525`

### AddVersionHistory

```cpp
void AddVersionHistory(const char** history);
```

Does nothing when `history` is `NULL`. Otherwise `AddText()` of the catalog string `"Version history:"` and `history`. The array must be `NULL`-terminated.

Source: `src/kanso/kits/interface/AboutWindow.cpp:538`

### AddExtraInfo

```cpp
void AddExtraInfo(const char* extraInfo);
```

Does nothing when `extraInfo` is `NULL`. Otherwise inserts it into the text view, with two newlines in front when the view is not empty. No header and no bold run.

Source: `src/kanso/kits/interface/AboutWindow.cpp:551`

### AddText

```cpp
void AddText(const char* header, const char** contents = NULL);
```

Inserts into the read-only text view. When the view is not empty, the insertion starts with two newlines. A non-`NULL` `header` is written next. A non-`NULL` `contents` array, which must be `NULL`-terminated, follows: a newline, then one line per entry. Entries are indented by four spaces when `header` is not `NULL`, and not indented when it is. The strings are copied during the call.

When both `header` and `contents` are not `NULL`, the header range is set to `be_bold_font`. A header with no contents is not made bold.

Source: `src/kanso/kits/interface/AboutWindow.cpp:567`

### Icon

```cpp
BBitmap* Icon();
```

Returns the stripe's bitmap, or `NULL` when there is none. The window owns it. Do not delete it.

Source: `src/kanso/kits/interface/AboutWindow.cpp:600`

### SetIcon

```cpp
virtual void SetIcon(BBitmap* icon);
```

Deletes the previous bitmap and keeps `icon`, including `NULL`. The stripe's width becomes the bitmap width plus 24, or 0 when `icon` is `NULL`. The window owns the new bitmap.

Source: `src/kanso/kits/interface/AboutWindow.cpp:607`

### Name

```cpp
const char* Name();
```

Returns the name string view's text. That is `appName` until `SetName()`. It is not the window title.

Source: `src/kanso/kits/interface/AboutWindow.cpp:614`

### SetName

```cpp
virtual void SetName(const char* name);
```

Replaces the name shown in the view. Does not change the window title.

Source: `src/kanso/kits/interface/AboutWindow.cpp:621`

### Version

```cpp
const char* Version();
```

Returns the version string view's text. At construction that text comes from the app file found by `signature`. The roster must find the app and the file must open. A version of 0.0.0, a missing signature, or a failed lookup leaves it empty. Otherwise the catalog word `"Version"`, a space, `major.middle`, then `.minor` only when `minor` is greater than 0, then a hyphen and a variety word when the variety is development, alpha, beta, gamma, or gold master. Other varieties add nothing. `SetVersion()` replaces this text and does not read the file again.

Source: `src/kanso/kits/interface/AboutWindow.cpp:628`

### SetVersion

```cpp
virtual void SetVersion(const char* version);
```

Replaces the version line. Does not look up the application.

Source: `src/kanso/kits/interface/AboutWindow.cpp:635`
