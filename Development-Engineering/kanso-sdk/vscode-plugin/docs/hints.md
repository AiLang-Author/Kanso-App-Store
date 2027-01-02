# Snippets and warnings

Snippets are offered in C++ files. Type the prefix and accept the completion.
Each one is a whole piece that compiles against the Kanso headers: fill the
stops, or leave the defaults.

| Prefix | What it inserts |
|---|---|
| `kanso-window` | A titled window, one button, a layout, and `MessageReceived` |
| `kanso-view` | A view whose `Draw` uses the system colours |
| `kanso-message` | `MessageReceived` with the base class in `default` |
| `kanso-layout` | `BLayoutBuilder` instead of a pixel rectangle on a control |
| `kanso-menubar` | A menu bar. The custom message still has to be handled |
| `kanso-filepanel` | A `BFilePanel` aimed at a window |
| `kanso-looper` | A worker `BLooper`. It sends a message back; it does not touch the view |
| `kanso-settings` | Load and save a `BMessage` in the user's settings directory |
| `kanso-alert` | A `BAlert` whose button says what will happen |

The window's own `BRect` is the frame it opens at. Controls inside a layout do
not get one.

## Warnings

`kanso.hints` is on by default. The warnings are on the open C++ file. A check
that is often wrong is not here: a picture or a game keeps its own colours, a
`BRect` of zero is a placeholder, and a kit message such as `B_QUIT_REQUESTED`
is handled by the base class.

| Code | What it says |
|---|---|
| `message-unhandled` | A message is posted, sent, or given to a control, and nothing in this application handles it. It may be meant for another application. Building a `BMessage`, a drag, a `BMessage` subclass, or a menu item that is turned off, is not a warning. The whole application folder is read, not only the open file |
| `message-base` | A `void MessageReceived` on a window, a view, or a looper never calls the base class, so unknown messages are lost. When `default` is empty, the fix names the base class. A method that returns `bool`, or a class that is not a handler, is left alone |
| `color-number` | `SetViewColor(216, 216, 216)` or `SetViewColor(222, 222, 222)`, the old panel greys. The fix uses the panel colour. Black, white, any other number, `SetLowColor`, and a colour inside `BeginPicture` are left alone |
| `layout-pixels` | A control is built with a pixel `BRect` in a function that also builds a layout |
| `thread-lock` | A window or view method runs on another object from `spawn_thread`, or from a `BLooper` that is not the window, and that function never locks. A call on `this`, and `Activate()`, are not that case |

`// kanso-hint: off` at the end of a line skips that line. On a line by itself,
it skips the next line.

Warnings look at a file on its own when it is not inside an application folder
(`CMakeLists.txt` with `kanso_port_program`, or a port). The message then says
"in this file".
