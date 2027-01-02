# BNetworkInterfaceAddress

- Header: `<NetworkInterface.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

One IPv4 or IPv6 address on a device: the local address, the mask, and one
more address that is both the broadcast and the point-to-point destination.
`SetTo()` fills it from rtnetlink. The setters only change this object. They
do not change the kernel. Pass the object to `BNetworkInterface::AddAddress()`
or `SetAddress()` to do that.

`Broadcast()` and `Destination()` are the same stored address. The last of
`SetBroadcast()` and `SetDestination()` wins, and both getters return it.

## Methods

### Constructor

```cpp
BNetworkInterfaceAddress();
```

The index is -1, the flags are 0, and the addresses are empty. An object you
build this way is not yet an address on a device. `SetAddress()` on the
interface then only adds, because the index is still -1.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:204`

### SetTo

```cpp
status_t SetTo(const BNetworkInterface& interface, int32 index);
```

Loads the IPv4 or IPv6 address at `index` on `interface`. The index is a
position in that family's list in rtnetlink dump order, not a kernel address
index. A negative index or one past the end is `B_BAD_VALUE`. An empty
interface name is `B_BAD_VALUE`. An unknown device is `B_NAME_NOT_FOUND`.

The local address comes from `IFA_LOCAL`, or from `IFA_ADDRESS` when
`IFA_LOCAL` is absent. The mask is built from the prefix length. The
broadcast/destination field is set from `IFA_BROADCAST`, or cleared when the
kernel sent none. A point-to-point peer left in `IFA_ADDRESS` is not copied
once `IFA_LOCAL` is present. The flags are Linux `IFA_F_*` (`IFA_FLAGS` when
the kernel sent it, otherwise `ifa_flags`). `Index()` becomes `index`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:218`

### SetAddress

```cpp
void SetAddress(const BNetworkAddress& address);
```

Copies `address` into the local address. The index, mask, broadcast, and
flags stay as they were.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:244`

### SetMask

```cpp
void SetMask(const BNetworkAddress& mask);
```

Copies `mask`. `BNetworkInterface::AddAddress()` uses `PrefixLength()` of an
IPv4 or IPv6 mask as the prefix it sends.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:250`

### SetBroadcast

```cpp
void SetBroadcast(const BNetworkAddress& broadcast);
```

Copies `broadcast` into the single broadcast/destination field.
`AddAddress()` sends it as `IFA_BROADCAST` when its family matches the local
address.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:256`

### SetDestination

```cpp
void SetDestination(const BNetworkAddress& destination);
```

Copies `destination` into the same field as `SetBroadcast()`. There is no
separate destination.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:264`

### Address

```cpp
BNetworkAddress& Address();
const BNetworkAddress& Address() const;
```

Returns the local address. The non-const reference can be changed in place.

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:69`, `src/kanso/libs/include/kanso/net/NetworkInterface.h:74`

### Mask

```cpp
BNetworkAddress& Mask();
const BNetworkAddress& Mask() const;
```

Returns the mask. The non-const reference can be changed in place.

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:70`, `src/kanso/libs/include/kanso/net/NetworkInterface.h:75`

### Broadcast

```cpp
BNetworkAddress& Broadcast();
const BNetworkAddress& Broadcast() const;
```

Returns the broadcast/destination field. The non-const reference can be
changed in place, and that change is visible through `Destination()`.

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:71`, `src/kanso/libs/include/kanso/net/NetworkInterface.h:76`

### Destination

```cpp
BNetworkAddress& Destination();
const BNetworkAddress& Destination() const;
```

Returns the same field as `Broadcast()`.

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:72`, `src/kanso/libs/include/kanso/net/NetworkInterface.h:77`

### SetFlags

```cpp
void SetFlags(uint32 flags);
```

Stores `flags` on this object. `BNetworkInterface::AddAddress()` does not send
them.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:272`

### Flags

```cpp
uint32 Flags() const;
```

Returns the flags stored by `SetTo()` or `SetFlags()`. After `SetTo()` they
are Linux `IFA_F_*`.

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:80`

### Index

```cpp
int32 Index() const;
```

Returns the list index from `SetTo()`, or -1 when this object was not loaded
from a device. `BNetworkInterface::SetAddress()` treats 0 or greater as "delete
whatever is now at this index, then add".

Source: `src/kanso/libs/include/kanso/net/NetworkInterface.h:82`
