# BNetworkInterfaceAddressSettings

- Header: `<NetworkSettings.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One stored address for an interface settings entry, in namespace
`BNetworkKit`. It is not a kernel address. `BNetworkInterface::AddAddress()`
does not take this type. The fields are a family, an auto-configure flag,
and local, mask, peer, broadcast, and gateway addresses.

Family names it understands as strings are `AF_INET`, `inet`, `ipv4`,
`AF_INET6`, `inet6`, and `ipv6`. Anything else is `AF_UNSPEC`. Address
strings are parsed with `B_NO_ADDRESS_RESOLUTION`, so a host name is not
looked up.

## Methods

### Constructor

```cpp
BNetworkInterfaceAddressSettings();
BNetworkInterfaceAddressSettings(const BMessage& data);
BNetworkInterfaceAddressSettings(const BNetworkInterfaceAddressSettings& other);
```

The empty constructor sets the family to `AF_UNSPEC` and auto-configure to
true. The addresses are empty.

The message constructor reads `"family"` as an int32, or as one of those
strings. An unknown family string is printed to stderr and the constructor
returns before it sets auto-configure or the addresses. Auto-configure is
then uninitialized. A missing family is `AF_UNSPEC`. `"auto_config"`
defaults to false when the early return does not run.

When auto-configure is false, a missing `"address"` with a known family sets
the local address to the wildcard and then skips `"mask"`. A present
address is parsed, and `"mask"` is parsed only when that succeeds. `"peer"`,
`"broadcast"`, and `"gateway"` are parsed whenever auto-configure is false.
When auto-configure is true, none of those strings are read.

The copy constructor copies every field.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:940`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:948`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:978`

### Family

```cpp
int Family() const;
```

Returns the stored family. After the empty constructor that is `AF_UNSPEC`.
After a message with an unknown family string it is also `AF_UNSPEC`, and
the other fields were not filled.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:997`

### SetFamily

```cpp
void SetFamily(int family);
```

Stores `family`. It does not rewrite the addresses.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1004`

### IsAutoConfigure

```cpp
bool IsAutoConfigure() const;
```

Returns the stored flag. The empty constructor sets it true. A message
defaults it to false. An unknown family string leaves it uninitialized.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1012`

### SetAutoConfigure

```cpp
void SetAutoConfigure(bool configure);
```

Stores the flag. It does not clear the addresses. `GetMessage()` omits the
address strings when the flag is true.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1018`

### Address

```cpp
const BNetworkAddress& Address() const;
BNetworkAddress& Address();
```

Returns the local address. The non-const reference can be changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1025`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1032`

### Mask

```cpp
const BNetworkAddress& Mask() const;
BNetworkAddress& Mask();
```

Returns the mask. The non-const reference can be changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1039`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1046`

### Peer

```cpp
const BNetworkAddress& Peer() const;
BNetworkAddress& Peer();
```

Returns the peer. This is a separate field from the broadcast. The
non-const reference can be changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1054`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1061`

### Broadcast

```cpp
const BNetworkAddress& Broadcast() const;
BNetworkAddress& Broadcast();
```

Returns the broadcast. It is not the peer. The non-const reference can be
changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1068`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1075`

### Gateway

```cpp
const BNetworkAddress& Gateway() const;
BNetworkAddress& Gateway();
```

Returns the gateway. The non-const reference can be changed in place.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1082`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1089`

### GetMessage

```cpp
status_t GetMessage(BMessage& data) const;
```

Writes into `data` without clearing it first. A family other than
`AF_UNSPEC` is stored as an int32 `"family"`. When auto-configure is true,
it then sets `"auto_config"` and returns, and the address strings are not
written.

Otherwise a local address that is not empty is `"address"` from
`ToString()` (numeric form, and `:<port>` when the port is not 0). A
non-empty mask is `"mask"` only when the local address was written. Peer,
broadcast, and gateway are written the same way when not empty. An empty
`BNetworkAddress`, including an IPv4 wildcard with port 0, is skipped.
Returns the first error from those `Set*` calls, or `B_OK`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1096`
