#!/usr/bin/env python3
"""Tests for app-folder-check.py and kpac-origin.py.

usage: python3 -I App-Store-Scripts-Tools-Packager/tests/test_app_folder_check.py

fixtures/ holds one folder that passes. Each failing folder is that one with
a single thing broken, made in a temporary directory: a repository must not
carry a fake key, package or build output of its own.
"""

import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
CHECK = os.path.join(TOOLS, "app-folder-check.py")
ORIGIN = os.path.join(TOOLS, "kpac-origin.py")
APP = "Games/goodapp"


class Store(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="app-folder-")
        self.addCleanup(shutil.rmtree, self.root)
        self.store = os.path.join(self.root, "store")
        shutil.copytree(os.path.join(HERE, "fixtures"), self.store)

    def path(self, name):
        return os.path.join(self.store, APP, name)

    def write(self, name, text):
        os.makedirs(os.path.dirname(self.path(name)), exist_ok=True)
        with open(self.path(name), "w") as handle:
            handle.write(text)

    def add(self, name, text):
        with open(self.path(name), "a") as handle:
            handle.write(text)

    def replace(self, name, old, new):
        with open(self.path(name)) as handle:
            text = handle.read()
        self.assertIn(old, text)
        self.write(name, text.replace(old, new))

    def check(self, *arguments):
        return subprocess.run(
            [sys.executable, "-I", CHECK] + list(arguments),
            capture_output=True, text=True,
            env=dict(os.environ, KANSO_APP_STORE_DIR=self.store))

    def assert_passes(self, *arguments):
        done = self.check(*(arguments or (APP,)))
        self.assertEqual(done.stdout, "PASS %s\n" % APP, done.stderr)
        self.assertEqual(done.returncode, 0)

    def assert_fails(self, rule, where, reason=""):
        """Only this rule fails, and one finding names the place."""
        done = self.check(APP)
        self.assertEqual(done.returncode, 1, done.stdout + done.stderr)
        findings = done.stdout.splitlines()[:-1]
        rules = {line.split()[2] for line in findings}
        self.assertEqual(rules, {str(rule)}, done.stdout)
        prefix = "FAIL %s %d %s" % (APP, rule, where)
        self.assertTrue(any(line.startswith(prefix) and reason in line
            for line in findings), done.stdout)


class Json(Store):
    def test_same_findings_as_text(self):
        os.remove(self.path("docs/test-record.txt"))
        done = self.check("--json", APP)
        report = json.loads(done.stdout)
        self.assertEqual(done.returncode, 1)
        self.assertEqual(report["ok"], False)
        self.assertEqual(report["blocks_signing"], False)
        self.assertEqual(report["folders"],
            [{"folder": APP, "ok": False, "version": "1.2.0"}])
        self.assertEqual(report["findings"], [{
            "folder": APP, "rule": 18, "rule_name": "test record",
            "file": "docs/test-record.txt", "line": 1,
            "message": "there is no test record", "upstream": ""}])

    def test_good_folder(self):
        done = self.check("--json", APP)
        self.assertEqual(done.returncode, 0)
        self.assertEqual(json.loads(done.stdout)["findings"], [])


class FolderIsComplete(Store):
    def test_good_folder_passes(self):
        self.assert_passes()

    def test_1_missing_heading(self):
        self.replace("README.md", "## Test\n", "## Testing\n")
        self.assert_fails(1, "README.md:", "'Test'")

    def test_1_template_text(self):
        self.replace("README.md", "It shows one", "<One sentence.> It shows")
        self.assert_fails(1, "README.md:3 ", "template text")

    def test_2_status_words(self):
        self.replace("README.md", "Status: works", "Status: works, mostly")
        self.assert_fails(2, "README.md:8 ")

    def test_2_gaps_need_naming(self):
        self.replace("README.md", "Status: works", "Status: works with gaps")
        self.assert_fails(2, "README.md:8 ", "names no gap")

    def test_2_does_not_build_outside_unfinished(self):
        self.replace("README.md", "Status: works", "Status: does not build")
        self.assert_fails(2, "README.md:8 ", "Unfinished")

    def test_3_no_licence(self):
        os.remove(self.path("LICENSE"))
        self.assert_fails(3, ".:1 ", "licence file")

    def test_3_no_third_party_line(self):
        with open(os.path.join(self.store, "THIRD_PARTY.md"), "w"):
            pass
        self.assert_fails(3, ".:1 ", "THIRD_PARTY.md")

    def test_4_two_entry_points(self):
        self.write("build.sh", "#!/bin/sh\n")
        self.assert_fails(4, "build.sh:1 ", "more than one")

    def test_5_checksum(self):
        self.replace("goodapp-1.2.0.recipe", "0123456789abcdef", "0")
        self.assert_fails(5, "goodapp-1.2.0.recipe:4 ")

    def test_5_name(self):
        self.replace("goodapp-1.2.0.recipe", "goodapp = ", "otherapp = ")
        self.assert_fails(5, "goodapp-1.2.0.recipe:", "otherapp")

    def test_6_patch_without_reason(self):
        self.write("patches/0002-x.patch", "--- a/x\n+++ b/x\n")
        self.assert_fails(6, "patches/0002-x.patch:1 ")

    def test_6_patch_outside_patches(self):
        os.rename(self.path("patches/0001-title.patch"),
            self.path("0001-title.patch"))
        self.assert_fails(6, "0001-title.patch:1 ", "belongs in patches/")

    def test_7_wrong_category(self):
        self.replace("CMakeLists.txt", "CATEGORY Games", "CATEGORY System")
        self.assert_fails(7, "CMakeLists.txt:3 ")

    def test_7_no_category(self):
        self.replace("CMakeLists.txt", "\tPACKAGE_CATEGORY Games\n", "")
        self.assert_fails(7, ".:1 ")

    def test_8_unlisted_dependency(self):
        self.write("pack-kpac.sh", "cat << EOF\nrequires qt6-base >= 6.10\nEOF\n")
        self.assert_fails(8, "pack-kpac.sh:2 ", "qt6-base")


class NothingIsTiedToOneMachine(Store):
    def test_9_machine_paths(self):
        for path in ("/home/bob/x", "/users/admin", "/data/x", "/tmp/x",
                "/var/tmp/x", "/dev/shm/x", "$W/sandboxes/x",
                "/opt/kanso-gcc-13/bin"):
            with self.subTest(path):
                self.write("tools/x.sh", "cd %s\n" % path)
                self.assert_fails(9, "tools/x.sh:1 ")

    def test_10_compilers(self):
        for compiler in ("clang++-18", "/usr/bin/clang", "/usr/bin/gcc", "/usr/bin/c++",
                "gcc-12", "g++-14"):
            with self.subTest(compiler):
                self.write("tools/x.sh", "CC=%s\n" % compiler)
                self.assert_fails(10, "tools/x.sh:1 ")

    def test_10_sdk_and_target_paths_pass(self):
        self.write("tools/x.sh",
            "CC=gcc-13\nln -s g++ $(TARGET_DIR)/usr/bin/c++\n")
        self.assert_passes()

    def test_10_sdk_clang_passes(self):
        self.write("tools/x.sh", "CC=clang CXX=clang++\n")
        self.assert_passes()


class NothingInGitThatShouldNotBe(Store):
    def test_11_built_files(self):
        for name in ("a.kpac", "a.o", "a.so.1", "a.tar.gz", "a.zip",
                "build/a.txt"):
            with self.subTest(name):
                self.write(name, "x")
                self.assert_fails(11, name.split("a.txt")[0])
                os.remove(self.path(name))

    def test_11_large_file(self):
        with open(self.path("big.bin"), "wb") as handle:
            handle.truncate(6 * 1024 * 1024)
        self.assert_fails(11, "big.bin:1 ", "6.0 MB")

    def test_12_secret_name(self):
        self.write("id_ed25519", "x")
        self.assert_fails(12, "id_ed25519:1 ")

    def test_12_secret_text_is_not_printed(self):
        value = "a1b2c3d4" * 4
        self.write("tools/x.sh", "\nAPI_HASH=%s\n" % value)
        self.assert_fails(12, "tools/x.sh:2 ")
        self.assertNotIn(value, self.check(APP).stdout)


class ItIsNotAStub(Store):
    def test_13_marker(self):
        self.add("GoodApp.cpp", "// TODO: the rest\n")
        self.assert_fails(13, "GoodApp.cpp:")

    def test_13_marker_named_in_readme(self):
        self.add("GoodApp.cpp", "// TODO: the rest\n")
        self.replace("README.md", "Nothing known.",
            "The rest of `GoodApp.cpp` is not written.")
        self.assert_passes()

    def test_13_marker_in_a_patch(self):
        self.write("patches/0002-x.patch",
            "# One.\n# Two.\n--- a/x\n+++ b/x\n-// TODO old\n+// TODO new\n")
        self.assert_fails(13, "patches/0002-x.patch:6 ")

    def test_14_do_nothing(self):
        for body in ("", "return B_OK;", "return true;", "/* later */",
                "return B_NOT_SUPPORTED;"):
            with self.subTest(body):
                self.write("Export.cpp",
                    "status_t\nWindow::ExportAs(const char* p)\n{\n%s\n}\n"
                    % body)
                self.assert_fails(14, "Export.cpp:2 ", "ExportAs()")

    def test_15_dead_menu_item(self):
        self.write("Menu.cpp",
            'm->AddItem(new BMenuItem("Go",\n\tnew BMessage(kMsgGo)));\n')
        self.assert_fails(15, "Menu.cpp:2 ", "kMsgGo")

    def test_15_dead_messenger_send(self):
        self.write("Send.cpp", "messenger.SendMessage(kMsgGo);\n")
        self.assert_fails(15, "Send.cpp:1 ", "kMsgGo")

    def test_16_if_0(self):
        self.write("Off.cpp", "#if 0\n#endif\n")
        self.assert_fails(16, "Off.cpp:1 ")

    def test_16_options(self):
        for option in ("--disable-sound", "-DWITH_SOUND=OFF"):
            with self.subTest(option):
                self.write("tools/x.sh", "./configure %s\n" % option)
                self.assert_fails(16, "tools/x.sh:1 ")

    def test_16_exclusion_in_notes(self):
        self.write("tools/x.sh", "cmake -DWITH_SOUND=OFF\n")
        self.add("README.md", "`WITH_SOUND`: the game has none.\n")
        self.assert_passes()

    def test_17_two_paths(self):
        self.write("Path.cpp", "#ifdef __HAIKU__\n#else\n#endif\n")
        self.assert_fails(17, "Path.cpp:1 ")


class ItWasSeenWorking(Store):
    def test_18_no_record(self):
        os.remove(self.path("docs/test-record.txt"))
        self.assert_fails(18, "docs/test-record.txt:1 ")
        self.assert_passes("--before-test", APP)

    def test_18_old_record(self):
        self.replace("CMakeLists.txt", "1.2.0", "1.3.0")
        self.assert_fails(18, "docs/test-record.txt:3 ", "1.3.0")

    def test_18_ok_without_screenshot(self):
        self.replace("docs/test-record.txt",
            "screenshot: docs/goodapp.png\n", "")
        self.assert_fails(18, "docs/test-record.txt:5 ")


class CommandLine(Store):
    def test_all_writes_a_report(self):
        report = os.path.join(self.root, "report.md")
        done = self.check("--all", "--report", report)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        with open(report) as handle:
            self.assertIn("| %s | PASS | 0 | 0 |" % APP, handle.read())

    def test_upstream_code_is_marked(self):
        self.write("SOURCES", "bundled engine Ardour-9.11.0\n")
        self.write("engine/a.cpp", "// TODO one\n")
        self.write("b.cpp", "// TODO two\n")
        lines = self.check(APP).stdout.splitlines()
        self.assertTrue(lines[0].endswith("two"), lines)
        self.assertTrue(
            lines[1].endswith("one [upstream: Ardour-9.11.0]"), lines)
        report = os.path.join(self.root, "report.md")
        self.check("--all", "--report", report)
        with open(report) as handle:
            text = handle.read()
        self.assertIn("| 13 | stub markers | 1 | 1 |", text)
        self.assertIn("`engine/a.cpp` line 1 (upstream: Ardour-9.11.0)", text)

    def test_imported_app_code_is_upstream(self):
        self.replace("README.md", "native Kanso app", "https://example.org/x")
        self.write("b.cpp", "// TODO\n")
        self.write("tools/x.sh", "CC=gcc-12\n")
        out = self.check(APP).stdout
        self.assertIn("b.cpp:1 TODO: // TODO [upstream: goodapp]\n", out)
        self.assertIn("compiler that is not the SDK's: gcc-12\n", out)

    def test_bad_folders(self):
        for spec in ("Games", "Games/none", "../store/Games", "/etc/ssl"):
            with self.subTest(spec):
                self.assertEqual(self.check(spec).returncode, 2)


class Origin(Store):
    def setUp(self):
        super().setUp()
        self.git("init", "-q")
        self.git("add", "-A")
        self.git("-c", "user.name=t", "-c", "user.email=t@localhost",
            "commit", "-q", "-m", "x")
        self.stage = os.path.join(self.root, "stage")
        os.makedirs(os.path.join(self.stage, "usr/bin"))
        with open(os.path.join(self.stage, "usr/bin/GoodApp"), "w"):
            pass
        self.meta = os.path.join(self.root, "meta")

    def git(self, *arguments):
        return subprocess.run(["git", "-C", self.store] + list(arguments),
            check=True, capture_output=True, text=True).stdout.strip()

    def origin(self, folder=APP):
        subprocess.run([sys.executable, "-I", ORIGIN, "write",
            "--folder", os.path.join(self.store, folder),
            "--stage", self.stage, "--append", self.meta], check=True)
        with open(self.meta) as handle:
            rows = [line.rstrip("\n").split("\t") for line in handle]
        self.assertEqual([row[1] for row in rows], ["usr/bin/GoodApp"] * 2)
        return [bytes.fromhex(row[4]).decode() for row in rows]

    def test_records_folder_and_commit(self):
        self.assertEqual(self.origin(), [APP, self.git("rev-parse", "HEAD")])

    def test_uncommitted_change_is_marked(self):
        self.add("GoodApp.cpp", "\n")
        self.assertTrue(self.origin()[1].endswith("-dirty"))

    def os_program(self):
        """The same repository, as a Kanso OS one with the program in it."""
        for path in ("src/kanso/apps/depot/a.cpp", "src/kanso/libs/b.cpp"):
            path = os.path.join(self.store, path)
            os.makedirs(os.path.dirname(path))
            with open(path, "w"):
                pass
        self.git("add", "-A")
        self.git("-c", "user.name=t", "-c", "user.email=t@localhost",
            "commit", "-q", "-m", "os")

    def test_os_program_is_marked_as_one(self):
        self.os_program()
        self.assertEqual(self.origin("src/kanso/apps/depot"),
            ["kanso-os:src/kanso/apps/depot", self.git("rev-parse", "HEAD")])

    def test_os_program_needs_its_libraries_committed(self):
        self.os_program()
        with open(os.path.join(self.store, "src/kanso/libs/b.cpp"), "w") as f:
            f.write("changed\n")
        self.assertTrue(
            self.origin("src/kanso/apps/depot")[1].endswith("-dirty"))


if __name__ == "__main__":
    unittest.main()
