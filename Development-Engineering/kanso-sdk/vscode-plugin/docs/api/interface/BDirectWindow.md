# BDirectWindow

- Header: `<DirectWindow.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BDirectWindow`
leaves out. Each one calls the same method on `BWindow` and adds nothing
of its own. Direct framebuffer work lives in the constructor and in
`DirectConnected()`, which are not on this page.

## Methods

### Overrides

- `Quit`: calls `BWindow::Quit()`.
- `DispatchMessage`: calls `BWindow::DispatchMessage()`.
- `MessageReceived`: calls `BWindow::MessageReceived()`.
- `FrameMoved`: calls `BWindow::FrameMoved()`.
- `FrameResized`: calls `BWindow::FrameResized()`.
- `WorkspacesChanged`: calls `BWindow::WorkspacesChanged()`.
- `WorkspaceActivated`: calls `BWindow::WorkspaceActivated()`.
- `Minimize`: calls `BWindow::Minimize()`.
- `Zoom`: calls `BWindow::Zoom()`.
- `ScreenChanged`: calls `BWindow::ScreenChanged()`.
- `MenusBeginning`: calls `BWindow::MenusBeginning()`.
- `MenusEnded`: calls `BWindow::MenusEnded()`.
- `WindowActivated`: calls `BWindow::WindowActivated()`.
- `Show`: calls `BWindow::Show()`.
- `Hide`: calls `BWindow::Hide()`.
- `ResolveSpecifier`: returns `BWindow::ResolveSpecifier()`.
- `GetSupportedSuites`: returns `BWindow::GetSupportedSuites()`.
- `Perform`: returns `BWindow::Perform()`.

Source: `src/kanso/kits/interface/DirectWindow.cpp:52`, `src/kanso/kits/interface/DirectWindow.cpp:59`, `src/kanso/kits/interface/DirectWindow.cpp:66`, `src/kanso/kits/interface/DirectWindow.cpp:73`, `src/kanso/kits/interface/DirectWindow.cpp:80`, `src/kanso/kits/interface/DirectWindow.cpp:87`, `src/kanso/kits/interface/DirectWindow.cpp:94`, `src/kanso/kits/interface/DirectWindow.cpp:101`, `src/kanso/kits/interface/DirectWindow.cpp:108`, `src/kanso/kits/interface/DirectWindow.cpp:115`, `src/kanso/kits/interface/DirectWindow.cpp:122`, `src/kanso/kits/interface/DirectWindow.cpp:129`, `src/kanso/kits/interface/DirectWindow.cpp:136`, `src/kanso/kits/interface/DirectWindow.cpp:143`, `src/kanso/kits/interface/DirectWindow.cpp:150`, `src/kanso/kits/interface/DirectWindow.cpp:157`, `src/kanso/kits/interface/DirectWindow.cpp:165`, `src/kanso/kits/interface/DirectWindow.cpp:172`
