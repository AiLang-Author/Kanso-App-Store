# BSecureSocket

- Header: `<SecureSocket.h>`
- Kit: network
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

This page adds the methods Haiku's documentation of `BSecureSocket`
leaves out. Accept wraps the new fd in SSL. Read and write retry while
OpenSSL says the error is retryable.

## Methods

### Accept

```cpp
virtual status_t Accept(BAbstractSocket*& _socket);
```

Calls `AcceptNext` into a local fd and peer. A non-`B_OK` result is
returned and `_socket` is not written. It allocates
`new(std::nothrow) BSecureSocket`. A `NULL` socket or `InitCheck()`
other than `B_OK` closes the fd and returns `B_NO_MEMORY`, whatever
`InitCheck` returned. Otherwise `_SetTo(fd, fLocal, peer)` and
`_SetupAccept()`. `_SetupAccept` runs `_SetupCommon` and `SSL_accept`.
`SSL_accept` of `0` or less disconnects the new socket and returns
`fPrivate->ErrorCode`. A setup error is returned with `_socket`
unchanged. The local deleter then deletes the new socket, and
`~BAbstractSocket` calls `Disconnect()`, which closes `fSocket` when it
is still open. On success `_socket` is the new socket and the deleter
releases it.

Source: `src/kanso/kits/network/libnetapi/SecureSocket.cpp:397`

### WaitForReadable

```cpp
virtual status_t WaitForReadable(bigtime_t timeout = …) const;
```

Returns `fInitStatus` when that is not `B_OK`. Returns `B_ERROR` when
the socket is not connected. When `SSL_pending(fPrivate->fSSL)` is
greater than 0, returns `B_OK` without waiting. Otherwise returns
`BSocket::WaitForReadable(timeout)`.

Source: `src/kanso/kits/network/libnetapi/SecureSocket.cpp:451`

### Read

```cpp
virtual ssize_t Read(void* buffer, size_t size);
```

Returns `B_ERROR` when the socket is not connected. It calls
`SSL_read(fPrivate->fSSL, buffer, size)`. A positive count is returned.
A count of 0 is not returned as success. When `errno` is not `EINTR`,
`SSL_ERROR_WANT_READ` and `SSL_ERROR_WANT_WRITE` return
`B_WOULD_BLOCK`. Otherwise it retries while
`BIO_should_retry` on the read BIO is non-zero. The loop then returns
`fPrivate->ErrorCode(bytesRead)`.

Source: `src/kanso/kits/network/libnetapi/SecureSocket.cpp:487`

### Write

```cpp
virtual ssize_t Write(const void* buffer, size_t size);
```

Returns `B_ERROR` when the socket is not connected. It calls
`SSL_write(fPrivate->fSSL, buffer, size)`. A count greater than or
equal to 0 is returned, so a 0-byte write is success. When `errno` is
not `EINTR`, `SSL_ERROR_WANT_READ` and `SSL_ERROR_WANT_WRITE` return
`B_WOULD_BLOCK`. Otherwise it retries while `BIO_should_retry` on the
write BIO is non-zero, then returns `fPrivate->ErrorCode(bytesWritten)`.

Source: `src/kanso/kits/network/libnetapi/SecureSocket.cpp:519`
