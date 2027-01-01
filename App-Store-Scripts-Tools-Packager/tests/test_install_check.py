#!/usr/bin/env python3
"""Tests for kpac-install-check.py.

usage: python3 -I App-Store-Scripts-Tools-Packager/tests/test_install_check.py

A small stand-in for kpac prints the member list, so no package is needed.
The lists are compared with the installer's source when KANSO_OS_DIR names a
Kanso OS checkout; without one that test is skipped.
"""

import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHECK = os.path.join(TOOLS, "kpac-install-check.py")


class Install(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="install-check-")
        self.addCleanup(shutil.rmtree, self.root)
        self.kpac = os.path.join(self.root, "kpac")
        with open(self.kpac, "w") as handle:
            handle.write('#!/bin/sh\ncat "$2"\n')
        os.chmod(self.kpac, 0o755)

    def package(self, name, members, kind="app", version="1", extra=""):
        path = os.path.join(self.root, "%s-%s.kpac" % (name, version))
        with open(path, "w") as handle:
            handle.write("kpac\t1\t%s\t%s\tx86_64\tText\n" % (name, version))
            for member in members:
                what = "file"
                if member.endswith("/"):
                    what, member = "dir", member[:-1]
                elif " -> " in member:
                    what, member = "symlink", member.replace(" -> ", "\t")
                handle.write("member\t%s\t0755\t0\t-\t%s\n" % (what, member))
            if kind != "app":
                handle.write("kind\t%s\n" % kind)
            handle.write(extra + "signature\tabsent\n")
        return path

    def check(self, *paths):
        done = subprocess.run(
            [sys.executable, "-I", CHECK, *paths], capture_output=True,
            text=True, env=dict(os.environ, KPAC=self.kpac))
        return done.returncode, done.stdout + done.stderr

    def good(self, *paths):
        status, text = self.check(*paths)
        self.assertEqual(status, 0, text)

    def bad(self, words, *paths):
        status, text = self.check(*paths)
        self.assertEqual(status, 1, text)
        self.assertIn(words, text)

    def test_app(self):
        self.good(self.package("a", [
            "usr/", "usr/bin/", "usr/bin/A", "usr/bin/a -> /opt/x",
            "usr/share/kanso/a/licenses/", "usr/share/kanso/a/licenses/MIT"]))

    def test_licence_folder_outside(self):
        self.bad("/usr/share/licenses/a/MIT is outside",
                 self.package("a", ["usr/share/licenses/a/MIT"]))

    def test_link_outside(self):
        self.bad("/usr/lib/liba.so is outside",
                 self.package("a", ["usr/lib/liba.so -> kanso/liba.so"]))

    def test_system(self):
        self.good(self.package("kanso-system", [
            "usr/lib/libtracker.so", "usr/bin/FileManager",
            "usr/share/kanso/base-provides"]))
        for path in ("etc/shadow", "usr/lib/modules/6.6.18/a.ko",
                "usr/bin/postgres", "usr/share/kanso/keys/k.pub"):
            self.bad("/%s is outside what a system update" % path,
                     self.package("kanso-system", [path]))
        self.good(self.package("kanso-updater", ["usr/bin/kpac-activate"]))
        self.good(self.package("kanso-updater", ["usr/bin/kpac-activate"]),
                  self.package("kanso-system", ["usr/bin/kpac-activate"]))

    def test_dots(self):
        self.bad("not a plain path",
                 self.package("a", ["usr/bin/../../etc/passwd"]))

    def test_library(self):
        good = "usr/lib/kanso/lib/qt/lib/libQt.so"
        self.good(self.package("qt", [good], "lib"))
        self.bad("for library packages", self.package("a", [good]))
        self.bad("only place", self.package("other", [good], "lib"))
        self.bad("only place", self.package("qt", ["usr/bin/moc"], "lib"))

    def test_command_line_package(self):
        self.good(self.package("mtr", ["usr/sbin/mtr"], "cli"))

    def test_sdk(self):
        members = ["usr/include/stdio.h", "usr/lib/crt1.o", "usr/lib/libc.so"]
        self.good(self.package("kanso-sdk", members))
        self.bad("is outside", self.package("a", members))
        self.bad("marked kind cli", self.package("kanso-sdk", members, "cli"))

    def test_core(self):
        self.bad("program of the system",
                 self.package("a", ["usr/bin/Deskbar"]))
        self.bad("kept for the system", self.package("deskbar", ["usr/bin/X"]))
        self.good(self.package("depot", ["usr/bin/Depot"]))

    def test_two_packages_one_directory(self):
        members = ["usr/share/kanso/licenses/"]
        one = self.package("a", members)
        self.good(one)
        self.bad("only one package may have it", one,
                 self.package("b", members))
        self.good(one, self.package("a", members, version="2"))
        self.good(one, self.package("c", members, extra="conflicts\ta\n"))

    def test_shared_directory(self):
        members = ["usr/lib/kanso/add-ons/media/VST3/"]
        self.good(self.package("a", members), self.package("b", members))

    def test_json(self):
        path = self.package("a", ["usr/share/licenses/a/MIT"])
        status, text = self.check("--json", path)
        report = json.loads(text)
        self.assertEqual(status, 1)
        self.assertFalse(report["ok"])
        self.assertTrue(report["blocks_signing"])
        self.assertIn("is outside", report["findings"][0]["message"])
        status, text = self.check("--json", self.package("b", ["usr/bin/B"]))
        self.assertEqual((status, json.loads(text)["findings"]), (0, []))

    def test_lists_are_the_installers(self):
        source = os.path.join(
            os.environ.get("KANSO_OS_DIR", ""),
            "src/kanso/libs/libkpac/vfs/activate.cpp")
        if not os.path.isfile(source):
            self.skipTest("KANSO_OS_DIR names no Kanso OS checkout")
        with open(source) as handle:
            text = re.sub(r"/\*.*?\*/", "", handle.read(), flags=re.S)
        spec = importlib.util.spec_from_file_location("check", CHECK)
        check = importlib.util.module_from_spec(spec)
        sys.dont_write_bytecode = True
        spec.loader.exec_module(check)
        for function, ours in (
                ("shared_prefix", check.SHARED_DIRS),
                ("program_path_ok", check.PROGRAM_PREFIXES),
                ("core_exec_path", check.CORE_PATHS),
                ("core_package", check.CORE_PACKAGES)):
            body = re.search(r"\n%s\(const[^;]*?\n\{(.*?)\n\}" % function,
                             text, re.S).group(1)
            found = set(re.findall(r'"([^"]+)"', body)) - {".", ".."}
            self.assertEqual(found, set(ours), function)
        body = re.search(r"\nsdk_file_ok\(const[^;]*?\n\{(.*?)\n\}", text,
                         re.S).group(1)
        self.assertEqual(
            set(re.findall(r'"([^"]+)"', body)) - {"/usr/lib/"},
            set(check.SDK_PREFIXES) | check.SDK_PATHS | check.SDK_LIB_NAMES
            | set(check.SDK_LIB_PREFIXES))


if __name__ == "__main__":
    unittest.main()
