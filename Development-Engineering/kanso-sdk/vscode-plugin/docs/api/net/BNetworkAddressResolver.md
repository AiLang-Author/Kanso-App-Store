# BNetworkAddressResolver

- Header: `<NetworkAddressResolver.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Turns a host name, a numeric address, or a service name into one or more
`BNetworkAddress` values through `getaddrinfo`. The object is reference
counted. `Resolve()` keeps a process-wide cache of successful results and
returns a `BReference` that shares that object. A resolver you construct
yourself is not cached. Do not `Unset()` a resolver that the cache still
holds. The returned reference from `Resolve()` is const, so that call is
not available on it.

`B_NO_ADDRESS_RESOLUTION` sets `AI_NUMERICHOST`, so the host must already be
numeric. Without that flag, `AI_ADDRCONFIG` is set unless
`B_UNCONFIGURED_ADDRESS_FAMILIES` is set.

## Methods

### Constructor

```cpp
BNetworkAddressResolver();
BNetworkAddressResolver(const char* address, uint16 port = 0, uint32 flags = 0);
BNetworkAddressResolver(const char* address, const char* service, uint32 flags = 0);
BNetworkAddressResolver(int family, const char* address, uint16 port = 0, uint32 flags = 0);
BNetworkAddressResolver(int family, const char* address, const char* service, uint32 flags = 0);
```

The empty constructor leaves `InitCheck()` at `B_NO_INIT` and has no
results. The others call the matching `SetTo()` and keep that status. The
caller owns the object. It is not entered in the cache.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:42`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:51`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:61`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:72`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:83`

### InitCheck

```cpp
status_t InitCheck() const;
```

Returns the status from the last `SetTo()` or `Unset()`. A new empty object
is `B_NO_INIT`. A finished lookup is `B_OK`. See `SetTo()` for the error
codes.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:101`

### Unset

```cpp
void Unset();
```

Frees the `addrinfo` list, if there is one, and sets `InitCheck()` to
`B_NO_INIT`. The destructor calls this.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:108`

### SetTo

```cpp
status_t SetTo(const char* address, uint16 port = 0, uint32 flags = 0);
status_t SetTo(const char* address, const char* service, uint32 flags = 0);
status_t SetTo(int family, const char* address, uint16 port = 0, uint32 flags = 0);
status_t SetTo(int family, const char* address, const char* service, uint32 flags = 0);
```

Drops any previous result, then calls `getaddrinfo`. The overloads without
a family use `AF_UNSPEC`. A `port` of 0 is passed as a NULL service, unless
the host string itself has a port. A non-zero port is the decimal service
string.

A host that contains a port is split on the last colon when there is only
one colon, or when the character before that colon is `]`. So `[::1]:80`
uses port `80`, and an unbracketed IPv6 address is left intact. When that
split works, the `service` argument is ignored. A `NULL` host with no port
becomes service `"0"` and `AI_PASSIVE`.

`B_NO_ADDRESS_RESOLUTION` asks for a numeric host. Otherwise
`AI_ADDRCONFIG` is set when `B_UNCONFIGURED_ADDRESS_FAMILIES` is clear.

`B_OK` means at least one result. `EAI_NONAME`, `EAI_SERVICE`, `EAI_FAMILY`,
and the other address and flag errors from `getaddrinfo` become
`B_BAD_VALUE`. `EAI_SYSTEM` becomes the negated errno. `EAI_MEMORY` and
`EAI_OVERFLOW` become `B_NO_MEMORY`. `EAI_AGAIN` becomes `B_TIMED_OUT`.
Anything else becomes `B_ERROR`.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:119`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:126`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:134`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:145`

### GetNextAddress

```cpp
status_t GetNextAddress(uint32* cookie, BNetworkAddress& address) const;
status_t GetNextAddress(int family, uint32* cookie, BNetworkAddress& address) const;
```

Walks the `getaddrinfo` list. `*cookie` starts at 0 and is the index of the
next result to consider. Returns `InitCheck()` when that is not `B_OK`.
`cookie` is not checked for `NULL`.

The first form returns the result at `*cookie` and then increments it.
The family form skips from that index to the next result of `family`,
returns it, and increments `*cookie` by one, not by the number of results
it skipped. The next call can return that same address again. Past the end
is `B_BAD_VALUE`, and `address` is left unchanged.

On a hit, `address.SetTo` is called with the sockaddr and its length. That
status is not returned. This method returns `B_OK` after the increment.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:220`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:247`

### Resolve

```cpp
static BReference<const BNetworkAddressResolver> Resolve(const char* address, const char* service, uint32 flags = 0);
static BReference<const BNetworkAddressResolver> Resolve(const char* address, uint16 port = 0, uint32 flags = 0);
static BReference<const BNetworkAddressResolver> Resolve(int family, const char* address, const char* service, uint32 flags = 0);
static BReference<const BNetworkAddressResolver> Resolve(int family, const char* address, uint16 port = 0, uint32 flags = 0);
```

Returns a shared resolver for this family, host, service, and flags. The
overloads without a family use `AF_UNSPEC`. A port of 0 is a NULL service.
A cache hit moves that entry to the newest end of the list and returns it.
There is no age limit. The comment about one minute is not what the code
does.

A miss unlocks the cache, constructs a resolver, and, when `InitCheck()` is
`B_OK`, inserts it. The lock is not held across `getaddrinfo`, so two
threads can insert the same key. When the list already has more than 255
entries, index 0 is deleted first. A failed lookup is still returned, and
it is not cached. A failed allocation returns an empty reference. The
reference owns one count. When the last reference drops, the resolver is
destroyed.

Source: `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:276`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:284`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:291`, `src/kanso/kits/network/libnetapi/NetworkAddressResolver.cpp:302`
