# BNetworkDevice

- Header: `<NetworkDevice.h>`
- Kit: network
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BNetworkDevice`
leaves out. Each one builds a `BNetworkInterface` from `Name()` and
calls the same method there.

## Methods

### LinkSpeed

```cpp
int32 LinkSpeed() const;
```

Builds a `BNetworkInterface` from `Name()` and returns its `LinkSpeed()`.

Source: `src/kanso/kits/network/libnetapi/NetworkDevice.cpp:251`

### IsFullDuplex

```cpp
bool IsFullDuplex() const;
```

Builds a `BNetworkInterface` from `Name()` and returns its `IsFullDuplex()`.

Source: `src/kanso/kits/network/libnetapi/NetworkDevice.cpp:258`

### AutoNegotiation

```cpp
bool AutoNegotiation() const;
```

Builds a `BNetworkInterface` from `Name()` and returns its `AutoNegotiation()`.

Source: `src/kanso/kits/network/libnetapi/NetworkDevice.cpp:265`

### SetLinkSettings

```cpp
status_t SetLinkSettings(int32 speedMbit, bool fullDuplex, bool autoneg);
```

Builds a `BNetworkInterface` from `Name()` and returns its `SetLinkSettings()` for these three arguments.

Source: `src/kanso/kits/network/libnetapi/NetworkDevice.cpp:272`
