# QEMU (incomplete, needs attention)

A generic and open source machine emulator and virtualizer.

- Upstream: https://www.qemu.org/, version 8.2.2
- Licence: GNU GPL v2, file `COPYING`
- Store category: System-Utilities once it is finished; no Deskbar entry yet
- Status: works with gaps

It builds and runs. It is not packed for the store yet: it needs the image with KVM, pixman, libslirp and libusb.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
App-Store-Scripts-Tools-Packager/kpac-port.sh Unfinished/qemu
```

The recipe names the source address and checksum; `kanso.build` has the build steps. It builds `qemu-system-x86_64` and the tools (`qemu-img` and others) with KVM, the Kanso window, user networking and ALSA sound. The build sysroot needs pixman and libslirp, which the Kanso OS image build adds.

`patches/qemu-8.2.2-kanso.patch` adds the Kanso display (`ui/kanso.cpp`): a native BWindow that shows the guest screen. Keys and mouse come from input_server like in every Kanso app, so QEMU does not open evdev. The HaikuPorts patches are gone: QEMU on Kanso is QEMU on Linux.

## Dependencies

`kanso_base` from the first image after R4.1: it ships pixman, libslirp and libusb, and its kernel has KVM.

## Test

On the R4.1 test VM, with pixman, libslirp and libusb copied next to it (2026-12-28):

- `qemu-system-x86_64 -display help` lists `kanso`; `-accel help` lists `tcg` and `kvm`.
- With no disk, SeaBIOS draws in the window and reports no bootable device.
- With `-accel tcg -m 1536 -cdrom Kanso-V1-Beta-R4.1.iso`, the Kanso boot screen draws in the window.
- The window scales the guest: a 1280x800 guest on a 1280x800 desktop opens smaller with the same shape, all of it visible. With `-accel kvm -accel tcg` and no KVM, QEMU says so and runs the guest in software.

KVM is not tested yet: the R4.1 kernel has no KVM.

## What does not work

- KVM needs the next image. Start guests with `-accel kvm -accel tcg`, so a machine without KVM still runs them in software.
- Full screen (Ctrl+Alt+F) is a borderless window as large as the screen, with the guest scaled into it. The screen mode does not change: Kanso has no BWindowScreen yet.
- Scaling keeps the window's shape, not the guest's: a window resized by hand stretches the picture.
- Sound uses ALSA (`-audiodev alsa`). The Kanso Media Kit's BSoundPlayer is not in libbe yet.
- No keyboard or mouse test by hand yet.
- No icon, no Deskbar entry, and no app to make and start machines.

## Notes

`additional-files` holds the HaikuPorts icon and resource file, kept for a later Deskbar entry.

Switched off in `kanso.build`, and why:

- `--disable-gtk`, `--disable-sdl`: the Kanso window is the display. Kanso uses no GTK, and SDL would open a second kind of window.
- `--disable-vnc`, `--disable-curses`: no remote or text-mode display yet. VNC would open a network port.
- `--disable-docs`: the manual needs Sphinx at build time. The manual is at https://www.qemu.org/docs/master/.
- `--disable-guest-agent`: the agent runs inside a guest, not on Kanso.
- `--disable-werror`: GCC 13 warnings in QEMU's own code do not stop the build.
- `--disable-install-blobs`: QEMU's install copies firmware for every machine type, including 64 MB ARM images. `kanso_install` copies only the PC firmware.

The recipe still carries the HaikuPorts build steps, `--disable-gtk` among them. kpac-port.sh reads only its name, source address and checksum.
