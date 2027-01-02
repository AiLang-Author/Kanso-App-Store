# BSocketMessenger

- Header: `<SocketMessenger.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Sends and receives `BMessage` objects on a connected TCP socket. A reader
thread pulls messages off the socket. A message that carries
`socket_messenger:reply_id` is a reply and is kept for `SendMessage` of a
reply. Anything else is queued for `ReceiveMessage()`.

Each message on the wire is an `ssize_t` byte count in host order, then
that many bytes of `Flatten()`. The object `dup`s a socket it is given. It
does not close the caller's socket.

When `InitCheck()` is `B_NO_MEMORY`, the private data was not allocated.
`SendMessage` that waits for a reply, and `ReceiveMessage()`, use that
pointer with no check.

## Methods

### Constructor

```cpp
BSocketMessenger();
BSocketMessenger(const BNetworkAddress& address, bigtime_t timeout = B_INFINITE_TIMEOUT);
BSocketMessenger(const BSocket& socket);
```

The empty constructor only allocates the private data and a semaphore.
`InitCheck()` is `B_NO_INIT` until `SetTo()`. A failed allocation is
`B_NO_MEMORY`. A failed `create_sem` leaves `InitCheck()` as that error and
no private data.

The address constructor then calls `SetTo(address, timeout)`.

The socket constructor `dup`s `socket`. `InitCheck()` is then set from
`socket.InitCheck()`, the object you passed, not from the dup. A failed dup
is ignored when the original socket's `InitCheck()` is `B_OK`, and the
reader is still started. When the original socket is not `B_OK`, no reader
is started. Otherwise a thread named `"Message Reader"` is spawned and
resumed. A failed spawn sets `InitCheck()` to that thread id and calls
`exit_thread` on it.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:78`, `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:88`, `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:100`

### Unset

```cpp
void Unset();
```

Disconnects the socket, waits for the reader to exit, drops queued messages
and replies, wakes every waiter, and sets `InitCheck()` to `B_NO_INIT`.
`wait_for_thread` resumes a reader that was spawned and not yet resumed, so
a failed `SetTo()` still runs that thread after the disconnect. It does
nothing when the private data was never allocated. The destructor calls
this and then deletes the private data.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:137`

### SetTo

```cpp
status_t SetTo(const BNetworkAddress& address, bigtime_t timeout = B_INFINITE_TIMEOUT);
status_t SetTo(const BSocketMessenger& target, bigtime_t timeout = B_INFINITE_TIMEOUT);
```

`Unset()`s first. Returns `B_NO_MEMORY` when there is no private data.
Spawns the reader, then `fSocket.Connect(address, timeout)`. A failed
connect calls `Unset()` and returns that error. Success resumes the reader
and stores that status in `InitCheck()`.

The second form connects to `target.Address()`, which is that messenger's
peer. It does not share the target's descriptor. `timeout` is the connect
timeout.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:154`, `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:176`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the stored status: `B_NO_INIT` before a connection, `B_NO_MEMORY`
when the private data could not be allocated, the socket or thread error
from the constructor or `SetTo()`, or `B_OK` when the reader was resumed.

Source: `src/kanso/libs/include/kanso/net/SocketMessenger.h:30`

### Address

```cpp
const BNetworkAddress& Address() const;
```

Returns `fSocket.Peer()`. That is the address the socket connected to, or
an empty address when it is not connected. The reference is the socket's
storage and is invalidated by `Unset()`, `SetTo()`, or destruction.

Source: `src/kanso/libs/include/kanso/net/SocketMessenger.h:32`

### SendMessage

```cpp
virtual status_t SendMessage(const BMessage& message);
virtual status_t SendMessage(const BMessage& message, BMessage& _reply, bigtime_t timeout = B_INFINITE_TIMEOUT);
virtual status_t SendMessage(const BMessage& message, BMessenger& replyTarget, bigtime_t timeout = B_INFINITE_TIMEOUT);
```

The first form writes the message and does not wait. The write is the
flattened size, then the flattened bytes, through `WriteExactly`. A failed
allocation of that buffer is `B_NO_MEMORY`. A failed flatten is returned.
The socket's write error is returned otherwise.

The reply form copies `message`, adds `socket_messenger:sender_reply_id`
with a new id, sends that copy, and waits until a message with
`socket_messenger:reply_id` of the same id is stored, or until `timeout`.
The match is removed from the reply map and copied into `_reply`. The other
end produces that field by calling `SendReply()`. A plain `SendMessage` on
the other end is queued as an unsolicited message and does not finish this
wait. A disconnect while waiting is `B_CANCELED`.

`timeout` is a relative microsecond timeout on the waiter semaphore.
`B_INFINITE_TIMEOUT` waits without a limit. On `B_INTERRUPTED`, a finite
timeout is reduced by `system_time()`. That is `CLOCK_MONOTONIC` in
microseconds, not the time already spent waiting. The next timeout is
negative. A relative timeout of 0 or less is a poll, so that wait returns
without blocking.

The `BMessenger` form does the reply wait, then `replyTarget.SendMessage`
of that reply. The timeout does not cover the messenger send. The reply is
already taken off the map before that send.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:183`, `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:190`, `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:205`

### SendReply

```cpp
virtual status_t SendReply(const BMessage& message, const BMessage& reply);
```

Reads `socket_messenger:sender_reply_id` from `message`. A missing field
returns `B_NOT_ALLOWED` and sends nothing. Otherwise it copies `reply`, adds
`socket_messenger:reply_id` with that id, and sends the copy with
`SendMessage`. That is what the other side's reply wait matches.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:218`

### ReceiveMessage

```cpp
virtual status_t ReceiveMessage(BMessage& _message, bigtime_t timeout = B_INFINITE_TIMEOUT);
```

Copies the next unsolicited message into `_message` and deletes the queued
copy. Replies are not returned here. When the queue is empty it waits, with
the same timeout rules as `SendMessage` of a reply. A disconnect is
`B_CANCELED`. On timeout, `_message` is left as it was.

Source: `src/kanso/kits/network/libnetapi/SocketMessenger.cpp:231`
