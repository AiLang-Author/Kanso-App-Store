# BNetworkSettings

- Header: `<NetworkSettings.h>`
- Kit: net
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Reads and writes the network settings files. The class lives in namespace
`BNetworkKit`. It does not apply a change to a live device and it does not
send the message to `net_server`. A caller that wants the running system to
pick the file up has to tell `net_server` itself.

The directory is `$KANSO_SETTINGS_DIRECTORY/network` when that variable is
set and not empty. Otherwise it is `find_directory(B_SYSTEM_SETTINGS_DIRECTORY)`
plus `network`, which is `/etc/kanso/network`. Looking up the path creates
the directory, mode `0755`, including on a read. The files are driver-settings
text:

- `interfaces`, one `interface` message per device
- `wireless_networks`, one `network` message per network
- `services`, one `service` message per service

A missing file leaves that list as it was. The constructor ignores the load
status, so a missing `services` file still keeps interfaces that did load.
The status `_Load()` returns is the last file it tried.

There is no lock around the stored messages.

## Methods

### Constructor

```cpp
BNetworkSettings();
```

Loads all three files. A missing file is not an error the caller can see.
Creating the object creates the settings directory when it can.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:308`

### GetNextInterface

```cpp
status_t GetNextInterface(uint32& cookie, BMessage& interface);
```

Copies the `interface` message at index `cookie` and then increments
`cookie`. Start at 0. On failure `cookie` is left alone and `interface` is
replaced with an empty message. The status is the one from
`BMessage::FindMessage()`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:320`

### GetInterface

```cpp
status_t GetInterface(const char* name, BMessage& interface) const;
```

Copies the first `interface` whose `"device"` string equals `name`. Returns
`B_ENTRY_NOT_FOUND` when none matches, and then `interface` is empty. `name`
is passed to `strcmp` and is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:332`

### AddInterface

```cpp
status_t AddInterface(const BMessage& interface);
```

Requires a `"device"` string, or returns `B_BAD_VALUE`. Removes the first
stored interface with that device name, appends `interface`, and writes the
whole `interfaces` file. The remove's status is ignored, so a new name is
fine. The new entry is last. Returns the error from writing the file.
`B_ENTRY_NOT_FOUND` from a missing directory path, or a negated errno from
`mkdir`, can come back from the path lookup.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:340`

### RemoveInterface

```cpp
status_t RemoveInterface(const char* name);
```

Removes the first interface whose `"device"` is `name` and writes
`interfaces`. Returns `B_ENTRY_NOT_FOUND` when there is no such device, and
does not write the file in that case. `name` is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:357`

### Interface

```cpp
BNetworkInterfaceSettings Interface(const char* name);
const BNetworkInterfaceSettings Interface(const char* name) const;
```

Returns `BNetworkInterfaceSettings` built from `GetInterface()`. A missing
name still returns an object: the message is empty, so the name is empty,
the flags, MTU, and metric are 0, and there are no addresses. The error is
not returned. Both overloads do the same work. The result is a copy.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:365`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:374`

### CountNetworks

```cpp
int32 CountNetworks() const;
```

Returns how many `network` messages are stored, or 0 when the field is
absent.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:383`

### GetNextNetwork

```cpp
status_t GetNextNetwork(uint32& cookie, BMessage& network) const;
```

Same cookie rules as `GetNextInterface()`, over the wireless networks.
On failure `network` is replaced with an empty message.

After a load, a network message has had its file fields rewritten. `"mac"`
is removed and not turned into an address. `"authentication"` becomes
`authentication_mode` (`B_NETWORK_AUTHENTICATION_NONE`, `_WEP`, `_WPA`, or
`_WPA2`). `"cipher"` and `"group_cipher"` strings become one uint32 bit
field of `B_NETWORK_CIPHER_*`. `"flags"` is set to
`B_NETWORK_IS_PERSISTENT`. `"key"` is removed and dropped. `"password"` is
left as a string.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:394`

### GetNetwork

```cpp
status_t GetNetwork(const char* name, BMessage& network) const;
```

Copies the first network whose `"name"` equals `name`. Returns
`B_ENTRY_NOT_FOUND` when none matches, and then `network` is empty. `name`
is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:406`

### AddNetwork

```cpp
status_t AddNetwork(const BMessage& network);
```

Requires a `"name"` string, or returns `B_BAD_VALUE`. Replaces the first
network with that name, appends `network`, and writes
`wireless_networks`. Before the write, an `AF_PACKET` flat `"address"` with
a non-zero byte becomes a `"mac"` string. `authentication_mode` becomes an
`"authentication"` string. Cipher bit fields become cipher name strings.
`"key"`, `"noise_level"`, `"signal_strength"`, `"flags"`, and `"key_mode"`
are removed and not written. A key that was in the message is dropped.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:414`

### RemoveNetwork

```cpp
status_t RemoveNetwork(const char* name);
```

Removes the first network with that `"name"` and writes the file. Returns
`B_ENTRY_NOT_FOUND` and does not write when the name is absent. `name` is
not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:431`

### Services

```cpp
const BMessage& Services() const;
```

Returns the stored services message. It stays valid until the next load,
add, or remove of services, or until this object is destroyed. Do not use
it after that.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:438`

### GetNextService

```cpp
status_t GetNextService(uint32& cookie, BMessage& service);
```

Same cookie rules as `GetNextInterface()`, over services. On failure
`service` is replaced with an empty message.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:446`

### GetService

```cpp
status_t GetService(const char* name, BMessage& service) const;
```

Copies the first service whose `"name"` equals `name`. Returns
`B_ENTRY_NOT_FOUND` when none matches, and then `service` is empty. `name`
is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:458`

### AddService

```cpp
status_t AddService(const BMessage& service);
```

Requires a `"name"` string, or returns `B_BAD_VALUE`. Replaces the first
service with that name, appends `service`, and writes `services`. The file
template expects `"family"`, `"type"`, and `"protocol"` to be strings. A
message that stores those as int32, which `BNetworkServiceSettings::GetMessage()`
does, fails the write with `B_BAD_VALUE`. An address message is stored
through `BNetworkServiceAddressSettings::GetMessage()`, which always returns
`B_NOT_SUPPORTED`, so a service message that still has an `"address"` field
cannot be produced that way.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:466`

### RemoveService

```cpp
status_t RemoveService(const char* name);
```

Removes the first service with that `"name"` and writes the file. Returns
`B_ENTRY_NOT_FOUND` and does not write when the name is absent. `name` is
not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:483`

### Service

```cpp
BNetworkServiceSettings Service(const char* name);
const BNetworkServiceSettings Service(const char* name) const;
```

Returns `BNetworkServiceSettings` built from `GetService()`. A missing name
still returns an object built from an empty message. The error is not
returned. Both overloads do the same work.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:491`, `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:500`

### StartMonitoring

```cpp
status_t StartMonitoring(const BMessenger& target);
```

Watches the three settings files with `BPathMonitor` and `B_WATCH_STAT`,
and remembers `target` as the listener. The same target again returns
`B_OK` without watching, including after `StopMonitoring()` of that target,
because the listener is not cleared. A different target stops the previous
watch first.

If the second or third file fails to watch, the earlier watch stays and the
listener is already set. The result is that error. The messages arrive at
`target`. This object does not handle them until you pass them to
`Update()`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:509`

### StopMonitoring

```cpp
status_t StopMonitoring(const BMessenger& target);
```

Calls `BPathMonitor::StopWatching(target)` and returns that status. It does
not clear the stored listener, and it does not check that `target` is the
listener `StartMonitoring()` kept.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:529`

### Update

```cpp
status_t Update(BMessage* message);
```

Reloads one settings file from a path-monitor message and, when the load
works, sends the listener an empty message whose `what` is
`kMsgInterfaceSettingsUpdated` (`'SUif'`), `kMsgNetworkSettingsUpdated`
(`'SUnw'`), or `kMsgServiceSettingsUpdated` (`'SUsv'`). The send's status
is ignored.

Returns `B_BAD_VALUE` when `"opcode"` or `"path"` is missing. Returns
`B_NAME_NOT_FOUND` when `"path"` does not begin with the settings directory
string. A `"removed"` value that `FindBool()` reports as true returns
`B_OK` and does not reload, so deleting a file leaves the old messages in
memory. A `B_STAT_CHANGED` whose `"fields"` lack both modification time and
size returns `B_OK` without a reload. A failed load also returns `B_OK`,
and the previous messages stay.

`message` is not checked for `NULL`.

Source: `src/kanso/kits/network/libnetapi/NetworkSettings.cpp:538`
