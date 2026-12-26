#!/usr/bin/env python3
"""Copy the libraries Kasen needs into a package directory.

usage: pack-libs.py PREFIX DEST READELF PATCHELF

PREFIX is the folder ../mediawerks/engine-build/build-deps.sh installs into:
glib, sndfile and samplerate built with the Kanso GCC 13. A library that is
not in PREFIX has to be part of Kanso OS, and is not copied.
"""

import os
import re
import shutil
import subprocess
import sys

SEEDS = (
    "libgio-2.0.so.0",
    "libgobject-2.0.so.0",
    "libglib-2.0.so.0",
    "libsamplerate.so.0",
    "libsndfile.so.1",
)


def main():
    if len(sys.argv) != 5:
        sys.exit("usage: pack-libs.py PREFIX DEST READELF PATCHELF")
    lib = os.path.join(sys.argv[1], "lib")
    dest, readelf, patchelf = sys.argv[2:]
    shutil.rmtree(dest, ignore_errors=True)
    os.makedirs(dest)
    queue = list(SEEDS)
    copied = set()
    while queue:
        name = queue.pop()
        path = os.path.join(lib, name)
        if name in copied:
            continue
        if not os.path.exists(path):
            if name in SEEDS:
                sys.exit("missing " + path)
            continue
        copied.add(name)
        shutil.copyfile(os.path.realpath(path), os.path.join(dest, name))
        os.chmod(os.path.join(dest, name), 0o644)
        # The copies are found next to each other.
        subprocess.check_call([patchelf, "--force-rpath", "--set-rpath", "$ORIGIN",
            os.path.join(dest, name)])
        out = subprocess.check_output([readelf, "-dW", path], text=True)
        queue += re.findall(r"\(NEEDED\).*\[(.*)\]", out)
    print("kasen libs:", " ".join(sorted(copied)))


if __name__ == "__main__":
    main()
