# BNetworkServiceAddressSettings

- Header: `<NetworkSettings.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One listen address for a service settings entry, in namespace
`BNetworkKit`. It holds a family, a socket type, a protocol, and a
`BNetworkAddress` whose port is the listen port. `GetMessage()` does not
write any of that.

## Methods

### Constructor

```cpp
BNetworkServiceAddressSettings();
BNetworkServiceAddressSettings(const BMessage& data, int family = -1, int type = -1, int protocol = -1, int port = -1);
```

The empty constructor does not set the family, the protocol, or the type.
Those three `int`s are uninitialized. The address is empty.

The message constructor reads `"family"` as an int32, or as `AF_INET`,
`inet`, `ipv4`, `AF_INET6`, `inet6`, or `ipv6`. An unknown family string is
printed to stderr and the constructor returns with family `AF_UNSPEC` and
with protocol and type still uninitialized. A missing family uses the
`family` argument.

The address string is parsed with `B_NO_ADDRESS_RESOLUTION`. When that
fails, including a missing string, the address is set to the wildcard for
the family. `"protocol"` is `getprotobyname`, and an unknown name becomes
`IPPROTO_TCP`. A missing protocol uses the `protocol` argument. `"type"` is
`SOCK_STREAM` when the string compares equal to `"stream"` ignoring case,
and `SOCK_DGRAM` for every other string. A missing type follows the
protocol when that protocol is not the `protocol` argument (`IPPROTO_TCP`
is stream, anything else is datagram), and otherwise uses the `type`
argument. The port is `"port"`, or the `port` argument when that field is
missing, and it is stored on the address.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1321`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1326`

### Family

```cpp
int Family() const;
```

Returns the stored family. After the empty constructor it is uninitialized.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1371`

### SetFamily

```cpp
void SetFamily(int family);
```

Stores `family`. It does not change the address.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1377`

### Protocol

```cpp
int Protocol() const;
```

Returns the stored protocol. After the empty constructor it is
uninitialized.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1384`

### SetProtocol

```cpp
void SetProtocol(int protocol);
```

Stores `protocol`. It does not change the socket type.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1390`

### Type

```cpp
int Type() const;
```

Returns the stored socket type. After the empty constructor it is
uninitialized.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1398`

### SetType

```cpp
void SetType(int type);
```

Stores the socket type and leaves the protocol unchanged.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1404`

### Address

```cpp
const BNetworkAddress& Address() const;
BNetworkAddress& Address();
```

Returns the listen address, including the port set by the message
constructor. The non-const reference can be changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1412`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1419`

### GetMessage

```cpp
status_t GetMessage(BMessage& data) const;
```

Does not write `data`. Always returns `B_NOT_SUPPORTED`.
`BNetworkServiceSettings::GetMessage()` calls this for each address it
tries to store, so that call fails the same way.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1427`
