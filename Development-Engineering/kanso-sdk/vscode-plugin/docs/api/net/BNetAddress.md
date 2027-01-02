# BNetAddress

- Header: `<NetAddress.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

An IPv4 address and port. The address is stored in network byte order. A port
you pass as a number is host order and is stored with `htons`. `GetAddr` of a
`sockaddr_in` leaves the port and address in network order. `GetAddr` of a
plain port number converts it back to host order. This is not
`BNetworkAddress`. It has no IPv6.

## Methods

### Constructor

```cpp
BNetAddress(BMessage* archive);
BNetAddress(const char* hostname = NULL, unsigned short port = 0);
BNetAddress(const struct sockaddr_in& addr);
BNetAddress(in_addr addr, int port = 0);
BNetAddress(uint32 addr, int port = 0);
BNetAddress(const BNetAddress& other);
BNetAddress(const char* hostname, const char* protocol, const char* service);
```

Each constructor except the archive and the copy calls the matching `SetTo()`
and keeps that status. The copy copies the status, family, port, and address.

`archive` is not checked for `NULL`. A missing `bnaddr_family`, `bnaddr_port`,
or `bnaddr_addr` returns before `fInit` is written, so `InitCheck()` reads an
uninitialized status. A complete archive sets `B_OK`. It does not require the
class name field.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:33`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:41`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:49`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:57`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:65`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:74`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:80`

### Archive

```cpp
virtual status_t Archive(BMessage* into, bool deep = true) const;
```

Returns `B_NO_INIT` when this address is not initialized. Otherwise adds
`bnaddr_family`, `bnaddr_port` (still network order), and `bnaddr_addr`. It
does not call `BArchivable::Archive`, so the `"class"` field is not added.
`deep` is ignored. `into` is not checked for `NULL`. A failed `Add*` returns
`B_ERROR`.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:273`

### Instantiate

```cpp
static BArchivable* Instantiate(BMessage* archive);
```

Returns `NULL` when `archive` has no `"class"` string `BNetAddress`, or when
the archive constructor does not leave `InitCheck()` at `B_OK`. The caller
owns a non-NULL return and must delete it. A message produced only by
`Archive()` has no class field, so this returns `NULL` for it.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:303`

### InitCheck

```cpp
status_t InitCheck() const;
status_t InitCheck();
```

Returns `B_OK` when the stored status is `B_OK`, and `B_ERROR` otherwise. A
failed `SetTo()` that left `B_NO_INIT` is reported as `B_ERROR`, not
`B_NO_INIT`. The second calls the first.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:245`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:251`

### SetTo

```cpp
status_t SetTo(const char* hostname, const char* protocol, const char* service);
status_t SetTo(const char* hostname = NULL, unsigned short port = 0);
status_t SetTo(const struct sockaddr_in& addr);
status_t SetTo(in_addr addr, int port = 0);
status_t SetTo(uint32 addr = INADDR_ANY, int port = 0);
```

The hostname and port form returns `B_ERROR` when `hostname` is `NULL`. It
does not mean `INADDR_ANY`, and the previous address is left as it was.
`inet_addr` is tried first. The strings `"0.0.0.0"` and `"255.255.255.255"`
are not kept from that call: both compare equal to the values this method
treats as failure (`INADDR_ANY` and `(in_addr_t)-1`), so it calls
`gethostbyname`. Any other dotted address is stored. A name that does not
resolve returns `B_ERROR` and leaves the previous address. The first address
from `gethostbyname` is the one stored. That call is not locked.

The protocol and service form calls `getservbyname(service, protocol)`.
`NULL` from that is `B_ERROR`. On success it calls the hostname form with
`s_port`. `s_port` is already network order, and that form runs `htons` on
it, so the stored port is swapped again on a little-endian host.

The `sockaddr_in` form copies the port and address as they are and sets the
family from `sin_family`. It returns `B_OK`.

`in_addr` and `uint32` are stored as given, which is network order, with
family `AF_INET`. The port is host order, passed through `htons` after a
cast to `short`, so a value outside 0..65535 is truncated. Both return
`B_OK`. The default `uint32` address is `INADDR_ANY`.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:338`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:373`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:400`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:419`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:456`

### GetAddr

```cpp
status_t GetAddr(char* hostname = NULL, unsigned short* port = NULL) const;
status_t GetAddr(struct sockaddr_in& addr) const;
status_t GetAddr(in_addr& addr, unsigned short* port = NULL) const;
```

Returns `B_NO_INIT` when this address is not initialized.

The string form writes `*port` in host order when `port` is not `NULL`. When
`hostname` is not `NULL` it `strcpy`s `inet_ntoa` of the address into it.
There is no length check. The buffer has to hold a dotted IPv4 address and a
NUL. `inet_ntoa` uses a static buffer, so a later call can change the text
before `strcpy` finishes if another thread calls it. A `NULL` `inet_ntoa`
result writes nothing and still returns `B_OK`.

The `sockaddr_in` form sets `sin_port`, `sin_addr`, and `sin_family`. Other
fields of `addr` are left as they were. The port and address stay in network
order.

The `in_addr` form sets `s_addr` in network order and, when `port` is not
`NULL`, the port in host order.

Source: `src/kanso/kits/network/libnetapi/NetAddress.cpp:149`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:187`, `src/kanso/kits/network/libnetapi/NetAddress.cpp:223`
