#!/usr/bin/python3
"""Run a command with the unpacked kanso-sdk laid over /usr.

Only that command sees it. A package's files are not in the real /usr on
Kanso, and Chromium's build names /usr/include and /usr/lib directly.
Usage: sdk-view.py SDKROOT COMMAND [ARG...]   (as root)
"""
import ctypes
import os
import sys

CLONE_NEWNS = 0x00020000
MS_RDONLY = 0x1
MS_REC = 0x4000
MS_PRIVATE = 0x40000

libc = ctypes.CDLL(None, use_errno=True)


def check(result, what):
    if result != 0:
        code = ctypes.get_errno()
        sys.exit(f"sdk-view: {what}: {os.strerror(code)}")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sdk = os.path.abspath(sys.argv[1])
    check(libc.unshare(CLONE_NEWNS), "unshare")
    check(libc.mount(b"none", b"/", None, MS_REC | MS_PRIVATE, None), "private /")
    layers = f"lowerdir={sdk}/usr:/usr".encode()
    check(libc.mount(b"overlay", b"/usr", b"overlay", MS_RDONLY, layers), "overlay /usr")
    os.execvp(sys.argv[2], sys.argv[2:])


main()
