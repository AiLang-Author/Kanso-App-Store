# Audio plug-in kits

The VST3 and LV2 kits that Kanso's plug-ins are built with. DRUMku, NAMku, namp, rations-pedals, big-bubble-muff, byod, chow-tape, chowcentaur, dexed, dragonfly-reverb, neural-amp-modeler, noise-suppression, surge-xt, zl-equalizer, Kasen and rktuner name them in their `SOURCES` files.

- Upstream: https://github.com/rations/VST3-renku, https://github.com/rations/LV2-renku, at the commits in each `SOURCES`
- Licence: the text is in each folder's `LICENSE`
- Store category: System-Libraries
- Status: works

## Build

Nothing is built here. `App-Store-Scripts-Tools-Packager/fetch-sources.sh System-Libraries/audio-plugins/vst3-renku` fetches a kit and applies its patches. The plug-ins' own builds do this.

## Dependencies

None.

## Test

Build one of the plug-ins and load it in MediaWerks.

## What does not work

Nothing known.

## Notes

There is no package: the plug-ins link the kits in.

`plugview` is the native window that NAMp, Rations Pedals and Big Bubble Muff share.
