#!/usr/bin/env python3
"""Turn upstream's five trained networks into a C++ header.

usage: models.py GainStageTraining/models out/Models.h
"""
import json
import sys

folder, out = sys.argv[1:]
names = ("0", "25", "50", "75", "100")


def numbers(values):
    if isinstance(values, list):
        for value in values:
            yield from numbers(value)
    else:
        yield "%.9gf" % values if "." in "%.9g" % values or "e" in "%.9g" % values \
            else "%.9g.f" % values


with open(out, "w") as header:
    header.write("// Made by tools/models.py from the networks of ChowCentaur.\n"
                 "#pragma once\n\nstatic const Weights kModels[] = {\n")
    for name in names:
        with open("%s/centaur_%s.json" % (folder, name)) as source:
            gru, dense = json.load(source)["layers"]
        kernel, recurrent, bias = gru["weights"]
        assert (len(kernel), len(recurrent), len(bias)) == (1, 8, 2)
        assert all(len(row) == 24 for row in kernel + recurrent + bias)
        assert len(dense["weights"][0]) == 8 and len(dense["weights"][1]) == 1
        header.write("\t{ // gain %s%%\n" % name)
        for part in (kernel, recurrent, bias, dense["weights"][0], dense["weights"][1]):
            header.write("\t\t{ %s },\n" % ", ".join(numbers(part)))
        header.write("\t},\n")
    header.write("};\n")
