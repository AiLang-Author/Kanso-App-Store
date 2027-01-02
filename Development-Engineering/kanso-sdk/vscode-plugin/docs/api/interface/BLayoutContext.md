# BLayoutContext

- Header: `<LayoutContext.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

A list of `BLayoutContextListener` objects. The destructor tells each listener that this context is going away. The list does not own the listeners, and removing one does not delete it.

## Methods

### Constructor

```cpp
BLayoutContext();
```

Does nothing. The listener list starts empty.

Source: `src/kanso/kits/interface/LayoutContext.cpp:31`

### Destructor

```cpp
~BLayoutContext();
```

Walks the listener list from index 0 and calls `LayoutContextLeft(this)` on each item. It does not remove the listeners. The walk uses `ItemAt` and then increments the index.

Unknown: which listeners run if a callback removes a listener from this list, because the index keeps increasing and the list is not copied first.

Source: `src/kanso/kits/interface/LayoutContext.cpp:36`

### AddListener

```cpp
void AddListener(BLayoutContextListener* listener);
```

Appends `listener` when it is not `NULL`. A `NULL` argument is ignored. It does not look for an existing entry, so the same pointer can be added more than once. The context does not own the listener.

Source: `src/kanso/kits/interface/LayoutContext.cpp:49`

### RemoveListener

```cpp
void RemoveListener(BLayoutContextListener* listener);
```

When `listener` is not `NULL`, asks the list to remove that pointer. A `NULL` argument is ignored. It does not delete the listener.

Source: `src/kanso/kits/interface/LayoutContext.cpp:57`
