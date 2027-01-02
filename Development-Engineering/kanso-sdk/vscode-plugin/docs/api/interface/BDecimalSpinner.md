# BDecimalSpinner

- Header: `<DecimalSpinner.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BAbstractSpinner` that stores a `double`. The range starts at 0 through 100, the step at 1, the precision at 2, and the value at 0. The text view is right-aligned. Characters 0 through 42, `'/'`, and 58 through 127 are disallowed, so the field accepts `+`, `-`, digits, `'.'`, `','`, and codes above 127.

`SetValue()` clamps with `if` / `else if`. When the minimum is greater than the maximum, a value below the minimum becomes the minimum and the maximum test does not run. See `docs/findings/BDecimalSpinner-suite-and-clamp.md`.

## Methods

### Constructor

```cpp
BDecimalSpinner(BRect frame, const char* name, const char* label,
	BMessage* message, uint32 resizingMode = B_FOLLOW_LEFT_TOP,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BDecimalSpinner(const char* name, const char* label, BMessage* message,
	uint32 flags = B_WILL_DRAW | B_NAVIGABLE);
BDecimalSpinner(BMessage* data);
```

The first two forward their arguments to `BAbstractSpinner` and then set the defaults above, allocate a `BNumberFormat` at precision 2, and filter the text view. The archive constructor does that first, then replaces each field that is present in `data`: `"_min"`, `"_max"`, `"_precision"`, `"_step"`, and `"_val"`. A missing field keeps the default. It does not check `data` for `NULL`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:119`

### Destructor

```cpp
~BDecimalSpinner();
```

Deletes the number format. It does not delete the text view. That view is a child, and `BView` destroys children.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:160`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* data);
```

Returns a new spinner when `validate_instantiation` accepts the class name `"DecimalSpinner"`. Otherwise it returns `NULL`. The new object is the caller's.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:167`

### Archive

```cpp
virtual status_t Archive(BMessage* data, bool deep = true) const;
```

Archives the base spinner, then adds the class name `"DecimalSpinner"` even when the base archive failed. On success it adds `"_min"`, `"_max"`, `"_precision"`, `"_step"`, and `"_val"`, and returns the first error. It does not check `data` for `NULL`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:177`

### GetSupportedSuites

```cpp
virtual status_t GetSupportedSuites(BMessage* message);
```

Adds `"suite/vnd.Kanso-decimal-spinner"` and a property table for `MaxValue`, `MinValue`, `Precision`, `Step`, and `Value`, then calls `BView::GetSupportedSuites()`. It does not call `BAbstractSpinner::GetSupportedSuites()`. This class does not override `ResolveSpecifier()`, so the base still forwards to `BControl`, whose match list is `Enabled`, `Label`, and `Value`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:202`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

Calls `SetValue(fValue)` and then `BAbstractSpinner::AttachedToWindow()`. `SetValue()` can invoke when the stored value is outside the range or otherwise changes. The base method then calls `BControl::SetValue()` with the control's own `int32` value. `BDecimalSpinner` never writes that one, and it is not the `double`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:214`

### Increment

```cpp
virtual void Increment();
```

Calls `SetValue(Value() + Step())`. The sum is a `double`. `SetValue()` clamps, and it invokes only when the stored value changes.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:230`

### Decrement

```cpp
virtual void Decrement();
```

Calls `SetValue(Value() - Step())`. The difference is a `double`. `SetValue()` clamps, and it invokes only when the stored value changes.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:223`

### SetEnabled

```cpp
virtual void SetEnabled(bool enable);
```

Returns immediately when `IsEnabled()` is already `enable`. Otherwise it enables the increment arrow only when `enable` is true and `Value()` is below the maximum, and the decrement arrow only when `enable` is true and `Value()` is above the minimum. Then it calls `BAbstractSpinner::SetEnabled()`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:237`

### Precision

```cpp
uint32 Precision() const;
```

Returns the stored precision. The default is 2. `SetValueFromText()` rounds to this many decimal places. `SetValue(double)` does not.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:40`

### SetPrecision

```cpp
virtual void SetPrecision(uint32 precision);
```

Stores `precision` and sets it on the number format. The same value returns without writing. It does not rewrite the text view, so the visible digits stay as they were until the next `SetValue()`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:250`

### MinValue

```cpp
double MinValue() const;
```

Returns the stored minimum. The default is 0.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:43`

### SetMinValue

```cpp
virtual void SetMinValue(double min);
```

Stores `min` and calls `SetValue(Value())`, which reclamps, rewrites the text, and can invoke. It does not reject a minimum above the maximum.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:261`

### MaxValue

```cpp
double MaxValue() const;
```

Returns the stored maximum. The default is 100.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:46`

### SetMaxValue

```cpp
virtual void SetMaxValue(double max);
```

Stores `max` and calls `SetValue(Value())`, which reclamps, rewrites the text, and can invoke. It does not reject a maximum below the minimum.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:269`

### Range

```cpp
void Range(double* min, double* max);
```

Writes the minimum through `min` and the maximum through `max`. It does not check either pointer for `NULL`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:277`

### SetRange

```cpp
virtual void SetRange(double min, double max);
```

Calls `SetMinValue(min)` and then `SetMaxValue(max)`. Each of those calls `SetValue()`, so one range change can invoke twice.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:285`

### Step

```cpp
double Step() const;
```

Returns the stored step. The default is 1. `Increment()` and `Decrement()` add and subtract this value.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:52`

### SetStep

```cpp
virtual void SetStep(double step);
```

Stores `step` and nothing else. A later `Increment()` or `Decrement()` uses the new step. The current value is left as it is.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:53`

### Value

```cpp
double Value() const;
```

Returns the stored `double`. This is not `BControl::Value()`, which is a separate `int32`. `SetValue(double)` updates this field and does not write the control's `int32`.

Source: `src/kanso/libs/include/kanso/interface/DecimalSpinner.h:55`

### SetValue

```cpp
virtual void SetValue(int32 value);
virtual void SetValue(double value);
```

The `int32` overload casts to `double` and calls the other one. The `double` overload clamps with `if (value < fMinValue) value = fMinValue; else if (value > fMaxValue) value = fMaxValue`, formats the result into the text view, and enables each arrow when the control is enabled and the value has not reached that end. If the clamped value equals the stored value, it returns. Otherwise it stores the value, calls `ValueChanged()`, `Invoke()`, and `Invalidate()`. It does not round to `Precision()`, and it does not call `BControl::SetValue()`.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:293`

### SetValueFromText

```cpp
virtual void SetValueFromText();
```

Parses the text view with the number format. On `B_OK` it calls `SetValue()` with that number rounded to `Precision()` decimal places by `floor(value * 10^n + 0.5) / 10^n`. A failed parse leaves the stored value unchanged.

Source: `src/kanso/kits/interface/DecimalSpinner.cpp:330`
