# BPopUpMenu

- Header: `<PopUpMenu.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BPopUpMenu` leaves
out. The mouse hooks call `BView`, not `BMenu`. `Perform` calls this
class's methods by name, then `BMenu`.

## Methods

### Perform

```cpp
virtual status_t Perform(perform_code code, void* _data);
```

`PERFORM_CODE_MIN_SIZE` through `PERFORM_CODE_DO_LAYOUT` (1000–1008)
call the `BPopUpMenu::` method and return `B_OK`. This class does not
define those methods, so the inherited ones run, and a subclass override
is skipped. `_data` is not checked for `NULL`. `PERFORM_CODE_SET_ICON`
and every other code return `BMenu::Perform(code, _data)`.

Source: `src/kanso/kits/interface/PopUpMenu.cpp:181`

### Overrides

- `MessageReceived`: calls `BMenu::MessageReceived()`.
- `MouseDown`: calls `BView::MouseDown()`, not `BMenu::MouseDown()`.
- `MouseUp`: calls `BView::MouseUp()`, not `BMenu::MouseUp()`.
- `MouseMoved`: calls `BView::MouseMoved()`, not `BMenu::MouseMoved()`.
- `AttachedToWindow`: calls `BMenu::AttachedToWindow()`.
- `DetachedFromWindow`: calls `BMenu::DetachedFromWindow()`.
- `FrameMoved`: calls `BMenu::FrameMoved()`.
- `FrameResized`: calls `BMenu::FrameResized()`.
- `ResolveSpecifier`: returns `BMenu::ResolveSpecifier()`.
- `GetSupportedSuites`: returns `BMenu::GetSupportedSuites()`.
- `ResizeToPreferred`: calls `BMenu::ResizeToPreferred()`.
- `GetPreferredSize`: calls `BMenu::GetPreferredSize()`.
- `MakeFocus`: calls `BMenu::MakeFocus()`.
- `AllAttached`: calls `BMenu::AllAttached()`.
- `AllDetached`: calls `BMenu::AllDetached()`.

Source: `src/kanso/kits/interface/PopUpMenu.cpp:110`, `src/kanso/kits/interface/PopUpMenu.cpp:117`, `src/kanso/kits/interface/PopUpMenu.cpp:124`, `src/kanso/kits/interface/PopUpMenu.cpp:131`, `src/kanso/kits/interface/PopUpMenu.cpp:138`, `src/kanso/kits/interface/PopUpMenu.cpp:145`, `src/kanso/kits/interface/PopUpMenu.cpp:152`, `src/kanso/kits/interface/PopUpMenu.cpp:159`, `src/kanso/kits/interface/PopUpMenu.cpp:166`, `src/kanso/kits/interface/PopUpMenu.cpp:174`, `src/kanso/kits/interface/PopUpMenu.cpp:237`, `src/kanso/kits/interface/PopUpMenu.cpp:244`, `src/kanso/kits/interface/PopUpMenu.cpp:251`, `src/kanso/kits/interface/PopUpMenu.cpp:258`, `src/kanso/kits/interface/PopUpMenu.cpp:265`
