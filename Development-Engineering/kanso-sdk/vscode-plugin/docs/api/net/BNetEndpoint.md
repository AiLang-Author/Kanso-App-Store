# BNetEndpoint

- Header: `<NetEndpoint.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

An IPv4 socket. The one-argument constructor opens `AF_INET` with the socket
type you pass (`SOCK_STREAM` by default) and protocol 0. Bind, connect, send,
and receive all pass a `sockaddr_in`. An address that is not IPv4 fails those
calls. The object owns the descriptor from `socket()` or `dup()`. Use
`Close()`, not `close(Socket())`.

`InitCheck()` is `B_OK` when a descriptor is open and `B_NO_INIT` when it is
not. It does not return `fStatus`. After `SetOption()` fails the descriptor
is still open, `InitCheck()` is `B_OK`, and `Error()` is the negated errno.
`Error()` is that stored status. `B_NOT_ALLOWED` from `EPERM` is the same
value as `B_ERROR`.

## Methods

### Constructor

```cpp
BNetEndpoint(int type = SOCK_STREAM);
BNetEndpoint(int family, int type, int protocol);
BNetEndpoint(const BNetEndpoint& other);
BNetEndpoint(BMessage* archive);
```

The first two call `socket(family, type, protocol)`. The family of the first
is `AF_INET` and its protocol is 0. The timeout starts as
`B_INFINITE_TIMEOUT`. A failed `socket()` leaves `InitCheck()` at `B_NO_INIT`
and `Error()` at the negated errno.

The copy `dup()`s the descriptor. The two objects do not share one close.
A failed `dup()` sets `Error()` and leaves this side with no descriptor.
The addresses and the timeout are copied.

`archive` may be `NULL`, and then there is no socket. Otherwise it reads
`_BNetEndpoint_addr_addr` and `_BNetEndpoint_addr_port`, the same pair for
`_BNetEndpoint_peer`, then `_BNetEndpoint_timeout` and `_BNetEndpoint_proto`.
That last field is the socket type, not the protocol number. The protocol
stays 0 and the family stays `AF_INET`. A socket is opened only when every
one of those reads returned `B_OK`. The new socket is not bound or connected.
The saved addresses are only stored on the object.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:21`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:34`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:88`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:47`

### InitCheck

```cpp
status_t InitCheck() const;
status_t InitCheck();
```

Returns `B_NO_INIT` when `Socket()` is -1, and `B_OK` when a descriptor is
open. The second calls the first. A send or receive error does not change
this while the descriptor stays open. `Error()` is the status from the last
call that stored one.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:222`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:637`

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = true) const;
```

`into` `NULL` returns `B_ERROR`. Otherwise it archives the base and, when
`GetAddr` works, the local and peer IPv4 address and port under
`_BNetEndpoint_addr_addr`, `_BNetEndpoint_addr_port`, `_BNetEndpoint_peer_addr`,
and `_BNetEndpoint_peer_port`. It then stores the timeout and the socket type
as `_BNetEndpoint_proto`. The descriptor and the protocol number are not
stored. `deep` is passed to `BArchivable::Archive` and not used again. A local
address that is not IPv4 is skipped. The status from that skip is replaced by
the peer and timeout writes.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:163`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* archive);
```

Returns `NULL` when `archive` is `NULL` or it is not a `BNetEndpoint` archive.
Otherwise it constructs from the archive and returns that object only when
`InitCheck()` is `B_OK`. A failed object is deleted. The caller owns the
returned pointer and must delete it. The socket is a new unbound one, as the
archive constructor describes.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:201`

### SetProtocol

```cpp
status_t SetProtocol(int protocol);
```

Closes the current socket and stores `protocol` in the socket type, not in
the IP protocol. The source marks that with `sic`. It then opens
`socket(fFamily, protocol, fProtocol)` and returns that status. `SOCK_STREAM`
and `SOCK_DGRAM` are the values this parameter is used as.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:250`

### SetOption

```cpp
int SetOption(int32 option, int32 level, const void* data, unsigned int dataSize);
```

Calls `setsockopt` with `level` and `option`. Opens a socket first when none
is open. Returns `B_OK` on success. Returns `fStatus` when the socket cannot
be opened, and `B_ERROR` when `setsockopt` fails. `Error()` then holds the
negated errno. The descriptor stays open after a failed `setsockopt`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:259`

### SetNonBlocking

```cpp
int SetNonBlocking(bool on = true);
```

Turns `O_NONBLOCK` on or off with `fcntl`. The default is on. Returns `B_OK`,
or `fStatus` when the socket cannot be opened, or `B_ERROR` when `fcntl`
fails. `Error()` then holds the negated errno.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:275`

### SetReuseAddr

```cpp
int SetReuseAddr(bool on = true);
```

Sets `SO_REUSEADDR` on `SOL_SOCKET`. The default turns it on. Returns what
`SetOption()` returns.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:301`

### LocalAddr

```cpp
const BNetAddress& LocalAddr() const;
const BNetAddress& LocalAddr();
```

Returns the address stored by a successful `Bind()`, or by `Accept()` on the
new endpoint. `Connect()` does not refresh it. The second calls the first.
The reference is this object's storage. Do not use it after the endpoint is
destroyed.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:236`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:643`

### RemoteAddr

```cpp
const BNetAddress& RemoteAddr() const;
const BNetAddress& RemoteAddr();
```

Returns the peer stored by a successful `Connect()`, or by `Accept()` on the
new endpoint. `ReceiveFrom()` updates the address it is given and does not
store it here. The second calls the first. The reference is this object's
storage.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:243`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:649`

### Socket

```cpp
int Socket() const;
```

Returns the descriptor, or -1 when none is open. The endpoint owns it.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:229`

### Close

```cpp
virtual void Close();
```

`close()`s the descriptor when it is open, then sets it to -1 and `Error()`
to `B_NO_INIT`. The errno from `close()` is ignored. The stored addresses are
left as they were. The destructor calls this when a descriptor is open.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:336`

### Bind

```cpp
virtual status_t Bind(const BNetAddress& addr);
virtual status_t Bind(int port = 0);
```

Binds an IPv4 socket. The `port` overload binds `INADDR_ANY` on that port,
and port 0 lets the kernel pick one. Opens a socket first when none is open.

`GetAddr` must return `B_OK`, or that status is returned and the socket stays
open. `bind` failure stores the negated errno, closes the socket, and returns
`B_ERROR`. On success `getsockname` refreshes `LocalAddr()`, including a port
the kernel chose. A failed `getsockname` also closes and returns `B_ERROR`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:347`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:376`

### Connect

```cpp
virtual status_t Connect(const BNetAddress& addr);
virtual status_t Connect(const char* addr, int port);
```

Connects an IPv4 socket. The string overload builds a `BNetAddress` from the
host and port, which resolves the name, then calls the other overload. Opens
a socket first when none is open.

An address that is not IPv4 returns `B_ERROR` and leaves the socket open.
`connect` failure closes the socket, stores the negated errno, and returns
`B_ERROR`. On success `getpeername` refreshes `RemoteAddr()`. `LocalAddr()`
is not updated. A failed `getpeername` closes and returns `B_ERROR`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:384`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:411`

### Listen

```cpp
virtual status_t Listen(int backlog = 5);
```

Calls `listen`. Opens a socket first when none is open. Failure closes the
socket, stores the negated errno, and returns `B_ERROR`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:419`

### Accept

```cpp
virtual BNetEndpoint* Accept(int32 timeout = -1);
```

Waits until the listening socket is readable, then `accept()`s. A negative
timeout, including the default -1, waits with no limit. A timeout of 0 or
more is multiplied by 1000 and passed to `IsDataPending()`, which counts
microseconds, so the unit is milliseconds. When that wait reports no data,
this returns `NULL`. A select error also returns `NULL`, and `Error()` is
the negated errno. A timeout does not change `Error()`.

`accept` failure closes this listening socket, stores the negated errno, and
returns `NULL`. The caller then has no listener. On success the returned
endpoint owns the new descriptor and copies this endpoint's family, type,
protocol, and timeout. Its local and peer addresses come from `getsockname`
and `accept`. The caller deletes it. A failed `getsockname` closes only the
new descriptor and returns `NULL`. If `new` fails, that descriptor is closed,
`Error()` is `B_NO_MEMORY`, and the listener stays open.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:434`

### Error

```cpp
int Error() const;
```

Returns the stored status as an `int`. That is `B_OK`, `B_NO_INIT`,
`B_NO_MEMORY`, or a negated errno from the last call that set it. It is not
cleared by a later call that succeeds, except `Close()` sets `B_NO_INIT` and
a new `socket()` sets `B_OK`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:319`

### ErrorStr

```cpp
char* ErrorStr() const;
```

Returns `strerror(Error())`. `Error()` is a Be status, zero or negative.
`strerror` takes a positive errno, so this is not the text of `B_NO_INIT` or
of a negated errno. The pointer is not yours to free. A later `strerror` can
overwrite it.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:325`

### Send

```cpp
virtual int32 Send(const void* buffer, size_t size, int flags = 0);
virtual int32 Send(BNetBuffer& buffer, int flags = 0);
```

Sends on a connected socket. The buffer overload sends `buffer.Data()` for
`buffer.Size()` bytes, which is the data still in the buffer, not
`BytesRemaining()`. A buffer that failed to initialize has a `NULL` data
pointer and a size of 0.

Does not look at the timeout. It blocks in `send` when the socket is
blocking. Opens a socket first when none is open, and then the return is
`fStatus`. A failed `send` stores the negated errno and returns -1. A
successful `send` returns the byte count, which can be short of `size`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:573`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:587`

### SendTo

```cpp
virtual int32 SendTo(const void* buffer, size_t size, const BNetAddress& to, int flags = 0);
virtual int32 SendTo(BNetBuffer& buffer, const BNetAddress& to, int flags = 0);
```

Sends a datagram to an IPv4 address. The buffer overload uses `Data()` and
`Size()`, as `Send()` does. An address that is not IPv4 returns `B_ERROR`
and does not set `Error()`. A failed `sendto` stores the negated errno and
returns -1. Success returns the byte count. The timeout is not used. Opens
a socket first when none is open.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:594`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:614`

### SetTimeout

```cpp
void SetTimeout(bigtime_t usec);
```

Stores the receive timeout in microseconds. A negative value stores
`B_INFINITE_TIMEOUT` instead. `Send()` and `SendTo()` do not read it.
`Receive()` and `ReceiveFrom()` do.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:312`

### Receive

```cpp
virtual int32 Receive(void* buffer, size_t size, int flags = 0);
virtual int32 Receive(BNetBuffer& buffer, size_t size, int flags = 0);
```

Receives into `buffer`. When the stored timeout is zero or positive, it
waits in `IsDataPending()` for that many microseconds and returns 0 if
nothing is readable. The default timeout is `B_INFINITE_TIMEOUT`, which that
wait treats as no limit. A negative timeout skips the wait and calls `recv`,
which blocks when the socket is blocking. `SetTimeout()` never stores a
negative value. An archive can.

A failed `recv` stores the negated errno and returns -1. A peer close and a
timeout both return 0, and a timeout does not change `Error()`. Success
returns the byte count.

The `BNetBuffer` overload receives into a temporary buffer of `size` bytes
and, when the count is greater than 0, appends those bytes to `buffer`.
`AppendData()`'s status is ignored. If the temporary buffer cannot be
allocated, its `Data()` is `NULL` and `recv` is still called.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:509`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:526`

### ReceiveFrom

```cpp
virtual int32 ReceiveFrom(void* buffer, size_t size, BNetAddress& from, int flags = 0);
virtual int32 ReceiveFrom(BNetBuffer& buffer, size_t size, BNetAddress& from, int flags = 0);
```

The datagram form of `Receive()`. On a successful `recvfrom`, `from` is set
to the IPv4 sender. On failure `from` is left unchanged. The same timeout
rules apply. The buffer overload appends the bytes that arrived and ignores
`AppendData()`'s status.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:537`, `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:561`

### IsDataPending

```cpp
virtual bool IsDataPending(bigtime_t timeout = 0);
```

`select()`s the socket for reading. The default timeout is 0, a poll.
`timeout` is microseconds. A value greater than `INT32_MAX` seconds, which
includes `B_INFINITE_TIMEOUT`, is passed to `select` as no limit. `EINTR`
retries. A select error stores the negated errno and returns false. The
socket is not checked: a closed endpoint still passes `fSocket` to `select`.

Source: `src/kanso/kits/network/libnetapi/NetEndpoint.cpp:475`
