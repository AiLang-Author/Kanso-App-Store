# BSpinner

- Header: `<Spinner.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

An integer spinner: a label, a text field, and two buttons, built on `BAbstractSpinner`. The value starts at 0. The default range is `INT32_MIN` through `INT32_MAX`. The field is right-aligned and accepts only `+`, `-`, and the digits, plus any character above 127. Other bytes from 0 through 127 are rejected.

The buttons call `Increment()` and `Decrement()`. A button steps once on mouse-down, then again every 200000 microseconds while it stays pressed and the pointer remains inside it. Up and down arrows do the same, except when the button style is `SPINNER_BUTTON_HORIZONTAL_ARROWS`: then Control-left and Control-right step, and up and down do not. Enter, space, and leaving the field parse the text with `SetValueFromText()`.

Every change of the value, including a direct `SetValue()`, calls `Invoke()`. The return value is ignored.

## Methods

### Constructor

```cpp
BSpinner(BRect frame, const char* name, const char* label,
	BMessage* message, uint32 resizingMode = B_FOLLOW_LEFT | B_FOLLOW_TOP,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BSpinner(const char* name, const char* label, BMessage* message,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BSpinner(BMessage* data);
```

The first two build an abstract spinner with that frame or, for the second, no frame. `message` becomes the invocation message. The base forces `B_WILL_DRAW` and `B_FRAME_EVENTS` on as well. The range is the full `int32` span and the value is 0.

The archive form restores the abstract spinner, then `_min` and `_max`. A missing field leaves that end at `INT32_MIN` or `INT32_MAX`. The value restored by `BControl` is not clamped to that range until `AttachedToWindow()` or a later `SetValue()`.

Source: `src/kanso/kits/interface/Spinner.cpp:79`, `src/kanso/kits/interface/Spinner.cpp:88`, `src/kanso/kits/interface/Spinner.cpp:97`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* data);
```

Returns a new spinner when `data` validates as class `"Spinner"`. The name is not `"BSpinner"`. Otherwise `NULL`.

Source: `src/kanso/kits/interface/Spinner.cpp:117`

### Archive

```cpp
virtual status_t Archive(BMessage* data, bool deep = true) const;
```

Archives the abstract spinner, which already adds a `"class"` field of `"Spinner"`, then adds `"Spinner"` again, then `_min` and `_max`. Returns the first error from the base archive or from those integer fields. The second `AddString("class")` is not checked.

Source: `src/kanso/kits/interface/Spinner.cpp:127`

### Increment

```cpp
virtual void Increment();
```

`SetValue(Value() + 1)`. The addition happens before `SetValue()` clamps. Unknown: the result when `Value()` is `INT32_MAX`, because that is a signed overflow. The buttons and the arrow keys call this.

Source: `src/kanso/kits/interface/Spinner.cpp:171`, `src/kanso/kits/interface/AbstractSpinner.cpp:477`

### Decrement

```cpp
virtual void Decrement();
```

`SetValue(Value() - 1)`. The subtraction happens before `SetValue()` clamps. Unknown: the result when `Value()` is `INT32_MIN`, because that is a signed overflow.

Source: `src/kanso/kits/interface/Spinner.cpp:164`

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* message);
```

Adds the suite `"suite/vnd.Kanso-intenger-spinner"` (spelled that way) and a property list for `MinValue`, `MaxValue`, and `Value`, each as get and set of an `int32`. Then calls `BView::GetSupportedSuites()`, not the abstract spinner and not `BControl`, so `"suite/vnd.Kanso-spinner"` and `"suite/vnd.Be-control"` are not added. `message` is not checked here. `BSpinner` does not override `ResolveSpecifier()`. The abstract class forwards to `BControl`, whose list includes `Value` but not `MinValue` or `MaxValue`. Those two are advertised here and not matched.

Source: `src/kanso/kits/interface/Spinner.cpp:143`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

Calls `SetValue(Value())`, which rewrites the field and clamps to the range, and invokes only if the clamped value differs. Then the abstract spinner's `AttachedToWindow()`: if the messenger is invalid, the target becomes the window; the parent colors are adopted; the field's colors and whether it can be edited follow `IsEnabled()`.

Source: `src/kanso/kits/interface/Spinner.cpp:155`

### SetEnabled

```cpp
virtual void SetEnabled(bool enable);
```

Returns at once when the enabled state is already `enable`. Otherwise disables or enables each arrow: an arrow is enabled only when `enable` is true and the value is strictly inside that end of the range. Then calls the abstract spinner, which makes the field editable and navigable to match, updates its colors, and invalidates.

Source: `src/kanso/kits/interface/Spinner.cpp:178`

### MinValue

```cpp
int32 MinValue() const;
```

Returns the minimum. The default is `INT32_MIN`. Inline in the header.

Source: `src/kanso/libs/include/kanso/interface/Spinner.h:39`

### SetMinValue

```cpp
virtual void SetMinValue(int32 min);
```

Stores `min` with no check against the maximum, then `SetValue(Value())`. If the current value is below the new minimum, it is clamped and `Invoke()` runs.

Source: `src/kanso/kits/interface/Spinner.cpp:191`

### MaxValue

```cpp
int32 MaxValue() const;
```

Returns the maximum. The default is `INT32_MAX`. Inline in the header.

Source: `src/kanso/libs/include/kanso/interface/Spinner.h:42`

### SetMaxValue

```cpp
virtual void SetMaxValue(int32 max);
```

Stores `max` with no check against the minimum, then `SetValue(Value())`. A value above the new maximum is clamped, and that calls `Invoke()`.

Source: `src/kanso/kits/interface/Spinner.cpp:199`

### Range

```cpp
void Range(int32* min, int32* max);
```

Writes the minimum and the maximum through the two pointers. Neither pointer is checked. A `NULL` pointer is dereferenced.

Source: `src/kanso/kits/interface/Spinner.cpp:207`

### SetRange

```cpp
virtual void SetRange(int32 min, int32 max);
```

Calls `SetMinValue(min)` and then `SetMaxValue(max)`. Each of those calls `SetValue()`, so a value that misses the new minimum and then the new maximum invokes twice.

Source: `src/kanso/kits/interface/Spinner.cpp:215`

### SetValue

```cpp
virtual void SetValue(int32 value);
```

If `value` is below `MinValue()`, it becomes the minimum and the maximum is not applied. Otherwise, if it is above `MaxValue()`, it becomes the maximum. When the minimum is greater than the maximum, a value below the minimum stays at the minimum, which is then outside the maximum.

The field is rewritten as a decimal number of that result, even when the stored value does not change. The increment arrow is enabled when the control is enabled and the result is below the maximum. The decrement arrow is enabled when the control is enabled and the result is above the minimum.

If the result equals the current value, it returns. Otherwise it stores the value, calls `ValueChanged()`, calls `Invoke()`, and invalidates. `ValueChanged()` on the base does nothing, so a subclass can use it.

Source: `src/kanso/kits/interface/Spinner.cpp:223`

### SetValueFromText

```cpp
virtual void SetValueFromText();
```

Passes `atol()` of the field's text to `SetValue()`. An empty field or a field with no number is 0. The call is how Enter, space, and loss of focus commit a typed number.

Source: `src/kanso/kits/interface/Spinner.cpp:254`
