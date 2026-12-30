# KansoTask

Native BeAPI system monitor and task manager for Kanso OS, inspired by Task Manager OG.

- Upstream: native Kanso app
- Licence: MIT, file `LICENSE`
- Store category: System-Utilities; Deskbar section: System
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/Kanso-App-Store
cmake -S /path/to/Kanso-Operating-System -B build \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/kanso-br/host/share/buildroot/toolchainfile.cmake \
  -DKANSO_BUILD_PORTS=ON -DKANSO_RC=/path/to/kanso-br/host/bin/kanso-rc
cmake --build build --target kanso_bin_KansoTask
```

## Dependencies

`kanso_base >= 2026.4`. Uses native BeAPI (`libbe.so`) and Linux `/proc` and `/sys`.

## Test

Start `KansoTask`. The window should open to the Summary dashboard with live CPU, Memory, Disks, Network, and Top Processes telemetry, and switch cleanly between Summary, Performance, Processes, System Info, Disk Space, and Services views.

## What does not work

- Only your own processes can be ended. System processes and those of other users are refused.
- Services lists what Kanso's service daemon (`kanso-svc`) is running now. Stopped services are not shown, and services cannot be started or stopped here.
- No application icon yet: the default one is shown.
- GPU/NPU utilization meters are not populated unless `/sys` DRM/accel counters are exposed by the kernel driver.
- Flight Recorder (historical time-step playback) is not implemented.

## Notes

Built natively with `BLayoutBuilder`, `BCardLayout`, `BColumnListView`, and a background collector thread so the `BWindow` looper never blocks. Supports Kanso `ui_color` System Default theme as well as Dark, Light, Green Phosphor, Amber Phosphor, Blue Phosphor, and Mono palettes.
