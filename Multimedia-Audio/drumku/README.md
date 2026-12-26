# DRUMku

A drum sampler: a VST3 plug-in and a desktop app.

- Upstream: https://github.com/rations/DRUMku, version 0.5.0, at the commit in `SOURCES`
- Licence: see the file, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/drumku
export KANSO_APP_STORE_DIR=$PWD
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target drumku_host
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/drumku/pack-kpac.sh
```

`SOURCES` names the exact upstream commits and the Kanso patches put on them.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK is linked in.

## Test

Open MediaWerks or Kasen and add the plug-in to a track. Its window should open and it should change the sound.

## What does not work

It has only been built with the PC's own compiler, not yet with the Kanso GCC 13.

## Notes

The SDK is shared by several apps and is in `shared/`.
