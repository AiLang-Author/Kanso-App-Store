# WonderBrush 2.1.2

WonderBrush is a vector/bitmap graphics application for the Haiku operating system.
See http://yellowbites.com/wonderbrush.html for more details.
To learn more about Haiku, visit https://haiku-os.org.

This is the last known version of the code for WonderBrush as it is included in Haiku.
It was restored from a backup and cleaned up.

A new buildsystem (based on the Jamfile engine) allows to compile WonderBrush from these sources.

If someone wants to port to a new architecture, I am looking forward to pull requests.
Consider contributing to https://github.com/stippi/WonderBrush-v3 for new features and other improvements, as this version 2 is now in maintenance mode.

- Upstream: https://github.com/stippi/WonderBrush-v2, version 2.1.2
- Licence: MIT, file `LICENSE`
- Store category: Graphics-Design; Deskbar section: Graphics
- Status: works with gaps

## Building

The development versions these librareis are needed:
- `libexpat`
- `liblayout`
- `libfreetype`

Install the dependencies via:

```shell
pkgman install freetype_devel liblayout_devel expat_devel
```

Of course you also need `gcc` and `jam`, but these come included with Haiku.

Build via:

```shell
TARGET_PLATFORM=haiku64 jam -j<number of your CPU cores>
```

or

```shell
TARGET_PLATFORM=haiku jam -j<number of your CPU cores>
```

depending on your Haiku system.

## Build

Built from this folder with the Kanso OS tree and the Kanso GCC 13. The program target is WonderBrush.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Start WonderBrush. A canvas window should open.

## What does not work

A test run has not been recorded. Upstream comments in the canvas and export panels mark unfinished work.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: AIExporter.cpp, Action.cpp, AutoShapeColorAction.h, BetterMScrollView.cpp, BetterMSplitter.cpp, Brush.cpp, BrushListView.cpp, Brush_experimental.cpp, CImg.h, CanvasListView.cpp, CanvasTabView.cpp, CanvasView.cpp, CanvasView.h, CloneStroke.cpp, ColumnTreeItem.h, ColumnTreeView.cpp, ColumnTreeView.h, Contrast.cpp, CropAction.cpp, DefaultColumnTreeItemHandle.cpp, DefaultColumnTreeModel.cpp, DragStates.cpp, EdgesFilter.cpp, ExportPanel.cpp, FTTextRenderer.cpp, FontManager.cpp, Halftone.cpp, IFS.cpp, IconButton.cpp, IconButton.h, ImageProcessingLibrary.cpp, LabelViewBox.cpp, LanguageManager.cpp, LayerBase.cpp, MainWindow.cpp, MotionBlur.cpp, PathManipulator.cpp, PopupSlider.h, ResizeAction.cpp, RotateAction.cpp, SVGExporter.cpp, SVGGradients.cpp, SVGParser.cpp, Separator.h, ShapeState.cpp, SimpleSelectState.cpp, SliderView.cpp, Stroke.cpp, Stroke.h, TextRenderer.h, TransformState.cpp, Warpsharp.cpp, agg_conv_adaptor_vcgen.h, alpha_mask_u8.h, bitmap_support.cpp, complex.h, load.cpp, minilzo.c, support.cpp.

## Notes

The `build/` directory is the Jam rule source WonderBrush ships, not compiler output. The German store cover `cover_de.psd` was removed because it is over the 5 MB limit and nothing in the build names it.
