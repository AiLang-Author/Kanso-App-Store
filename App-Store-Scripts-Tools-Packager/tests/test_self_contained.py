#!/usr/bin/env python3
"""Tests for the compiler exception in kpac-self-contained.py.

usage: python3 -I App-Store-Scripts-Tools-Packager/tests/test_self_contained.py

Small ELF files get a .comment of the test's choice, so the whole check runs.
Needs the Kanso toolchain, as the check itself does.
"""

import os
import shutil
import subprocess
import sys
import tempfile
import unittest

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHECK = os.path.join(TOOLS, "kpac-self-contained.py")
CC = os.environ.get("KANSO_CC", os.path.expanduser(
    "~/kanso-br/host/bin/x86_64-buildroot-linux-gnu-gcc"))
CLANG = ("clang version 24.0.0git (https://chromium.googlesource.com/a/"
         "external/github.com/llvm/llvm-project " + "8" * 40 + ")")
OTHER_CLANG = "clang version 18.1.3 (Ubuntu 18.1.3-1)"
GCC12 = "GCC: (Buildroot 2024.02) 12.3.0"
GCC13 = "GCC: (Buildroot 2024.02) 13.2.0"
FOLDER = "usr/lib/kanso/chromium"


class CompilerException(unittest.TestCase):
    def setUp(self):
        self.stage = tempfile.mkdtemp(prefix="self-contained-")
        self.addCleanup(shutil.rmtree, self.stage)

    def add(self, folder, comment, needed=""):
        top = os.path.join(self.stage, folder)
        os.makedirs(top, exist_ok=True)
        path = os.path.join(top, "libx.so")
        text = os.path.join(self.stage, "comment")
        with open(text, "wb") as handle:
            handle.write(b"\0".join(c.encode() for c in comment) + b"\0")
        extra = []
        if needed:
            lib = os.path.join(self.stage, needed)
            subprocess.run([CC, "-shared", "-nostdlib", "-x", "c", "/dev/null",
                            "-Wl,-soname," + needed, "-o", lib], check=True)
            extra = ["-Wl,--no-as-needed", "-x", "none", lib]
        subprocess.run([CC, "-shared", "-nostdlib", "-x", "c", "/dev/null",
                        "-o", path] + extra, check=True)
        if needed:
            os.unlink(lib)
        subprocess.run([CC[:-3] + "objcopy", "--remove-section", ".comment",
                        "--add-section", ".comment=" + text, path], check=True)
        os.unlink(text)

    def check(self, *more):
        return subprocess.run([sys.executable, "-I", CHECK, self.stage,
                               "--check"] + list(more), capture_output=True,
                              text=True)

    def test_our_gcc_passes(self):
        self.add("usr/lib/kanso/app", [GCC13])
        self.assertEqual(self.check().returncode, 0)

    def test_chromium_passes_with_its_compilers(self):
        self.add(FOLDER, [GCC12, GCC13, CLANG])
        done = self.check("--package", "chromium")
        self.assertEqual((done.returncode, done.stdout), (0, ""))

    def test_no_package_name_no_exception(self):
        self.add(FOLDER, [CLANG])
        self.assertEqual(self.check().returncode, 1)

    def test_other_package_is_refused(self):
        self.add(FOLDER, [CLANG])
        for name in ("chromium2", "iceweasel", ""):
            self.assertEqual(self.check("--package", name).returncode, 1)

    def test_other_folder_is_refused(self):
        for folder in ("usr/bin", "usr/lib/kanso/chromium2"):
            self.add(folder, [CLANG])
            done = self.check("--package", "chromium")
            self.assertIn("compiler " + folder + "/", done.stdout)

    def test_other_compilers_are_refused(self):
        for line in (OTHER_CLANG, "GCC: (Ubuntu 13.2.0-4) 12.3.0",
                     "GCC: (Buildroot 2024.02) 14.1.0", CLANG + " " + OTHER_CLANG):
            self.add(FOLDER, [GCC13, line])
            self.assertEqual(
                self.check("--package", "chromium").returncode, 1, line)

    def test_missing_library_is_still_refused(self):
        self.add(FOLDER, [CLANG], needed="libnowhere.so.1")
        done = self.check("--package", "chromium")
        self.assertEqual(done.returncode, 1)
        self.assertIn("needs libnowhere.so.1", done.stdout)


if __name__ == "__main__":
    unittest.main()
