#!/usr/bin/env python3
"""Turn upstream's 231 networks for the STN mode into a C++ table.

usage: models.py STN_Models/ out/Networks.cpp
"""
import json
import sys

folder, out = sys.argv[1:]


def row(values, size):
    assert len(values) == size
    return "{ %s }" % ", ".join("%.9g" % value for value in values)


with open(out, "w") as source:
    source.write("// Made by tools/models.py from the networks of CHOW Tape.\n"
                 '#include "Magnet.h"\n\nnamespace tape {\n\nconst Network '
                 "kNetworks[kNetworkWidths][kNetworkSaturations] = {\n")
    for width in range(0, 101, 10):
        with open("%s/hyst_width_%d.json" % (folder, width)) as file:
            models = json.load(file)
        source.write("{\n")
        for saturation in range(0, 101, 5):
            layers = [layer for layer in models["drive_%d_%d" % (saturation, width)]
                      ["layers"] if layer["type"] == "dense"]
            assert [layer["activation"] for layer in layers] == ["tanh", "tanh", ""]
            first, second, last = (layer["weights"] for layer in layers)
            assert (len(first[0]), len(second[0]), len(last[0])) == (5, 4, 4)
            source.write("\t{ { %s }, %s,\n\t{ %s }, %s,\n\t%s, %.9g },\n" % (
                ", ".join(row(line, 4) for line in first[0]), row(first[1], 4),
                ", ".join(row(line, 4) for line in second[0]), row(second[1], 4),
                row([line[0] for line in last[0]], 4), last[1][0]))
        source.write("},\n")
    source.write("};\n\n}\n")
