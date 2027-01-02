# BNetworkRoster

- Header: `<NetworkRoster.h>`
- Kit: network
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the method Haiku's documentation of `BNetworkRoster`
leaves out.

## Methods

### SetInterfaceSettings

```cpp
status_t SetInterfaceSettings(const BMessage& interface);
```

Copies `interface`, sets `what` to `kMsgSetInterfaceSettings`, and sends
that message to the net server. A failed send is returned. On `B_OK` it
`FindInt32("status")` into the result. A missing `"status"` field leaves
the result at `B_OK`.

Source: `src/kanso/kits/network/libnetapi/NetworkRoster.cpp:215`
