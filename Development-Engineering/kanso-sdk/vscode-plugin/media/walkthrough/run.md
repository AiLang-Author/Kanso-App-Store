# On the test machine

The files of the package are copied into the running system over SSH, as `scripts/kanso-dev.sh` does. Use a machine that is for testing.

It does not go through the installer. An unsigned package cannot be installed, so test the installation itself after signing.

Breakpoints work with GDB 14 or newer here and `gdbserver` on the machine.
