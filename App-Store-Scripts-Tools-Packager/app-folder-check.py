#!/usr/bin/env python3
"""Check that an app's source folder meets APP_POLICY.md.

usage: python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py <Category>/<app> [...]
       python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py --all [--report FILE]

--json prints one JSON object instead, described in README.md. The exit code
is the same.

--before-test leaves out rule 18, the test record. A new version has to be
built once before anyone can test it. kpac-sign.sh never passes it.

Prints FAIL <folder> <rule> <file>:<line> <reason> for each finding, with
[upstream: NAME] after it when the code came from another project, then
PASS <folder> or FAIL <folder> (<n> findings). Exit 0 only when every folder
passes, 1 when one fails, 2 for a usage error. It never edits a folder.

The tree is the one this script sits in, or KANSO_APP_STORE_DIR.
kpac-layout-check.py checks the inside of a built package. This checks the
folder the package is built from.
"""

import argparse
import collections
import fnmatch
import functools
import importlib.util
import json
import multiprocessing
import os
import re
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))


def load_source_module():
    """Load the neighbour module. python3 -I leaves this folder off the path."""
    path = os.path.join(TOOLS, "app_folder_source.py")
    spec = importlib.util.spec_from_file_location("app_folder_source", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


source = load_source_module()

# Exceptions. Each needs the owner's reason. Nobody else adds one.

# Rule 10: folder -> reason it may use another compiler.
# clang needs none: it is in the Kanso SDK. A versioned or /usr/bin clang is
# some other machine's, and is still refused.
COMPILER_EXCEPTIONS = {}

# Rule 11: file path from the repository root -> reason it may pass 5 MB.
LARGE_FILE_EXCEPTIONS = {
    "Multimedia-Audio/first-night/preview/song.mp3": "the song of the video",
}

MAX_FILE_BYTES = 5 * 1024 * 1024
# Bigger text files are data, not code. They are not searched for secrets.
MAX_SCAN_BYTES = 4 * 1024 * 1024

PARALLEL = min(4, os.cpu_count() or 1)

NOT_CATEGORIES = {"AGENT", "App-Store-Scripts-Tools-Packager", "docs", "sources"}
UNFINISHED = "Unfinished"
STATUSES = ("works", "works with gaps", "does not build")
README_FIELDS = ("Upstream", "Licence", "Store category", "Status")
README_SECTIONS = (
    "Build", "Dependencies", "Test", "What does not work", "Notes")
RULE_NAMES = {
    1: "README complete", 2: "honest status", 3: "licence",
    4: "one build entry point", 5: "recipe complete", 6: "patches explained",
    7: "store category", 8: "dependencies listed", 9: "machine paths",
    10: "SDK compiler only", 11: "nothing built or large in git",
    12: "no secrets", 13: "stub markers", 14: "do-nothing functions",
    15: "dead controls", 16: "switched-off features",
    17: "one platform path", 18: "test record",
}

Finding = collections.namedtuple(
    "Finding", "rule path line reason origin", defaults=("",))
Added = collections.namedtuple("Added", "path line text")

BUNDLED_RE = re.compile(r"^bundled\s+(\S+)\s+(\S+)", re.M)


class Folder:
    """One app folder: its files, its README sections and its metadata."""

    def __init__(self, root, spec):
        self.root = root
        self.spec = spec
        self.category, self.name = spec.split("/")
        self.path = os.path.join(root, spec)
        self.files = list_files(root, spec)
        self._text = {}
        self.fields, self.sections, self.section_lines = parse_readme(
            self.text("README.md"))

    @property
    def unfinished(self):
        return self.category == UNFINISHED

    def text(self, relative):
        """A file's text, or an empty string if it is not there."""
        if relative not in self._text:
            self._text[relative] = read_text(
                os.path.join(self.path, relative))
        return self._text[relative]

    def matching(self, *patterns):
        return [name for name in self.files
            if any(fnmatch.fnmatch(os.path.basename(name), pattern)
                for pattern in patterns)]

    def build_files(self):
        return self.matching("CMakeLists.txt", "*.cmake", "Makefile",
            "makefile", "GNUmakefile", "Makefile.*", "*.mk", "*.sh",
            "kanso.build", "*.recipe")

    def patches(self):
        return self.matching("*.patch", "*.patchset", "*.diff")

    def native_sources(self):
        """C and C++ in the folder. Downloaded source is never here."""
        return [name for name in self.files
            if name.lower().endswith(source.CPP_SUFFIXES)]

    def upstream_of(self, path):
        """The outside project a file came from, or an empty string.

        SOURCES says so for a part of the folder: bundled <path> <name>.
        Without such a line, all C and C++ of a folder whose README names an
        upstream address came from there. It may hold Kanso changes since.
        """
        bundled = BUNDLED_RE.findall(self.text("SOURCES"))
        for part, name in bundled:
            if path == part or path.startswith(part.rstrip("/") + "/"):
                return name
        said = self.fields.get("Upstream", "")
        if (bundled or not path.lower().endswith(source.CPP_SUFFIXES)
                or not re.search(r"https?://", said)):
            return ""
        return self.name

    def excused(self, sections, *names):
        """True when a README section names any of the given names."""
        prose = "\n".join(self.sections.get(name, "") for name in sections)
        return any(name and re.search(
            r"(?<![\w-])%s(?![\w-])" % re.escape(name), prose)
            for name in names)


def read_text(path):
    try:
        if os.path.islink(path) or os.path.getsize(path) > MAX_SCAN_BYTES:
            return ""
        with open(path, "rb") as handle:
            data = handle.read()
    except OSError:
        return ""
    if b"\0" in data[:8192]:
        return ""
    return data.decode("utf-8", "replace")


def list_files(root, spec):
    """Files git has or would add, relative to the folder.

    Outside a checkout, as in the tree kpac-sign.sh exports, every file.
    """
    if os.path.exists(os.path.join(root, ".git")):
        listed = subprocess.run(
            ["git", "-C", root, "ls-files", "-z", "--cached", "--others",
                "--exclude-standard", "--", spec + "/"],
            capture_output=True, check=True).stdout.decode(
                "utf-8", "surrogateescape")
        names = {name for name in listed.split("\0") if name}
        found = [os.path.relpath(name, spec) for name in names
            if os.path.lexists(os.path.join(root, name))]
        return sorted(found)
    found = []
    base = os.path.join(root, spec)
    for directory, _, names in os.walk(base):
        for name in names:
            found.append(os.path.relpath(os.path.join(directory, name), base))
    return sorted(found)


def parse_readme(text):
    """README bullet fields, section text, and each heading's line."""
    fields = {}
    sections = {}
    lines = {}
    current = None
    fenced = False
    for number, line in enumerate(text.splitlines(), 1):
        if line.lstrip().startswith("```"):
            fenced = not fenced
        heading = None if fenced else re.match(r"##\s+(.+?)\s*$", line)
        if heading:
            current = heading.group(1)
            sections[current] = ""
            lines[current] = number
            continue
        if current is not None:
            sections[current] += line + "\n"
            continue
        field = re.match(r"-\s*([A-Z][A-Za-z ]+):\s*(.*?)\s*$", line)
        if field:
            fields[field.group(1)] = field.group(2)
            lines[field.group(1)] = number
    return fields, sections, lines


# A. The folder is complete.

PLACEHOLDER_RE = re.compile(
    r"\bTODO\b|\bTBD\b|(?<!\S)\?+(?!\S)|<(?!https?://|mailto:)[^<>\n]+>")


def without_code(text):
    """Text with inline and fenced code blanked. Code may use < and ?."""
    def spaces(match):
        return re.sub(r"[^\n]", " ", match.group(0))
    text = re.sub(r"^```.*?^```", spaces, text, flags=re.S | re.M)
    return re.sub(r"`[^`\n]*`", spaces, text)


def check_readme(folder):
    if "README.md" not in folder.files:
        yield Finding(1, "README.md", 1, "there is no README.md")
        return
    text = folder.text("README.md")
    title = re.match(r"#\s+\S.*\n+(?![-#\s])\S", text)
    if not title:
        yield Finding(1, "README.md", 1,
            "it does not start with a title and one sentence")
    for name in README_FIELDS:
        if not folder.fields.get(name):
            yield Finding(1, "README.md", folder.section_lines.get(name, 1),
                "'%s:' is missing or empty" % name)
    for name in README_SECTIONS:
        if not folder.sections.get(name, "").strip():
            yield Finding(1, "README.md", folder.section_lines.get(name, 1),
                "heading '%s' is missing or empty" % name)
    for match in PLACEHOLDER_RE.finditer(without_code(text)):
        yield Finding(1, "README.md", source.line_of(text, match.start()),
            "template text left in: %s" % match.group(0)[:60])


def check_status(folder):
    status = folder.fields.get("Status", "")
    line = folder.section_lines.get("Status", 1)
    if status not in STATUSES:
        yield Finding(2, "README.md", line,
            "status is not exactly one of: %s" % ", ".join(STATUSES))
        return
    if status == "does not build" and not folder.unfinished:
        yield Finding(2, "README.md", line,
            "'does not build' belongs in %s/" % UNFINISHED)
    gaps = folder.sections.get("What does not work", "").strip()
    if status == "works with gaps" and (
            not gaps or gaps.rstrip(".").lower() == "nothing known"):
        yield Finding(2, "README.md", line,
            "'works with gaps' but 'What does not work' names no gap")


def third_party_names(folder):
    """App names in the first column of THIRD_PARTY.md, lower case."""
    names = set()
    text = read_text(os.path.join(folder.root, "THIRD_PARTY.md"))
    for row in re.findall(r"^\|([^|]+)\|", text, re.M):
        cell = re.sub(r"\(.*?\)", "", row)
        names.update(part.strip(" `").lower() for part in cell.split(","))
    return names


def check_licence(folder):
    top = [name for name in folder.files if "/" not in name]
    in_folder = any(re.match(r"(?:copying|licen[cs]e|copyright)", name, re.I)
        for name in top)
    texts = any(name.startswith(("licenses/", "LICENSES/"))
        for name in folder.files)
    if not in_folder and not texts:
        yield Finding(3, ".", 1, "there is no licence file")
    if folder.name.lower() not in third_party_names(folder):
        yield Finding(3, ".", 1, "THIRD_PARTY.md has no line for it")


def check_entry_point(folder):
    entries = [name for name in ("CMakeLists.txt", "kanso.build", "build.sh")
        if name in folder.files]
    if "kanso.build" in entries and not top_recipes(folder):
        yield Finding(4, "kanso.build", 1, "it has no .recipe beside it")
    if not entries:
        yield Finding(4, ".", 1, "no CMakeLists.txt, no .recipe with "
            "kanso.build, and no build.sh")
    elif len(entries) > 1:
        yield Finding(4, entries[1], 1,
            "more than one build entry point: %s" % ", ".join(entries))


def top_recipes(folder):
    return [name for name in folder.files
        if name.endswith(".recipe") and "/" not in name]


def recipe_value(text, key):
    """(value, line) of KEY="..." in a recipe. (None, 1) when absent."""
    match = re.search(r"(?m)^%s=(?:\"([^\"]*)\"|'([^']*)'|(\S*))" % key, text)
    if not match:
        return None, 1
    value = next((part for part in match.groups() if part is not None), "")
    return value.strip(), source.line_of(text, match.start())


def check_recipe(folder):
    for path in top_recipes(folder):
        text = folder.text(path)
        for key in ("SOURCE_URI", "LICENSE", "SUMMARY"):
            value, line = recipe_value(text, key)
            if not value:
                yield Finding(5, path, line, "%s is missing or empty" % key)
        checksum, line = recipe_value(text, "CHECKSUM_SHA256")
        if not re.fullmatch(r"[0-9a-fA-F]{64}", checksum or ""):
            yield Finding(5, path, line, "CHECKSUM_SHA256 is not 64 hex digits")
        elif not checksum.strip("0"):
            yield Finding(5, path, line, "CHECKSUM_SHA256 is all zeros")
        yield from check_recipe_name(path, text)


def check_recipe_name(path, text):
    name, dash, version = path[:-len(".recipe")].partition("-")
    if not dash or not version:
        yield Finding(5, path, 1, "the file name is not <name>-<version>.recipe")
        return
    provides, line = recipe_value(text, "PROVIDES")
    first = re.match(r"(\S+)\s*=\s*(\S+)", provides or "")
    if not first:
        return
    said_name = re.sub(r"\$\{?secondaryArchSuffix\}?", "", first.group(1))
    said_name = re.sub(r"\$\{?portName\}?", lambda _: name, said_name)
    said_version = re.sub(
        r"\$\{?portVersion\}?", lambda _: version, first.group(2))
    if said_name != name:
        yield Finding(5, path, line,
            "it provides '%s', the file name says '%s'" % (said_name, name))
    if "$" not in said_version and said_version != version:
        yield Finding(5, path, line, "it provides version %s, the file name "
            "says %s" % (said_version, version))


def patch_intro(text):
    """Explaining lines before the first change in a patch."""
    count = 0
    for line in text.splitlines():
        if re.match(r"diff |--- |\+\+\+ |Index: |@@ ", line):
            break
        if re.match(r"From [0-9a-f]{7,} |From: |Date: |---$|index ", line):
            continue
        if re.match(r".+\|\s+\d+ [+-]*$|\s*\d+ files? changed", line):
            continue
        if line.strip():
            count += 1
    return count


def check_patches(folder):
    for path in folder.patches():
        if "patches" not in path.split("/")[:-1]:
            yield Finding(6, path, 1, "a patch belongs in patches/")
        if patch_intro(folder.text(path)) < 2:
            yield Finding(6, path, 1, "it does not start with two lines on "
                "what it changes and why")


CATEGORY_RE = re.compile(
    r"\bPACKAGE_CATEGORY\s+\"?([\w-]+)|"
    r"^\s*(?:store_category|STORE_CATEGORY)=[\"']?([\w-]+)", re.M)


def metadata_files(folder):
    """Files that hold package metadata: recipe, build file, pack script."""
    names = ("CMakeLists.txt", "kanso.build", "build.sh", "pack-kpac.sh")
    return [name for name in folder.files
        if os.path.basename(name) in names] + top_recipes(folder)


def check_category(folder):
    if folder.unfinished:
        return
    said = folder.fields.get("Store category", "")
    if said and not re.match(re.escape(folder.category) + r"(?![\w-])", said):
        yield Finding(7, "README.md", folder.section_lines["Store category"],
            "the store category is not the folder's, %s" % folder.category)
    found = False
    for path in metadata_files(folder):
        text = folder.text(path)
        for match in CATEGORY_RE.finditer(text):
            found = True
            category = match.group(1) or match.group(2)
            if category != folder.category:
                yield Finding(7, path, source.line_of(text, match.start()),
                    "category %s, but the folder is in %s"
                    % (category, folder.category))
    if not found:
        yield Finding(7, ".", 1, "the package metadata names no store "
            "category (PACKAGE_CATEGORY in CMake, store_category= in "
            "kanso.build, STORE_CATEGORY= in a script)")


REQUIRES_RE = re.compile(
    r"^\s*(?:printf\s+['\"])?requires\s+([\w.+:-]+)\s*(?:[<>=]|\\n|$)", re.M)


def check_dependencies(folder):
    listed = folder.sections.get("Dependencies", "")
    wanted = {}
    if "CMakeLists.txt" in folder.files:
        # kanso_port_program and kpac-port.sh always write this one.
        wanted["kanso_base"] = ("CMakeLists.txt", 1)
    if "kanso.build" in folder.files:
        wanted["kanso_base"] = ("kanso.build", 1)
    for path in metadata_files(folder):
        text = folder.text(path)
        for match in REQUIRES_RE.finditer(text):
            line = source.line_of(text, match.start(1))
            wanted.setdefault(match.group(1), (path, line))
    for name, (path, line) in sorted(wanted.items()):
        if not re.search(r"(?<![\w-])%s(?![\w-])" % re.escape(name), listed):
            yield Finding(8, path, line,
                "it requires %s, which the README does not list" % name)


# B. Nothing is tied to one machine.

# A leading slash after a variable or a name is a path inside something
# else, as in ${CMAKE_CURRENT_SOURCE_DIR}/data/icons.
MACHINE_PATH_RE = re.compile(
    r"(?<![\w.})$*/])/(?:home|users|data|tmp|var/tmp|dev/shm)"
    r"(?=/|[\s\"';)]|$)|\bsandboxes\b|/opt/kanso-gcc-")
OTHER_COMPILER_RE = re.compile(
    r"\bclang(?:\+\+)?-\d+\b|"
    r"(?<![\w)}])/usr/bin/(?:c\+\+|gcc|g\+\+|clang(?:\+\+)?(?![\w-]))|"
    r"\bg(?:cc|\+\+)-(?!13\b)\d+\b")


def check_machine_paths(folder):
    for path in folder.build_files():
        for number, line in enumerate(folder.text(path).splitlines(), 1):
            match = MACHINE_PATH_RE.search(line)
            if match:
                yield Finding(9, path, number,
                    "names a path on one machine: %s" % line.strip()[:80])


def check_compiler(folder):
    if folder.spec in COMPILER_EXCEPTIONS:
        return
    for path in folder.build_files():
        for number, line in enumerate(folder.text(path).splitlines(), 1):
            match = OTHER_COMPILER_RE.search(line)
            if match:
                yield Finding(10, path, number,
                    "names a compiler that is not the SDK's: %s"
                    % match.group(0))


# C. Nothing in git that should not be.

OUTPUT_DIRS = {"build", "obj"}


def check_git_contents(folder):
    reported = set()
    for path in folder.files:
        parts = path.split("/")
        for depth, part in enumerate(parts[:-1], 1):
            directory = "/".join(parts[:depth])
            if part in OUTPUT_DIRS and directory not in reported:
                reported.add(directory)
                yield Finding(11, directory + "/", 1,
                    "a folder of this name is build output")
        base = parts[-1].lower()
        if base.endswith(".kpac"):
            yield Finding(11, path, 1, "a built package")
        elif re.search(r"\.(?:o|so(?:\.\d+)*)$", base):
            yield Finding(11, path, 1, "a built object or library")
        elif re.search(r"\.tar\.\w+$|\.(?:tgz|zip|7z)$", base):
            yield Finding(11, path, 1, "a source archive")
        full = os.path.join(folder.path, path)
        if os.path.islink(full):
            continue
        size = os.path.getsize(full)
        allowed = folder.spec + "/" + path in LARGE_FILE_EXCEPTIONS
        if size > MAX_FILE_BYTES and not allowed:
            yield Finding(11, path, 1,
                "%.1f MB, over the 5 MB limit" % (size / 1048576))


SECRET_NAME_RE = re.compile(r"^(?:.*\.pem|.*\.key|\.env|id_[^.]*(?:\.pub)?)$")
SECRET_TEXT = (
    ("a private key", re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----")),
    ("a GitHub token",
        re.compile(r"\b(?:gh[pousr]_\w{30,}|github_pat_\w{30,})")),
    ("an AWS key", re.compile(r"\bAKIA[0-9A-Z]{16}\b")),
    ("a Google key", re.compile(r"\bAIza[\w-]{35}\b")),
    ("a Slack token", re.compile(r"\bxox[abprs]-[\w-]{10,}")),
    ("an API key", re.compile(r"\bsk-[\w-]{24,}")),
    ("an API key, token or password", re.compile(
        r"(?i)(?:api_?key|api_?hash|secret|token|passwd|password)\w*"
        r"[\"']?\s*[:=]+\s*[\"']?(?=[\w-]*\d)(?=[\w-]*[a-z])[\w-]{24,}")),
)


def check_secrets(folder):
    """The value is never printed: the report goes into git."""
    for path in folder.files:
        if SECRET_NAME_RE.match(os.path.basename(path)):
            yield Finding(12, path, 1, "the file name is that of a secret")
        text = folder.text(path)
        for what, pattern in SECRET_TEXT:
            for match in pattern.finditer(text):
                yield Finding(12, path, source.line_of(text, match.start()),
                    "it looks like %s (not shown)" % what)


# D. It is not a stub.

GAPS = ("What does not work",)
GAPS_OR_NOTES = ("What does not work", "Notes")
MARKER_RE = re.compile(
    r"\b(?:TODO|FIXME|XXX)\b|KANSO-TODO|"
    r"(?i:\bnot implemented\b|\bunimplemented\b|\bstubs?\b)")


def patch_additions(path, text):
    """Added lines of a patch, with the patch file's own line numbers."""
    for number, line in enumerate(text.splitlines(), 1):
        if line.startswith("+") and not line.startswith("+++"):
            yield Added(path, number, line[1:])


def patched_text(text):
    """A patch as text: added lines kept, every other line blank."""
    return "\n".join(line[1:] if line.startswith("+")
        and not line.startswith("+++") else "" for line in text.splitlines())


def kanso_code(folder):
    """(path, text) of the native sources and of what patches add."""
    for path in folder.native_sources():
        yield path, folder.text(path)
    for path in folder.patches():
        yield path, patched_text(folder.text(path))


def check_stub_markers(folder):
    for path, text in kanso_code(folder):
        base = os.path.basename(path)
        for number, line in enumerate(text.splitlines(), 1):
            match = MARKER_RE.search(line)
            if not match or folder.excused(GAPS, base):
                continue
            if folder.excused(GAPS, source.enclosing_function(text, number)):
                continue
            yield Finding(13, path, number, "%s: %s"
                % (match.group(0), line.strip()[:70]))


def check_do_nothing(folder):
    for path, text in kanso_code(folder):
        for name, line in source.do_nothing_functions(text):
            if folder.excused(GAPS, os.path.basename(path), name):
                continue
            yield Finding(14, path, line, "%s() does nothing" % name)


def check_dead_controls(folder):
    if "CMakeLists.txt" not in folder.files:
        return
    texts = [(path, folder.text(path)) for path in folder.native_sources()]
    handled = set()
    values = {}
    names = set()
    for _, text in texts:
        handled |= source.handled_messages(text)
        values.update(source.constant_values(text))
        names |= source.constant_names(text)
    handled_values = {values.get(code, code) for code in handled}
    for path, text in texts:
        for code, line in source.used_messages(text):
            if code in handled or code.startswith("B_"):
                continue
            value = values.get(code, code)
            if value in handled_values or value.startswith("B_"):
                continue
            if not source.looks_constant(code) and code not in names:
                continue
            if folder.excused(GAPS, os.path.basename(path), code):
                continue
            yield Finding(15, path, line, "nothing handles %s" % code)


FORCED_OFF_RE = re.compile(
    r"\bset\s*\(\s*(\w+)\s+(?:OFF|FALSE|0)\s+CACHE\b[^)]*\bFORCE\b|"
    r"-D(\w+)(?::\w+)?=(?:OFF|FALSE|0)\b|(--disable-[\w-]+)")


def check_switched_off(folder):
    for path, text in kanso_code(folder):
        for line in source.disabled_blocks(text):
            name = source.enclosing_function(text, line)
            if not folder.excused(
                    GAPS_OR_NOTES, os.path.basename(path), name):
                yield Finding(16, path, line, "#if 0")
    for path in folder.build_files():
        text = folder.text(path)
        for match in FORCED_OFF_RE.finditer(text):
            option = next(part for part in match.groups() if part)
            short = option.replace("--disable-", "")
            if folder.excused(GAPS_OR_NOTES, option, short):
                continue
            yield Finding(16, path, source.line_of(text, match.start()),
                "%s is switched off" % option)


def check_platform_paths(folder):
    for path, text in kanso_code(folder):
        for line in source.two_path_guards(text):
            yield Finding(17, path, line,
                "a Kanso or Haiku guard keeps two code paths")


# E. It was seen working.

TEST_RECORD = "docs/test-record.txt"
RECORD_KEYS = ("date", "commit", "version", "machine", "result")


def package_version(folder):
    """The version the package metadata gives, or an empty string."""
    if "kanso.build" in folder.files and top_recipes(folder):
        # kpac-port.sh packs the last recipe in name order.
        return top_recipes(folder)[-1][:-len(".recipe")].partition("-")[2]
    for path in metadata_files(folder):
        match = re.search(r"\bPACKAGE_VERSION\s+\"?([\w.~+-]+)|"
            r"^\s*VERSION=(?:\$\{\w+:-)?[\"']?([\w.~+-]+)|^version (\S+)$",
            folder.text(path), re.M)
        if match:
            return next(part for part in match.groups() if part)
    if re.search(r"\bkanso_port_program\s*\(", folder.text("CMakeLists.txt")):
        return "1.0.0"  # kanso_package_program's default
    return ""


def parse_record(text):
    """key: value lines of a test record, with their line numbers."""
    record = {}
    for number, line in enumerate(text.splitlines(), 1):
        match = re.match(r"([a-z]+):\s*(.*?)\s*$", line)
        if match:
            record[match.group(1)] = (match.group(2), number)
    return record


def check_test_record(folder):
    if folder.unfinished:
        return
    if TEST_RECORD not in folder.files:
        yield Finding(18, TEST_RECORD, 1, "there is no test record")
        return
    record = parse_record(folder.text(TEST_RECORD))
    for key in RECORD_KEYS:
        if not record.get(key, ("", 1))[0]:
            yield Finding(18, TEST_RECORD, 1, "'%s:' is missing" % key)
    result, line = record.get("result", ("", 1))
    version, version_line = record.get("version", ("", 1))
    wanted = package_version(folder)
    if not wanted:
        yield Finding(18, TEST_RECORD, version_line,
            "the package metadata gives no version to compare")
    elif version and version != wanted:
        yield Finding(18, TEST_RECORD, version_line,
            "it tested version %s, the package is %s" % (version, wanted))
    if result == "OK":
        if not record.get("screenshot", ("", 1))[0]:
            yield Finding(18, TEST_RECORD, line, "OK without a screenshot")
    elif result and not result.startswith("--version "):
        yield Finding(18, TEST_RECORD, line,
            "the result is neither OK nor --version output")


CHECKS = (
    check_readme, check_status, check_licence, check_entry_point,
    check_recipe, check_patches, check_category, check_dependencies,
    check_machine_paths, check_compiler, check_git_contents, check_secrets,
    check_stub_markers, check_do_nothing, check_dead_controls,
    check_switched_off, check_platform_paths,
)


def check_folder(root, spec, before_test=False):
    folder = Folder(root, spec)
    findings = []
    for check in CHECKS:
        findings.extend(check(folder))
    if not before_test:
        findings.extend(check_test_record(folder))
    return [finding._replace(origin=folder.upstream_of(finding.path))
        for finding in findings]


def check_all(root, folders, before_test):
    """(folder, findings) for each folder, in order, a few at a time."""
    if len(folders) == 1:
        return [(folders[0], check_folder(root, folders[0], before_test))]
    check = functools.partial(check_folder, root, before_test=before_test)
    with multiprocessing.get_context("fork").Pool(PARALLEL) as pool:
        return list(zip(folders, pool.imap(check, folders)))


def all_folders(root):
    found = []
    for category in sorted(os.listdir(root)):
        path = os.path.join(root, category)
        if (category.startswith(".") or category in NOT_CATEGORIES
                or not os.path.isdir(path)):
            continue
        for name in sorted(os.listdir(path)):
            if os.path.isdir(os.path.join(path, name)):
                found.append(category + "/" + name)
    return found


def bad_spec(root, spec):
    """Why a folder argument cannot be used, or an empty string."""
    if not re.fullmatch(r"[A-Za-z0-9_-]+/[A-Za-z0-9_+.-]+", spec) \
            or ".." in spec:
        return "not <Category>/<app>"
    if not os.path.isdir(os.path.join(root, spec)):
        return "no such folder"
    return ""


def places(findings):
    """The findings as report lines, one per rule, file and origin."""
    grouped = collections.OrderedDict()
    for finding in sorted(findings, key=lambda f: (f.rule, f.path, f.line)):
        key = (finding.rule, finding.path, finding.origin)
        grouped.setdefault(key, []).append(str(finding.line))
    for (rule, path, origin), numbers in grouped.items():
        yield "- %d %s: `%s` line %s%s" % (rule, RULE_NAMES[rule], path,
            ", ".join(numbers), " (upstream: %s)" % origin if origin else "")


def write_report(path, results):
    ours = collections.Counter()
    upstream = collections.Counter()
    failing = 0
    rows = []
    where = []
    for spec, findings in results:
        theirs = sum(1 for finding in findings if finding.origin)
        for finding in findings:
            (upstream if finding.origin else ours)[finding.rule] += 1
        failing += bool(findings)
        rows.append("| %s | %s | %d | %d |" % (spec,
            "FAIL" if findings else "PASS", len(findings) - theirs, theirs))
        if findings:
            where += ["", "### " + spec, ""] + list(places(findings))
    lines = [
        "# App folder report", "",
        "Written by `python3 -I App-Store-Scripts-Tools-Packager/app-folder-check.py --all --report`. "
        "Do not edit it.", "",
        "%d folders: %d pass, %d fail. %d findings are ours and %d are in "
        "code from another project." % (len(results), len(results) - failing,
            failing, sum(ours.values()), sum(upstream.values())), "",
        "Upstream means the file came from that project. It may have been "
        "changed here since. Upstream findings still count.", "",
        "## Findings by rule", "", "| Rule | Name | Ours | Upstream |",
        "|---:|---|---:|---:|"]
    lines += ["| %d | %s | %d | %d |" % (rule, name, ours[rule],
        upstream[rule]) for rule, name in RULE_NAMES.items()]
    lines += ["", "## Folders", "",
        "| Folder | Result | Ours | Upstream |", "|---|---|---:|---:|"]
    lines += rows + ["", "## Where they are"] + where
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")


def print_json(root, results):
    """The findings as one JSON object. README.md describes the fields."""
    folders = []
    rows = []
    for spec, findings in results:
        folders.append({"folder": spec, "ok": not findings,
            "version": package_version(Folder(root, spec))})
        rows += [{"folder": spec, "rule": finding.rule,
            "rule_name": RULE_NAMES[finding.rule], "file": finding.path,
            "line": finding.line, "message": finding.reason,
            "upstream": finding.origin} for finding in findings]
    print(json.dumps({"tool": "app-folder-check", "format": 1,
        "ok": not rows, "blocks_signing": False, "folders": folders,
        "findings": rows}))


def print_text(results):
    for spec, findings in results:
        for finding in findings:
            print("FAIL %s %d %s:%d %s%s" % ((spec,) + finding[:4] + (
                " [upstream: %s]" % finding.origin
                if finding.origin else "",)))
        print("FAIL %s (%d findings)" % (spec, len(findings)) if findings
            else "PASS %s" % spec)


def main():
    parser = argparse.ArgumentParser(
        description="Check app source folders against APP_POLICY.md.")
    parser.add_argument("folders", nargs="*", metavar="<Category>/<app>")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--report", metavar="FILE")
    parser.add_argument("--before-test", action="store_true",
        help="leave out rule 18, for the build that will be tested")
    parser.add_argument("--json", action="store_true",
        help="print one JSON object instead of lines")
    options = parser.parse_args()
    if options.all == bool(options.folders):
        parser.error("give either folders or --all")
    if options.report and not options.all:
        parser.error("--report needs --all")
    root = os.path.abspath(
        os.environ.get("KANSO_APP_STORE_DIR") or os.path.dirname(TOOLS))
    folders = [spec.rstrip("/") for spec in options.folders]
    for spec in folders:
        problem = bad_spec(root, spec)
        if problem:
            parser.error("%s: %s" % (spec, problem))
    results = check_all(
        root, folders or all_folders(root), options.before_test)
    if options.json:
        print_json(root, results)
    else:
        print_text(results)
    if options.report:
        write_report(options.report, results)
    return 1 if any(findings for _, findings in results) else 0


if __name__ == "__main__":
    sys.exit(main())
