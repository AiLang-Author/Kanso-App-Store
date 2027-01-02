# BNetworkInterfaceSettings

- Header: `<NetworkSettings.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The stored settings of one interface, in namespace `BNetworkKit`: a device
name, flags, MTU, metric, and a list of
`BNetworkInterfaceAddressSettings`. It does not read or change the kernel.
`BNetworkSettings::Interface()` returns one by copying the matching file
message. Fields the message constructor does not know, including
`"disabled"` and a nested `"network"`, are dropped.

## Methods

### Constructor

```cpp
BNetworkInterfaceSettings();
BNetworkInterfaceSettings(const BMessage& message);
```

The empty constructor sets flags, MTU, and metric to 0. The name is empty
and there are no addresses.

The message constructor takes `"device"` as the name (`NULL` becomes an
empty string), `"flags"`, `"mtu"`, and `"metric"` (each defaulting to 0),
and every `"address"` message, in order, as an address settings object.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1139`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1148`

### Name

```cpp
const char* Name() const;
```

Returns the stored device name. It is an empty string when none was set.
The pointer stays valid until `SetName()` or destruction.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1169`

### SetName

```cpp
void SetName(const char* name);
```

Stores `name`. `NULL` stores an empty string. It does not rename a file
entry by itself. `GetMessage()` writes this as `"device"`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1176`

### Flags

```cpp
int32 Flags() const;
```

Returns the stored flags, or 0 when none were set. These are not read from
the kernel.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1184`

### SetFlags

```cpp
void SetFlags(int32 flags);
```

Stores `flags`. `GetMessage()` omits the field when the value is 0.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1191`

### MTU

```cpp
int32 MTU() const;
```

Returns the stored MTU, or 0 when none was set.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1198`

### SetMTU

```cpp
void SetMTU(int32 mtu);
```

Stores `mtu`. `GetMessage()` omits the field when the value is 0.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1204`

### Metric

```cpp
int32 Metric() const;
```

Returns the stored metric, or 0 when none was set. `net_server` does not
apply this value: `BNetworkInterface::SetMetric()` returns
`B_NOT_SUPPORTED`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1212`

### SetMetric

```cpp
void SetMetric(int32 metric);
```

Stores `metric`. `GetMessage()` omits the field when the value is 0.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1218`

### CountAddresses

```cpp
int32 CountAddresses() const;
```

Returns how many address settings are stored. This is not a kernel count.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1225`

### AddressAt

```cpp
const BNetworkInterfaceAddressSettings& AddressAt(int32 index) const;
BNetworkInterfaceAddressSettings& AddressAt(int32 index);
```

Returns the address at `index`. The index is not checked. It has to be in
`0 .. CountAddresses() - 1`. The reference points into this object's list
and is invalidated by `AddAddress()`, `RemoveAddress()`, or destruction.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1233`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1240`

### FindFirstAddress

```cpp
int32 FindFirstAddress(int family) const;
```

Returns the index of the first address whose `Family()` is `family`, or -1
when there is none.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1246`

### AddAddress

```cpp
void AddAddress(const BNetworkInterfaceAddressSettings& address);
```

Appends a copy of `address`. It does not replace an address of the same
family.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1259`

### RemoveAddress

```cpp
void RemoveAddress(int32 index);
```

Erases the address at `index`. The index is not checked.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1266`

### IsAutoConfigure

```cpp
bool IsAutoConfigure(int family) const;
```

Returns `IsAutoConfigure()` of the first address with `family`, or of the
first `AF_UNSPEC` address when that family is missing. Returns false when
neither is stored. It does not ask the kernel. The comment above the
function talks about live configuration; the body does not look at it.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1281`

### GetMessage

```cpp
status_t GetMessage(BMessage& data) const;
```

Writes into `data` without clearing it first. `"device"` is the name.
`"flags"`, `"mtu"`, and `"metric"` are written only when not 0. Each
address is added with `BNetworkInterfaceAddressSettings::GetMessage()`.
There is no `"disabled"` field and no `"network"` field. Returns the first
error, or `B_OK`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:1296`
