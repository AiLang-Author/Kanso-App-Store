# BOptionPopUp

- Header: `<OptionPopUp.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BOptionPopUp`
leaves out. Each public constructor builds a popup and a menu field
named `"_menu"`.

## Methods

### Constructor

```cpp
BOptionPopUp(BRect frame, const char* name, const char* label, BMessage* message, uint32 resizeMask = …, uint32 flags = …);
BOptionPopUp(BRect frame, const char* name, const char* label, BMessage* message, bool fixed, uint32 resizeMask = …, uint32 flags = …);
BOptionPopUp(const char* name, const char* label, BMessage* message, uint32 flags = …);
```

The first two pass `frame`, `name`, `label`, `message`, `resizeMask`,
and `flags` to `BOptionControl`. Both allocate `new BPopUpMenu(label,
true, true)` and a `BMenuField` on `Bounds()` named `"_menu"`. The
second passes `fixed` into that `BMenuField`. The third passes `name`,
`label`, `message`, and `flags` to `BOptionControl`, calls
`SetLayout(new BGroupLayout(B_HORIZONTAL))`, and uses the layout
`BMenuField` constructor with the same popup. Each `AddChild`s the
field. None of the `new` results are checked.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:31`, `src/kanso/kits/interface/OptionPopUp.cpp:51`, `src/kanso/kits/interface/OptionPopUp.cpp:61`

### MenuField

```cpp
BMenuField* MenuField();
```

Returns `fMenuField`. It does not check the pointer.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:84`

### AttachedToWindow

```cpp
virtual void AttachedToWindow();
```

Calls `BOptionControl::AttachedToWindow()`. When the menu field has a
menu, the divider is `StringWidth` of the field label, plus `8` when
that width is greater than 0, and every item's target is set to this
control.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:198`

### SetLabel

```cpp
virtual void SetLabel(const char* text);
```

Calls `BControl::SetLabel(text)` and `fMenuField->SetLabel(text)`. The
divider is then the menu field's current label width, plus `8` when
that width is greater than 0. `fMenuField` is not checked.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:224`

### SetValue

```cpp
virtual void SetValue(int32 value);
```

Calls `BControl::SetValue(value)`. A `NULL` menu returns. Otherwise it
walks the items. An item with a message is marked when its `"be:value"`
int32 equals `value`, and the walk stops. `FindInt32` failure is not
checked, so `itemValue` stays uninitialized and is still compared.
`fMenuField` is not checked before `Menu()`.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:242`

### SetEnabled

```cpp
virtual void SetEnabled(bool enabled);
```

Calls `BOptionControl::SetEnabled(enabled)`. When `fMenuField` is not
`NULL`, it calls `SetEnabled(enabled)` on the field too.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:268`

### GetPreferredSize

```cpp
virtual void GetPreferredSize(float* _width, float* _height);
```

Asks `fMenuField` for its preferred size. There is no `NULL` check. A
non-NULL `_height` becomes the larger of that height and the control
font's ascent, descent, and leading plus `10`. A non-NULL `_width`
becomes the menu width plus `StringWidth(BControl::Label())` plus `8`
plus `25`.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:283`

### ResizeToPreferred

```cpp
virtual void ResizeToPreferred();
```

Calls `GetPreferredSize` and `ResizeTo` with those two floats. It then
sets the divider to `StringWidth(BControl::Label()) + 8`, including
when the label width is 0.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:307`

### Overrides

- `AllAttached`: calls `BOptionControl::AllAttached()`.
- `MessageReceived`: calls `BOptionControl::MessageReceived()`.

Source: `src/kanso/kits/interface/OptionPopUp.cpp:189`, `src/kanso/kits/interface/OptionPopUp.cpp:214`
