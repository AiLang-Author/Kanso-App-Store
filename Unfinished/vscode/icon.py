#!/usr/bin/env python3
"""Writes the VS Code icon as a Kanso vector icon: icon.py OUT.hvif"""
import sys

STYLES = [(0x14, 0x3A, 0x5C), (0x2B, 0x88, 0xD8), (0xFF, 0xFF, 0xFF)]
PATHS = [
    [(8, 12), (12, 8), (56, 8), (60, 12), (60, 56), (56, 60), (12, 60), (8, 56)],
    [(4, 8), (8, 4), (52, 4), (56, 8), (56, 52), (52, 56), (8, 56), (4, 52)],
    [(22, 16), (26, 20), (16, 30), (26, 40), (22, 44), (8, 30)],
    [(38, 16), (52, 30), (38, 44), (34, 40), (44, 30), (34, 20)],
]
SHAPES = [(0, [0]), (1, [1]), (2, [2, 3])]

out = bytearray(b"ncif")
out.append(len(STYLES))
for red, green, blue in STYLES:
    out += bytes([3, red, green, blue])        # solid colour, no alpha
out.append(len(PATHS))
for path in PATHS:
    out += bytes([0x02 | 0x08, len(path)])     # closed, straight lines
    for x, y in path:
        out += bytes([x + 32, y + 32])         # whole numbers, one byte
out.append(len(SHAPES))
for style, paths in SHAPES:
    out += bytes([0x0A, style, len(paths), *paths, 0])
open(sys.argv[1], "wb").write(out)
