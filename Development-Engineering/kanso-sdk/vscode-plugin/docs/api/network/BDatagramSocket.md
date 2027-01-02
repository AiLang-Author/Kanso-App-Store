# BDatagramSocket

- Header: `<DatagramSocket.h>`
- Kit: network
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BDatagramSocket`
leaves out.

## Methods

### Bind

```cpp
virtual status_t Bind(const BNetworkAddress& peer, bool reuseAddr = …);
```

Returns `BAbstractSocket::Bind(peer, reuseAddr, SOCK_DGRAM)`. The socket type is datagram.

Source: `src/kanso/kits/network/libnetapi/DatagramSocket.cpp:44`

### Connect

```cpp
virtual status_t Connect(const BNetworkAddress& peer, bigtime_t timeout = …);
```

Returns `BAbstractSocket::Connect(peer, SOCK_DGRAM, timeout)`. The socket type is datagram.

Source: `src/kanso/kits/network/libnetapi/DatagramSocket.cpp:58`

### Accept

```cpp
virtual status_t Accept(BAbstractSocket*& _socket);
```

Returns `B_NOT_SUPPORTED`. `_socket` is not written.

Source: `src/kanso/kits/network/libnetapi/DatagramSocket.cpp:51`
