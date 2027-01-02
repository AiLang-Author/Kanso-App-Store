# BAbstractSocket

- Header: `<AbstractSocket.h>`
- Kit: network
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BAbstractSocket`
leaves out. `Accept()` has no body here. `Listen()` and `AcceptNext()`
are the shared implementation the concrete sockets call.

## Methods

### IsListening

```cpp
virtual bool IsListening() const;
```

Returns the flag set by a successful `Listen()`. It does not ask the
socket. `Disconnect()` closes the fd and clears the bound and connected
flags, and it does not clear this one, so the flag can stay true after
the fd is gone.

Source: `src/kanso/kits/network/libnetapi/AbstractSocket.cpp:72`

### Listen

```cpp
virtual status_t Listen(int backlog = …);
```

Returns `B_NO_INIT` when the socket is not bound. Otherwise calls
`listen()` with `backlog`. On failure, stores the POSIX error in the
socket's init status and returns that error. On success, sets the
listening flag and returns `B_OK`. A socket that was already listening
is passed to `listen()` again.

Source: `src/kanso/kits/network/libnetapi/AbstractSocket.cpp:86`

### Accept

```cpp
virtual status_t Accept(BAbstractSocket*& _socket);
```

Pure virtual. This class does not accept a connection. `BSocket`,
`BDatagramSocket`, and `BSecureSocket` provide the body. There is no
function definition on `BAbstractSocket`.

Source: `src/kanso/libs/include/kanso/net/AbstractSocket.h:28`

### AcceptNext

```cpp
status_t AcceptNext(int& _acceptedSocket, BNetworkAddress& _peer);
```

Calls `accept()` on the current fd. On success, writes the peer address
into `_peer` and the new fd into `_acceptedSocket`, and returns `B_OK`.
The listening socket's own peer and connected flag are not changed.

On failure it returns the negative fd from `accept()`, which is -1, and
not `errno`. `_acceptedSocket` and `_peer` are left as they were. The
init status is not changed.

Source: `src/kanso/kits/network/libnetapi/AbstractSocket.cpp:258`
