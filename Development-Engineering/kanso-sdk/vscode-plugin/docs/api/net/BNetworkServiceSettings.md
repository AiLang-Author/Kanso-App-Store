# BNetworkServiceSettings

- Header: `<NetworkSettings.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The stored settings of one network service, in namespace `BNetworkKit`:
a name, whether it is enabled and stand-alone, a default family, socket
type, protocol, and port, a list of launch arguments, and a list of
`BNetworkServiceAddressSettings`. `"user"` and `"group"` in a message are
ignored. This object does not start or stop a process, except that
`IsRunning()` asks `net_server`.

## Methods

### Constructor

```cpp
BNetworkServiceSettings();
BNetworkServiceSettings(const BMessage& message);
```

The empty constructor sets family to `AF_UNSPEC`, type, protocol, and port
to -1, enabled to true, and stand-alone to false. The name is empty. There
are no arguments and no addresses.

The message constructor reads `"name"`. A missing family string is treated
as `"inet"`. An unknown family string becomes `AF_INET`. `"protocol"` is
`getprotobyname`, and a missing or unknown name becomes `IPPROTO_TCP` (the
missing case also keeps the string `"tcp"` for the port lookup). `"port"`
is the int32 in the message, or `getservbyname(Name(), protocol)` in host
order, or -1 when that lookup fails. `"type"` is `SOCK_STREAM` for
`"stream"` and `SOCK_DGRAM` for any other string. A missing type is stream
for TCP and datagram otherwise. `"stand_alone"` defaults to false.
`"disabled"` is not read, so `IsEnabled()` does not see a disabled entry
in the file. Every `"launch"` string is an argument, in order.

Each `"address"` message becomes an address settings object, using this
family, type, protocol, and port as its defaults. When there is no address
and the port is -1, it prints the service name to stdout and leaves the
address list empty. When there is no address but the family and port are
set, it appends one wildcard address of that family, type, protocol, and
port.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1448`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1460`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns `B_OK` when the name is not empty, there is at least one argument,
and there is at least one address. Otherwise `B_BAD_VALUE`. A service with
no `"launch"` string fails this even when a port and an address are set.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1545`

### Name

```cpp
const char* Name() const;
```

Returns the stored name. It is an empty string when none was set. The
pointer stays valid until `SetName()` or destruction.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1555`

### SetName

```cpp
void SetName(const char* name);
```

Stores `name`. `NULL` stores an empty string. It does not look the port up
again.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1562`

### IsStandAlone

```cpp
bool IsStandAlone() const;
```

Returns the stored flag. The empty constructor and a missing
`"stand_alone"` field are false.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1569`

### SetStandAlone

```cpp
void SetStandAlone(bool alone);
```

Stores the flag. `GetMessage()` writes `"stand_alone"` only when it is
true.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1575`

### IsEnabled

```cpp
bool IsEnabled() const;
```

Returns true only when `InitCheck()` is `B_OK` and the enabled flag is
set. The flag defaults to true, but a service with no arguments or no
address still returns false. `SetEnabled(true)` does not by itself make
this return true.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1584`

### SetEnabled

```cpp
void SetEnabled(bool enable);
```

Stores the flag. `GetMessage()` writes `"disabled"` true when the flag is
false, and omits it when the flag is true. The message constructor does
not read `"disabled"` back.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1590`

### Family

```cpp
int Family() const;
```

Returns the default family. The empty constructor is `AF_UNSPEC`. A
message with no family string is `AF_INET`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1597`

### SetFamily

```cpp
void SetFamily(int family);
```

Stores `family`. It does not change addresses already in the list.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1604`

### Protocol

```cpp
int Protocol() const;
```

Returns the default protocol. The empty constructor is -1. A message with
no protocol is `IPPROTO_TCP`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1612`

### SetProtocol

```cpp
void SetProtocol(int protocol);
```

Stores `protocol`. It does not change the socket type or existing
addresses.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1618`

### Type

```cpp
int Type() const;
```

Returns the default socket type. The empty constructor is -1.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1626`

### SetType

```cpp
void SetType(int type);
```

Stores `type`. It does not change existing addresses.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1632`

### Port

```cpp
int Port() const;
```

Returns the default port. The empty constructor is -1. A message whose
name is not a known service and that has no `"port"` field is also -1.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1639`

### SetPort

```cpp
void SetPort(int port);
```

Stores `port`. It does not change the port on addresses already in the
list.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1645`

### CountArguments

```cpp
int32 CountArguments() const;
```

Returns how many launch arguments are stored.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1653`

### ArgumentAt

```cpp
const char* ArgumentAt(int32 index) const;
```

Returns the argument at `index`. `StringAt()` builds a `BString` that shares
the list's buffer, and the pointer is that buffer. It stays valid until
`RemoveArgument()` frees it or this object is destroyed. An index outside
the list makes `ItemAt()` return `NULL`, and `BString::String()` then
returns a pointer to an empty literal.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1660`

### AddArgument

```cpp
void AddArgument(const char* argument);
```

Appends `argument`. `InitCheck()` stays `B_BAD_VALUE` until the name is
set and there is also an address.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1667`

### RemoveArgument

```cpp
void RemoveArgument(int32 index);
```

Removes the argument at `index`. An index outside the list removes
nothing: `BStringList::Remove(int32)` checks the range and returns an
empty string.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1674`

### CountAddresses

```cpp
int32 CountAddresses() const;
```

Returns how many listen addresses are stored.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1681`

### AddressAt

```cpp
const BNetworkServiceAddressSettings& AddressAt(int32 index) const;
```

Returns the address at `index`. The index is not checked. It has to be in
`0 .. CountAddresses() - 1`. The reference points into this object's list
and is invalidated by `AddAddress()`, `RemoveAddress()`, or destruction.
There is no non-const overload.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1688`

### AddAddress

```cpp
void AddAddress(const BNetworkServiceAddressSettings& address);
```

Appends a copy of `address`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1694`

### RemoveAddress

```cpp
void RemoveAddress(int32 index);
```

Erases the address at `index`. The index is not checked.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1703`

### IsRunning

```cpp
bool IsRunning() const;
```

Sends `kMsgIsServiceRunning` to `net_server` with `"name"` set to this
service and waits for a reply. Returns false when the send fails. When the
send returns `B_OK`, returns the reply's `"running"` bool, which defaults
to false when the field is absent. The server answers that message with
`B_NOT_SUPPORTED` and does not add `"running"`, so a running server still
makes this return false. The reply's `"status"` field is not read. A
missing server is also false.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1713`

### GetMessage

```cpp
status_t GetMessage(BMessage& data) const;
```

Writes into `data` without clearing it first. `"name"` is the name.
`"disabled"` is set true only when the enabled flag is false.
`"stand_alone"` is set only when the flag is true. Family, type, protocol,
and port are written as int32 when they are not `AF_UNSPEC` or -1. The
settings file template expects family, type, and protocol to be strings, so
`BNetworkSettings::AddService()` of this message fails with `B_BAD_VALUE`
when those int32 fields are present. Each argument is `"launch"`.

An address that matches this family, type, protocol, and port and whose
address is a wildcard is skipped. Any other address is passed to
`BNetworkServiceAddressSettings::GetMessage()`, which returns
`B_NOT_SUPPORTED` and stops the loop. Returns that error, or `B_OK` when
every address was the skipped wildcard.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1728`
