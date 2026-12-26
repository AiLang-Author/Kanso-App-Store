# Assistant workspace

The Assistant's work window.

- Upstream: native Kanso app
- Licence: MIT, file `LICENSE`
- Store category: Productivity-Office
- Status: works

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build
cmake --build build
```

## Dependencies

`kanso_base >= 2026.4`.

## Test

Open it from the Assistant.

## What does not work

Nothing recorded.

## Notes

It is part of the system image.

The Assistant itself is in `../assistant`.
