# BPartitionParameterEditor

- Header: `<PartitionParameterEditor.h>`
- Kit: storage
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Base for a view that edits partition parameters. `BPartition::GetParameterEditor()`
does not allocate one: it returns `B_NOT_SUPPORTED` and a NULL pointer. The
methods here are the defaults a subclass inherits. `SetModificationMessage()`
takes ownership of the message and the destructor deletes it.

## Methods

### Constructor

```cpp
BPartitionParameterEditor();
```

Stores no modification message. The other methods keep the defaults below
until a subclass overrides the virtual ones.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2087`

### SetTo

```cpp
virtual void SetTo(BPartition* partition);
```

Does nothing. `partition` is ignored. A subclass would bind the editor to
that partition. The caller keeps ownership of `partition`.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2101`

### SetModificationMessage

```cpp
void SetModificationMessage(BMessage* message);
```

Deletes the message stored earlier and keeps `message`. The editor owns it
from this call, including when `message` is `NULL`. Do not delete it
yourself, and do not pass a message you still read. Destruction deletes it.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2107`

### ModificationMessage

```cpp
BMessage* ModificationMessage() const;
```

Returns the message from `SetModificationMessage()`, or `NULL` when none was
set. The editor still owns it. The pointer is invalid after another
`SetModificationMessage()` or after the editor is destroyed.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2115`

### View

```cpp
virtual BView* View();
```

Returns `NULL`. The base editor has no controls. A subclass would return a
view it owns.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2122`

### ValidateParameters

```cpp
virtual bool ValidateParameters() const;
```

Returns false. The base editor does not accept a parameter set.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2129`

### ParameterChanged

```cpp
virtual status_t ParameterChanged(const char* name, const BVariant& variant);
```

Returns `B_NOT_SUPPORTED`. `name` and `variant` are ignored. Nothing is
updated.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2136`

### GetParameters

```cpp
virtual status_t GetParameters(BString& parameters);
```

Returns `B_NOT_SUPPORTED`. `parameters` is not written.

Source: `src/kanso/kits/storage/linux/DiskDevice.cpp:2143`
