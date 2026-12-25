# Good App

It shows one window with one button.

- Upstream: native Kanso app
- Licence: MIT, file `LICENSE`
- Store category: Games; Deskbar section: Demos
- Status: works

## Build

```sh
cmake --build build --target kanso_bin_GoodApp
```

## Dependencies

`kanso_base >= 2026.4`.

## Test

Start Good App and press Save. The file appears.

## What does not work

Nothing known.

## Notes

`patches/0001-title.patch` changes the window title.
