# BNetworkInterface

- Header: `<NetworkInterface.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Names one kernel network device and reads or changes it. The object stores
the name only. Each call asks rtnetlink again, so the result can change
between calls, and a call blocks. The netlink socket's receive timeout is 2
seconds; a timeout comes back as `B_WOULD_BLOCK` where the method returns a
`status_t`. There is no lock: `SetTo()` writes the name while other methods
read it.

`Name()` points at that internal array. It is valid until the next `SetTo()`,
`Unset()`, or destruction. Do not free it.

A kernel `EPERM` is `B_NOT_ALLOWED`, and that value is the same as `B_ERROR`.

## Methods

### Constructor

```cpp
BNetworkInterface();
BNetworkInterface(const char* name);
BNetworkInterface(uint32 index);
```

The empty constructor has no name, so `Exists()` is false. The `name`
constructor is `SetTo(name)` and does not check that the device exists. The
`index` constructor clears the name first, then `SetTo(index)`, and drops the
status: an index the kernel does not have leaves an empty name.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:281`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:287`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:293`

### Unset

```cpp
void Unset();
```

Clears the stored name. It does not remove the device or its addresses.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:305`

### SetTo

```cpp
void SetTo(const char* name);
status_t SetTo(uint32 index);
```

`SetTo(name)` copies `name` into `IF_NAMESIZE` bytes, so a longer name is cut.
`NULL` clears the name. It does not ask the kernel whether the device exists.

`SetTo(index)` copies the kernel name of that index. Returns `B_NAME_NOT_FOUND`
when the index is not there, or a netlink error. On failure the previous name
stays.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:313`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:324`

### Exists

```cpp
bool Exists() const;
```

Returns true when rtnetlink has a device with this name. An empty name is
false. A netlink failure is false too.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:335`

### Name

```cpp
const char* Name() const;
```

Returns the stored name. It is an empty string when the object was unset or
constructed with a missing index. It is not a kernel lookup.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:343`

### Index

```cpp
uint32 Index() const;
```

Returns the kernel interface index, or 0 when the name is empty, missing, or
the netlink dump fails.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:350`

### Flags

```cpp
uint32 Flags() const;
```

Returns Linux `ifi_flags` from rtnetlink, including bit 16 (`IFF_LOWER_UP`).
Returns 0 when the device cannot be read. This is not the 16-bit `ifr_flags`
from `ioctl`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:360`

### MTU

```cpp
uint32 MTU() const;
```

Returns the kernel MTU, or 0 when the device cannot be read.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:370`

### LinkSpeed

```cpp
int32 LinkSpeed() const;
```

Returns the ethtool speed in megabits per second. Returns -1 when ethtool
fails, the speed is unknown, or it does not fit in an `int32`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:380`

### IsFullDuplex

```cpp
bool IsFullDuplex() const;
```

Returns true when ethtool reports full duplex. An ethtool failure is false,
the same as half duplex.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:390`

### AutoNegotiation

```cpp
bool AutoNegotiation() const;
```

Returns true when ethtool reports autonegotiation enabled. An ethtool failure
is false, the same as autonegotiation off.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:400`

### Metric

```cpp
uint32 Metric() const;
```

Always returns 0. Linux has no per-interface metric here. A route priority is
not this value.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:410`

### Type

```cpp
uint32 Type() const;
```

Returns `ifi_type`, an `ARPHRD_*` hardware type, or 0 when the device cannot
be read.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:418`

### GetStats

```cpp
status_t GetStats(ifreq_stats& stats);
```

Fills `stats` from `IFLA_STATS64`, or from `IFLA_STATS` widened field by
field. `stats` is set to zero first. Returns `B_NAME_NOT_FOUND` for an unknown
name, `B_BAD_VALUE` for an empty name, and `B_NOT_SUPPORTED` when the reply
has neither statistics attribute.

Packet counters and `collisions` saturate at `0xffffffff`. Byte counters stay
64-bit. `send.multicast_packets` is always `kIfreqStatsUnavailable`
(`0xffffffff`): Linux does not count transmitted multicast. That constant is
the same number as a saturated counter.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:428`

### HasLink

```cpp
bool HasLink() const;
```

Returns true when bit 16 of `Flags()` is set (`IFF_LOWER_UP`). The header's
`IFF_LINK` is that bit. A missing device has flags 0, so this is false.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:456`

### SetFlags

```cpp
status_t SetFlags(uint32 flags);
```

Replaces the changeable flag bits with the bits set in `flags`. The mask is
`IFF_UP | IFF_DEBUG | IFF_NOARP | IFF_PROMISC | IFF_ALLMULTI | IFF_MULTICAST`.
A changeable bit you leave clear is cleared. Other bits in `flags` are
ignored, and bits outside that mask are left as they are. Pass `Flags()` with
the bits you want changed. `IFF_LOWER_UP` cannot be set here.

Returns `B_BAD_VALUE` for an empty name, `B_NAME_NOT_FOUND` when the device is
gone, or the kernel's negated errno.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:463`

### SetMTU

```cpp
status_t SetMTU(uint32 mtu);
```

Sets the device MTU through rtnetlink. Returns `B_BAD_VALUE` for an empty
name, `B_NAME_NOT_FOUND` when the device is gone, or the kernel's negated
errno.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:475`

### SetLinkSettings

```cpp
status_t SetLinkSettings(int32 speedMbit, bool fullDuplex, bool autoneg);
```

Writes ethtool link settings. A negative `speedMbit` leaves the speed that
was read; duplex and autonegotiation are always written. An empty name is
`B_BAD_VALUE`. The ioctl errno comes back negated: `ENODEV` is
`B_DEVICE_NOT_FOUND`, and `EOPNOTSUPP` is `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:486`

### SetMetric

```cpp
status_t SetMetric(uint32 metric);
```

Ignores `metric` and returns `B_NOT_SUPPORTED`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:494`

### CountAddresses

```cpp
int32 CountAddresses() const;
```

Returns how many IPv4 and IPv6 addresses the device has. Other families are
not counted. An error, including a missing device, returns 0.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:503`

### GetAddressAt

```cpp
status_t GetAddressAt(int32 index, BNetworkInterfaceAddress& address);
```

Fills `address` from the IPv4 or IPv6 address at `index` in rtnetlink dump
order. That index is a position in this list, not a kernel address index, and
it moves when addresses are added or removed. A negative index or one past
the end is `B_BAD_VALUE`. An empty name is `B_BAD_VALUE`. An unknown device
is `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:514`

### FindAddress

```cpp
int32 FindAddress(const BNetworkAddress& address);
```

Returns the list index of an IPv4 or IPv6 address with the same family and
host bits. The port is ignored. Returns -1 when it is not there or the device
cannot be read.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:520`

### FindFirstAddress

```cpp
int32 FindFirstAddress(int family);
```

Returns the list index of the first address whose family is `family`, or -1
when there is none or the device cannot be read.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:534`

### AddAddress

```cpp
status_t AddAddress(const BNetworkInterfaceAddress& address);
status_t AddAddress(const BNetworkAddress& address);
```

Adds an address on this device. The `BNetworkAddress` overload builds an
interface address that holds only that local address, then calls the other
overload.

The family is the local address, else the mask, else the destination, else
`AF_INET`. The local address has to be IPv4 or IPv6 of that family, or the
result is `B_BAD_VALUE`. The prefix is `PrefixLength()` of an IPv4 or IPv6
mask; with no such mask it is 32 for IPv4 and 128 for IPv6. A broadcast whose
family matches is sent as `IFA_BROADCAST`. `Flags()` on the interface address
is not sent. The request uses scope `RT_SCOPE_UNIVERSE` and
`NLM_F_CREATE|NLM_F_EXCL`, so an address that is already there is
`B_FILE_EXISTS`.

An empty name is `B_BAD_VALUE`. An unknown device is `B_NAME_NOT_FOUND`. Other
kernel refusals are a negated errno.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:549`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:573`

### SetAddress

```cpp
status_t SetAddress(const BNetworkInterfaceAddress& address);
```

When `address.Index()` is 0 or greater, reads the address currently at that
index and deletes it, then adds `address`. The delete's status is ignored. An
index from `GetAddressAt()` is a position, so a list that changed deletes
whichever address is now at that position. An address you built yourself has
index -1, and then this only adds.

Returns what `AddAddress()` returns.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:582`

### RemoveAddress

```cpp
status_t RemoveAddress(const BNetworkInterfaceAddress& address);
status_t RemoveAddress(const BNetworkAddress& address);
```

The interface-address overload deletes `address.Address()`. The other deletes
the IPv4 or IPv6 address with the same family and host bits, using the prefix
the kernel has, not a mask you pass. The port is ignored. Returns
`B_ENTRY_NOT_FOUND` when no address matches. An empty name is `B_BAD_VALUE`.
An unknown device is `B_NAME_NOT_FOUND`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:594`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:601`

### RemoveAddressAt

```cpp
status_t RemoveAddressAt(int32 index);
```

Reads the address at `index` and deletes it. Returns the error from
`GetAddressAt()` when the index is not valid.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:619`

### GetHardwareAddress

```cpp
status_t GetHardwareAddress(BNetworkAddress& address);
```

Stores the hardware address as `AF_PACKET` (`sockaddr_ll`), then sets the
interface index and the `ARPHRD_*` type. Bytes past the first 8 are dropped,
because that is the size of `sll_addr`. A device with no hardware address
still becomes an `AF_PACKET` address of length 0. Returns `B_OK` after that,
or the error from reading the device.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:630`

### AddRoute

```cpp
status_t AddRoute(const BNetworkRoute& route);
```

Adds a route whose output interface is this device. The family is the route's
destination, else its mask, gateway, or source. `AF_UNSPEC` is `B_BAD_VALUE`.
Only `AF_INET` and `AF_INET6` are sent.

A prefix of 0 is a default route: no destination attribute. Otherwise the
prefix is the mask's `PrefixLength()` when the mask is set, or 32 or 128 when
the destination is a single host. The destination attribute is omitted when
its family does not match. The gateway and preferred source are sent when
their families match. A gateway sets the scope to universe; without one the
scope is link. The type is unicast, the protocol is static, and the table is
main. `Flags()` on the route is not sent (`rtm_flags` stays 0). A non-zero
MTU is sent as `RTAX_MTU`. The request uses `NLM_F_CREATE|NLM_F_EXCL`.

A default route on a device whose name starts with `bnep` is sent with
priority 750. No other route gets a priority attribute.

Returns `B_BAD_VALUE` for an empty name or a bad family, `B_NAME_NOT_FOUND`
when the device is gone, `B_FILE_EXISTS` when that route is already there, or
another negated errno.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:644`

### AddDefaultRoute

```cpp
status_t AddDefaultRoute(const BNetworkAddress& gateway);
```

Adds a prefix-0 route with this gateway. The family is the gateway's. Returns
`B_UNSUPPORTED` when the gateway sockaddr has no known length, including an
empty address, and otherwise what `AddRoute()` returns.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:654`

### RemoveRoute

```cpp
status_t RemoveRoute(const BNetworkRoute& route);
status_t RemoveRoute(int family, const BNetworkRoute& route);
```

Deletes a route. The one-argument overload uses the route's own family and
returns `B_BAD_VALUE` for `AF_UNSPEC`. The two-argument overload uses
`family` for the netlink message even when the route's family differs.
`family` must be `AF_INET` or `AF_INET6`. The prefix, destination, gateway,
source, and MTU are chosen the same way as `AddRoute()`. Nothing is sent with
`NLM_F_EXCL`, and the `bnep` priority is not set on a delete.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:667`, `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:676`

### RemoveDefaultRoute

```cpp
status_t RemoveDefaultRoute(int family);
```

Loads the first default route of `family` on this device and deletes that
one. Returns the error from `GetDefaultRoute()` when there is none, including
`B_ENTRY_NOT_FOUND`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:684`

### GetRoutes

```cpp
status_t GetRoutes(int family, BObjectList<BNetworkRoute, true>& routes) const;
```

Appends this device's routes of `family` to `routes`. The list owns the new
objects. It does not clear the list first. `family` must be `AF_INET` or
`AF_INET6` (`B_BAD_VALUE` otherwise). Each route gets a destination, a mask
from the prefix length, a gateway and preferred source when the kernel sent
them, Linux `rtm_flags`, and an MTU when the kernel sent one. The kernel
priority is not copied.

An empty stored name does not filter by device: every route of `family` is
appended. An unknown non-empty name is `B_NAME_NOT_FOUND`. On
`B_NO_MEMORY` or `B_UNSUPPORTED` part way through, routes already appended
stay in the list.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:695`

### GetDefaultRoute

```cpp
status_t GetDefaultRoute(int family, BNetworkRoute& route) const;
```

Sets `route` to the first route of `family` on this device whose prefix
length is 0. Returns `B_ENTRY_NOT_FOUND` when there is none. On error `route`
is left as it was. An empty stored name searches every interface, as
`GetRoutes()` does.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:703`

### GetDefaultGateway

```cpp
status_t GetDefaultGateway(int family, BNetworkAddress& gateway) const;
```

Copies the gateway sockaddr of `GetDefaultRoute()` into `gateway`'s address
bytes. Returns `B_ENTRY_NOT_FOUND` when that route has no gateway, and
`B_UNSUPPORTED` when the sockaddr length is not known.

The copy does not set `BNetworkAddress::Length()`. A `gateway` that was empty
still has length 0 after `B_OK`, so `IsEmpty()` stays true and `Length()`
stays 0. `Family()` reads the family byte and does see the new family.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:710`

### AutoConfigure

```cpp
status_t AutoConfigure(int family);
```

Asks `net_server` to configure this device. It sends `kMsgConfigureInterface`
with `"device"` set to `Name()` and one `"address"` message whose `"family"`
is `family` and whose `"auto_config"` is true. It blocks for the reply.

The server brings an existing device up (`IFF_UP` only). A device that does
not exist is `B_NAME_NOT_FOUND`. An empty name is `B_BAD_VALUE`. For `AF_INET` it
starts the DHCP client when `HasLink()` is true, and stops DHCP for this
device when it is not. For `AF_INET6` it writes `1` to
`/proc/sys/net/ipv6/conf/<device>/accept_ra` and ignores a failure to open
that file. The reply is sent after that request is accepted, not after a
lease arrives. No address is added in this call.

The returned status is the reply's `"status"` when the send worked and that
field is present. A missing `net_server` is `B_NAME_NOT_FOUND` from the
service socket. On that socket the reply wait is 5 seconds (`B_TIMED_OUT`).
When `be_roster` is set and the messenger is valid, the wait has no timeout.
`EPERM` from the service is `B_NOT_ALLOWED`.

Source: `src/kanso/kits/network/libnetapi/NetworkInterface.cpp:717`
