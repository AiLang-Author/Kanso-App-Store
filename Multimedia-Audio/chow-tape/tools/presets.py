#!/usr/bin/env python3
"""Turn upstream's presets into a C++ table.

usage: presets.py upstream/Plugin/Source/Presets src/Settings.h out/Presets.cpp

The files are from many versions. As upstream does, what a file does not have gets
the value a setting starts with, and what is out of its range the nearest end.
"""
import os
import re
import sys
import xml.etree.ElementTree as ElementTree

folder, header, out = sys.argv[1:]

# Not a matter of taste but of the computer and the song.
KEPT = {"os_factor", "os_mode", "os_render_factor", "os_render_mode",
        "os_render_like_realtime", "mix_group"}


def plain(name):
    return re.sub("[^a-z0-9]", "", name.lower())


settings = []
ROW = r'^\t\{ "(\w+)", "[^"]*", "[^"]*",\s*(-?[\d.]+, .*?) \}'
for line in re.findall(ROW, open(header).read(), re.MULTILINE):
    least, most, _, normal = (float(part) for part in line[1].split(",")[:4])
    settings.append((line[0], least, most, normal))
assert len(settings) == 52, len(settings)

files = {}
for place, _, names in os.walk(os.path.join(folder, "PresetConfigs")):
    for name in names:
        if name.endswith(".chowpreset"):
            assert plain(name) not in files
            files[plain(name)] = os.path.join(place, name)

with open(os.path.join(folder, "PresetManager.cpp")) as source:
    order = re.findall(r"BinaryData::(\w+_chowpreset),", source.read())
assert len(order) == len(set(order)) and order[0].startswith("Default")

with open(out, "w") as table:
    table.write("// Made by tools/presets.py from the presets of CHOW Tape.\n"
                '#include "Presets.h"\n\nconst Preset kPresets[] = {\n')
    count = 0
    for name in order:
        root = ElementTree.parse(files[plain(name)]).getroot()
        values = {param.get("id"): float(param.get("value"))
                  for param in root.iter("PARAM") if param.get("value")}
        assert values["speed"] and "mode" in values
        maker = root.get("vendor")
        if maker is None:
            continue    # upstream does not take it either
        count += 1
        table.write('\t{ "%s", "%s", "%s", {' % (
            root.get("name"), maker, root.get("category") or ""))
        for key, least, most, normal in settings:
            value = normal if key in KEPT else values.get(key, normal)
            table.write(" %.7g," % min(most, max(least, value)))
        table.write(" } },\n")
    table.write("};\n\nconst int kPresetCount = %d;\n" % count)
