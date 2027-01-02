# BLayoutContextListener

- Header: `<LayoutContext.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

The base for an object that wants `BLayoutContext::~BLayoutContext()` to call it. `LayoutContextLeft()` is pure virtual. The constructor and destructor do no work of their own. The context does not own the listener.

## Methods

### Constructor

```cpp
BLayoutContextListener();
```

Does nothing. The listener starts with no link to a context.

Source: `src/kanso/kits/interface/LayoutContext.cpp:10`

### Destructor

```cpp
virtual ~BLayoutContextListener();
```

Does nothing. It does not remove the listener from any context. Destroying a listener that is still in a context leaves that list holding the pointer.

Source: `src/kanso/kits/interface/LayoutContext.cpp:15`

### LayoutContextLeft

```cpp
virtual void LayoutContextLeft(BLayoutContext* context);
```

There is no base implementation. `BLayoutContext::~BLayoutContext()` calls this with itself for every listener still in the list. A subclass has to define it.

Source: `src/kanso/libs/include/kanso/interface/LayoutContext.h:18`
