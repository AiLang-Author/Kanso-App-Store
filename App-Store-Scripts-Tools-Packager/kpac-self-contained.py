#!/usr/bin/env python3
"""Make a staged app package find its own libraries.

usage: App-Store-Scripts-Tools-Packager/kpac-self-contained.py STAGE [--base ROOT] [--check]
       [--requires "NAME ..."] [--package NAME] [--json]

For every ELF file under STAGE, each NEEDED library is looked up in the
package first. RUNPATH becomes $ORIGIN plus the $ORIGIN-relative folders
that hold those libraries, so the package loads with no LD_LIBRARY_PATH
and no path from the build machine. A NEEDED name the package does not
ship must be in the base system (ROOT, default $KANSO_TARGET, then
~/kanso-br/target: lib, lib64, usr/lib). Anything else is reported and the exit code is 1.

--requires lists what the package's metadata requires. A NEEDED library
that is neither in the package nor in the base system is accepted only
when "so:<library>" is in that list, because the installer then has to
fetch the package that provides it. The file's RUNPATH must name the
library folder of a required package, /usr/lib/kanso/lib/<name>/lib, and
no other package's folder is accepted.

--check changes nothing: it reports files whose RUNPATH escapes the
package (a path that does not exist in the package), package libraries a
file needs but its RUNPATH does not reach, base libraries that lack a
symbol version a file needs (GLIBCXX_3.4.33 from GCC 13's libstdc++),
NEEDED names nothing provides, and ELF files built by a compiler other
than the Kanso GCC major version (13 for 2027: the toolchain, read from
$KANSO_CC, default ~/kanso-br/host/bin/x86_64-buildroot-linux-gnu-gcc).
Any GCC of that major version passes; clang and other GCC versions do not.
A stripped file with no .comment is judged by its symbol versions alone.

--package names the package, for the one exception to the compiler rule:
Chromium builds only with the clang it brings. In the package "chromium",
files below usr/lib/kanso/chromium/ may come from that clang, and may hold
the GCC 12.3.0 start files its build links. Every other check still applies
to them, and the exception helps no other package, folder or compiler.

--json, with --check, prints one JSON object instead, described in README.md.

Needs patchelf (default ~/kanso-br/host/bin/patchelf, or $PATCHELF) and
readelf.
"""
import json
import os
import subprocess
import sys

BASE_DIRS = ("lib", "lib64", "usr/lib")
SHARED = "/usr/lib/kanso/lib/%s/lib"


def is_elf(path):
    try:
        with open(path, "rb") as f:
            return f.read(4) == b"\x7fELF"
    except OSError:
        return False


def dynamic(path):
    """NEEDED names and RUNPATH entries of one ELF file."""
    out = subprocess.run(["readelf", "-d", path], capture_output=True,
                         text=True).stdout
    needed, runpath = [], []
    for line in out.splitlines():
        if "(NEEDED)" in line:
            needed.append(line.split("[", 1)[1].rstrip("]"))
        elif "(RUNPATH)" in line or "(RPATH)" in line:
            runpath = line.split("[", 1)[1].rstrip("]").split(":")
    return needed, runpath


def library_names(stage):
    """Library file name -> folders in the package that hold it."""
    names = {}
    for top, _dirs, files in os.walk(stage):
        for name in files:
            if ".so" not in name:
                continue
            full = os.path.join(top, name)
            if os.path.islink(full) or is_elf(full):
                names.setdefault(name, set()).add(top)
    return names


def version_needs(path):
    """Library name -> version names this file needs from it (readelf -V)."""
    out = subprocess.run(["readelf", "-V", "-W", path], capture_output=True,
                         text=True).stdout
    needs, current, inside = {}, None, False
    for line in out.splitlines():
        if line.startswith("Version needs section"):
            inside = True
            continue
        if inside and line.startswith("Version") and "needs" not in line:
            inside = False
        if not inside:
            continue
        if "File:" in line:
            current = line.split("File:", 1)[1].split()[0]
            needs.setdefault(current, set())
        elif "Name:" in line and current is not None:
            needs[current].add(line.split("Name:", 1)[1].split()[0])
    return needs


_DEFINED = {}


def version_defs(path):
    """Version names a library defines (readelf -V), cached."""
    if path not in _DEFINED:
        out = subprocess.run(["readelf", "-V", "-W", path], capture_output=True,
                             text=True).stdout
        names, inside = set(), False
        for line in out.splitlines():
            if line.startswith("Version definition section"):
                inside = True
                continue
            if inside and line.startswith("Version"):
                inside = False
            if inside and "Name:" in line:
                names.add(line.split("Name:", 1)[1].split()[0])
        _DEFINED[path] = names
    return _DEFINED[path]


def compilers(path):
    """Compiler lines of one ELF file's .comment section."""
    out = subprocess.run(["readelf", "-p", ".comment", path],
                         capture_output=True, text=True).stdout
    found = set()
    for line in out.splitlines():
        if "]" not in line:
            continue
        text = line.split("]", 1)[1].strip()
        if text.startswith("GCC:") or "clang" in text:
            found.add(text)
    return found


def gcc_major(line):
    """13 from 'GCC: (Buildroot 2024.02) 13.2.0'; None for other compilers."""
    if not line.startswith("GCC:"):
        return None
    import re
    found = re.search(r"(\d+)\.\d+(?:\.\d+)?", line.rsplit(")", 1)[-1])
    return found.group(1) if found else None


# Package -> the folder and the compiler lines it may have besides our GCC.
COMPILER_EXCEPTIONS = {
    "chromium": ("usr/lib/kanso/chromium/", (
        r"(?:Chromium )?clang version \S+ \(https://chromium\.googlesource\.com/"
        r"a/external/github\.com/llvm/llvm-project [0-9a-f]{40}\)",
        r"GCC: \(Buildroot 2024\.02\) 12\.3\.0",
    )),
}


def compiler_allowed(package, rel, line):
    """True when this package may ship this file from this compiler."""
    import re
    folder, allowed = COMPILER_EXCEPTIONS.get(package, (None, ()))
    return folder is not None and rel.startswith(folder) \
        and any(re.fullmatch(each, line) for each in allowed)


def toolchain_compiler(cc):
    """The .comment line the Kanso toolchain writes: compile an empty unit."""
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        obj = os.path.join(tmp, "probe.o")
        made = subprocess.run([cc, "-c", "-x", "c", "-", "-o", obj],
                              input="int kpac_probe;\n", text=True,
                              capture_output=True)
        if made.returncode != 0:
            return None
        lines = sorted(c for c in compilers(obj) if c.startswith("GCC:"))
    return lines[0] if lines else None


def base_path(root, name):
    for sub in BASE_DIRS:
        full = os.path.join(root, sub, name)
        if os.path.exists(full):
            return os.path.realpath(full)
    return None


def base_names(root):
    found = set()
    for sub in BASE_DIRS:
        top = os.path.join(root, sub)
        if os.path.isdir(top):
            found.update(os.listdir(top))
    return found


def wanted_runpath(path, needed, names, base, shared):
    here = os.path.dirname(path)
    entries = ["$ORIGIN"]
    for lib in needed:
        for folder in sorted(names.get(lib, ())):
            rel = os.path.relpath(folder, here)
            entry = "$ORIGIN" if rel == "." else "$ORIGIN/" + rel
            if entry not in entries:
                entries.append(entry)
    if any(lib not in names and lib not in base for lib in needed):
        entries.extend(shared)
    return entries


def expand(entry, path, stage):
    if entry.startswith("$ORIGIN"):
        return os.path.normpath(os.path.dirname(path) + entry[7:])
    return os.path.normpath(os.path.join(stage, entry.lstrip("/")))


def print_findings(found, as_json):
    if as_json:
        rows = [{"kind": kind, "file": rel, "message": text}
                for kind, rel, text in found]
        print(json.dumps({"tool": "kpac-self-contained", "format": 1,
            "ok": not rows, "blocks_signing": True, "findings": rows}))
        return
    for kind, rel, text in found:
        print("%-8s %s %s" % (kind, rel, text))


def main(argv):
    if len(argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    stage = os.path.abspath(argv[1])
    if not os.path.isdir(stage):
        # A misplaced option here used to check nothing and report success.
        print("no such folder: %s" % argv[1], file=sys.stderr)
        return 2
    root = os.environ.get(
        "KANSO_TARGET", os.path.expanduser("~/kanso-br/target"))
    check = "--check" in argv
    as_json = "--json" in argv
    if as_json and not check:
        print("--json needs --check", file=sys.stderr)
        return 2
    if "--base" in argv:
        root = argv[argv.index("--base") + 1]
    patchelf = os.environ.get("PATCHELF",
                              os.path.expanduser("~/kanso-br/host/bin/patchelf"))
    package = argv[argv.index("--package") + 1] if "--package" in argv else ""
    requires = set()
    if "--requires" in argv:
        requires = set(argv[argv.index("--requires") + 1].split())
    # Folders of the library packages this package requires by name.
    shared = [SHARED % name for name in sorted(requires)
              if not name.startswith("so:") and name != "kanso_base"]
    names = library_names(stage)
    base = base_names(root)
    cc = os.environ.get("KANSO_CC", os.path.expanduser(
        "~/kanso-br/host/bin/x86_64-buildroot-linux-gnu-gcc"))
    toolchain = toolchain_compiler(cc) if check else None
    if check and toolchain is None:
        print("cannot run the Kanso toolchain %s" % cc, file=sys.stderr)
        return 2
    found = []
    changed = 0
    for top, _dirs, files in os.walk(stage):
        for name in files:
            path = os.path.join(top, name)
            if os.path.islink(path) or not is_elf(path):
                continue
            needed, runpath = dynamic(path)
            rel = os.path.relpath(path, stage)
            for lib in needed:
                if lib not in names and lib not in base \
                        and "so:" + lib not in requires:
                    found.append(("missing", rel, "needs %s" % lib))
            if check:
                major = gcc_major(toolchain)
                for other in sorted(compilers(path)):
                    if gcc_major(other) != major \
                            and not compiler_allowed(package, rel, other):
                        found.append(("compiler", rel, "built by %s, not GCC %s"
                                      % (other, major)))
                reach = set()
                has_shared = False
                for entry in runpath:
                    if not entry:
                        continue
                    if entry in shared:
                        has_shared = True
                        continue
                    target = expand(entry, path, stage)
                    if not target.startswith(stage) or not os.path.isdir(target):
                        found.append(("escapes", rel, "RUNPATH %s" % entry))
                    else:
                        reach.add(target)
                from_base = []
                for lib in needed:
                    if lib in names and reach & names[lib]:
                        continue
                    if lib in base:
                        from_base.append(lib)
                    elif lib in names:
                        found.append(("unreached", rel, "needs %s" % lib))
                    elif "so:" + lib in requires and not has_shared:
                        found.append(("unreached", rel, "needs %s, and its "
                            "RUNPATH names no required package" % lib))
                # A base library must define every version asked of it
                # (GLIBCXX_3.4.33 from a GCC 13 libstdc++ fails at load).
                if from_base:
                    needs = version_needs(path)
                    for lib in from_base:
                        lib_path = base_path(root, lib)
                        if lib_path is None:
                            continue
                        lacking = needs.get(lib, set()) - version_defs(lib_path)
                        if lacking:
                            found.append(("version", rel, "needs %s from base %s"
                                          % (" ".join(sorted(lacking)), lib)))
                continue
            if not needed:
                continue
            want = wanted_runpath(path, needed, names, base, shared)
            if want != runpath:
                subprocess.run([patchelf, "--set-rpath", ":".join(want), path],
                               check=True)
                changed += 1
    print_findings(found, as_json)
    if not check:
        print("RUNPATH set on %d files" % changed)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
