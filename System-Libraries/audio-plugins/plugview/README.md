# plugview

The native window part of the VST3 ports that draw with Cairo.

- `platform/haikuplugview.*`: a VST3 editor view (`HaikuBView`) that shows a Cairo picture in a BView and passes on mouse, wheel and keys. NAMp Rations uses it directly.
- `hooks/platform/pedalplugview.h`: the same with the simpler pointer hooks of Rations Pedals and Big Bubble Muff. Put `hooks/` on the include path only for those: `pointermods.h` there is NAMp's own file for projects that do not have it.

Written for Kanso. Each port's patch selects it in place of the X11 view.
