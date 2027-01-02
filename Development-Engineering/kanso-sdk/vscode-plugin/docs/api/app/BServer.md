# BServer

- Header: `<Server.h>`
- Kit: app
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A `BApplication` that can skip the app_server connection at construction and
do it later with `InitGUIContext()`. There is still only one
`BApplication`. A second one hits `debugger()` from `BApplication::_InitData`
with the text that two were created. With the debugger disabled it goes on, and
`be_app` is then the second one. The looper is not locked by these
methods.

Construction runs the normal application init: signature check, registrar,
and `be_app`. If `initGUI` is true it also connects to `app_server` and
initializes the interface kit. Pass a non-NULL `error` to get that status
back. A NULL `error` and a failed init prints the status and calls
`exit(0)` from `BApplication::_InitData`, so the `BServer` constructor body
does not run.

## Methods

### Constructor

```cpp
BServer(const char* signature, bool initGUI, status_t* error);
BServer(const char* signature, const char* looperName, port_id port,
	bool initGUI, status_t* error);
```

Both forward to `BApplication(signature, looperName, port, initGUI, error)`.
The short form uses a NULL looper name and port `-1`. A NULL looper name
becomes `"AppLooperPort"`. A negative port makes `BLooper` create a port,
and `BApplication` then sets `fOwnsPort` false. The looper destructor
closes and `delete_port`s the message port only when `fOwnsPort` is true,
so that created port is not released there. If the registrar had
pre-registered this team, `_InitData` may already have `delete_port`d it
and swapped in the registrar's port (`Application.cpp` around the
pre-registered port check). A port of 0 or more is kept and is owned: the
destructor deletes it.

After `BApplication` returns, `fGUIContextInitialized` is true only when
`initGUI` was true and (`error` is NULL or `*error` is `B_OK`). A failed
init with a non-NULL `error` leaves it false, so `InitGUIContext()` will
try again.

Source: `src/kanso/kits/app/Server.cpp:14`, `src/kanso/kits/app/Server.cpp:23`

### InitGUIContext

```cpp
status_t InitGUIContext();
```

Returns `B_OK` immediately when this server already initialized the GUI,
either here or because construction was called with `initGUI` true and
succeeded. Otherwise it calls `BApplication::_InitGUIContext()` and stores
whether that returned `B_OK`.

`_InitGUIContext` (`Application.cpp`) connects to `app_server` and then
initializes the interface kit. The connect sends `AS_CREATE_APP` with the
reply port, the looper port, the team, the handler token, and the
signature. `Desktop::_DispatchMessage` builds a `ServerApp`. On failure it
replies with that status. On success `ServerApp::_MessageLooper` replies
`B_OK` plus its port, a read-only shared chunk, that chunk's file
descriptor when it has one, and the server team. The client keeps the new
port and the shared mapping.

If the reply is missing or the status is not `B_OK`, `_ConnectToServer`
drops the status, calls `debugger()` with "couldn't obtain new app_server
comm port", and returns `B_ERROR`. `debugger()` writes the text to stderr
and raises `SIGTRAP` unless the debugger is disabled. The server's
`B_NO_MEMORY` or `InitCheck` status is not returned.

The interface-kit init builds an `AppServerLink`. That constructor calls
`debugger()` when `be_app` is NULL. `be_app` is set only after the rest of
construction succeeded. Calling `InitGUIContext()` after a failed
constructor still enters `_InitGUIContext`. It connects to `app_server` first, and
returns `B_ERROR` if that fails. Only after a connection that worked does it stop
here, when `be_app` was never set.

Source: `src/kanso/kits/app/Server.cpp:35`
