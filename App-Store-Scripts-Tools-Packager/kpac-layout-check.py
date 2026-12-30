#!/usr/bin/env python3
# Fail a package that cannot be installed as built.
#
# 1. An ELF RUNPATH (or RPATH, when RUNPATH is absent) may only name
#    $ORIGIN/... or /usr/lib/kanso/lib/<package>/lib. A path under /home,
#    /data, /tmp, or a sandbox is the build machine.
# 2. A versioned library (libQt6Core.so.6.10.3) needs its SONAME symlink
#    as its own member. A symlink whose target is not in the package is
#    missing.
# 3. A launcher path (LD_PRELOAD, QT_PLUGIN_PATH, the program it execs,
#    and any other /usr or /lib path it names) must be a member of this
#    package, of a package it requires, or of the base system.
#
# usage: kpac-layout-check.py [--json] [--base-root DIR] <file.kpac | directory> [...]
# --json prints one JSON object instead, described in README.md.
# KANSO_TARGET is the base root when --base-root is omitted.

import json
import os
import shutil
import re
import subprocess
import sys
import tempfile

KPAC = os.environ.get("KPAC", "")
if not KPAC:
    for candidate in (
            "/usr/local/bin/kpac",
            os.path.join(os.environ.get("KANSO_OS_DIR", os.path.expanduser("~/kanso-wt/main")),
                "build/src/kanso/tools/kpac/kpac")):
        if os.path.isfile(candidate) and os.access(candidate, os.X_OK):
            KPAC = candidate
            break
if not KPAC:
    sys.exit("kpac-layout-check: kpac is required")

READELF = os.environ.get("READELF", "/usr/bin/readelf")
BASE_ROOT = os.environ.get(
    "KANSO_TARGET", os.path.expanduser("~/kanso-br/target"))

NEEDED_RE = re.compile(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]")
RUN_RE = re.compile(r"\(RUNPATH\)\s+Library runpath: \[([^\]]*)\]")
RPATH_RE = re.compile(r"\(RPATH\)\s+Library rpath: \[([^\]]*)\]")
SONAME_RE = re.compile(r"\(SONAME\)\s+Library soname: \[([^\]]+)\]")
VERSIONED_SO = re.compile(r"^lib.+\.so\.\d+\.\d+")
LINKER = {
    "/lib64/ld-linux-x86-64.so.2",
    "/lib/ld-linux-x86-64.so.2",
}


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def info_lines(path):
    proc = run([KPAC, "info", path])
    if proc.returncode != 0:
        sys.exit("kpac-layout-check: info failed for %s\n%s" % (path, proc.stderr))
    return proc.stdout.splitlines()


def list_lines(path):
    proc = run([KPAC, "list", path])
    if proc.returncode != 0:
        sys.exit("kpac-layout-check: list failed for %s\n%s" % (path, proc.stderr))
    return proc.stdout.splitlines()


def parse_header(lines):
    name = None
    version = None
    requires = set()
    for line in lines:
        fields = line.split("\t")
        if fields[0] == "kpac" and len(fields) >= 4:
            name = fields[2]
            version = fields[3]
            continue
        if len(fields) >= 2 and fields[0] == "requires":
            requires.add(fields[1])
    if not name:
        sys.exit("kpac-layout-check: no package name")
    return name, version, requires


def parse_members(lines):
    files = {}
    links = {}
    dirs = set()
    for line in lines:
        fields = line.split("\t")
        if len(fields) < 6 or fields[0] != "member":
            continue
        kind = fields[1]
        path = fields[5]
        if kind == "dir":
            dirs.add(path)
        elif kind == "file":
            try:
                size = int(fields[3])
            except ValueError:
                size = 0
            files[path] = size
        elif kind == "symlink" and len(fields) >= 7:
            links[path] = fields[6]
    return files, links, dirs


def norm(path):
    parts = []
    for piece in path.split("/"):
        if piece == "" or piece == ".":
            continue
        if piece == "..":
            if parts:
                parts.pop()
            continue
        parts.append(piece)
    return "/".join(parts)


def resolve_link(path, target):
    if target.startswith("/"):
        return norm(target)
    return norm(os.path.dirname(path) + "/" + target)


def follow(path, links, files, hops=8):
    seen = set()
    cur = path
    while cur in links:
        if cur in seen or hops <= 0:
            return None
        seen.add(cur)
        hops -= 1
        cur = resolve_link(cur, links[cur])
    if cur in files:
        return cur
    return None


def forbidden(entry):
    text = entry.replace("${ORIGIN}", "").replace("$ORIGIN", "")
    markers = ("/home", "/data", "/tmp", "sandbox")
    return any(marker in text for marker in markers)


def origin_ok(entry):
    for token in ("${ORIGIN}", "$ORIGIN"):
        if entry == token:
            return True
        prefix = token + "/"
        if entry.startswith(prefix):
            rest = entry[len(prefix):]
            return rest != "" and not rest.startswith("/") and "$" not in rest
    return False


def libdir_ok(entry):
    prefix = "/usr/lib/kanso/lib/"
    if not entry.startswith(prefix):
        return False
    parts = entry[len(prefix):].split("/")
    return (len(parts) == 2 and parts[0] not in ("", ".", "..")
            and parts[1] == "lib")


def runpath_problems(rel, search):
    problems = []
    if search is None:
        return problems
    for entry in search.split(":"):
        if entry == "":
            continue
        if forbidden(entry) or not (origin_ok(entry) or libdir_ok(entry)):
            problems.append(
                "rule 1: %s RUNPATH entry %s" % (rel, entry))
    return problems


def dynamic(blob):
    proc = run([READELF, "-d", blob])
    if proc.returncode != 0:
        return None
    runpath = None
    rpath = None
    soname = None
    for line in proc.stdout.splitlines():
        match = RUN_RE.search(line)
        if match:
            runpath = match.group(1)
            continue
        match = RPATH_RE.search(line)
        if match:
            rpath = match.group(1)
            continue
        match = SONAME_RE.search(line)
        if match:
            soname = match.group(1)
    search = runpath if runpath is not None else rpath
    return search, soname


def is_elf(path):
    try:
        with open(path, "rb") as fh:
            return fh.read(4) == b"\x7fELF"
    except OSError:
        return False


def extract(archive, member, dest):
    proc = run([KPAC, "extract", "--member", member, "--output", dest, archive])
    if proc.returncode != 0:
        sys.exit("kpac-layout-check: extract %s %s failed\n%s"
                 % (archive, member, proc.stderr))


# Text, image, and config suffixes. An ELF library or launcher does not use them.
SKIP_EXT = {
    ".ui", ".xml", ".xcu", ".xcs", ".rdb", ".properties", ".txt", ".html",
    ".css", ".po", ".mo", ".png", ".gif", ".jpg", ".jpeg", ".svg", ".icu",
    ".ttf", ".otf", ".pfb", ".afm", ".dic", ".dat", ".pdf", ".zip", ".xba",
    ".xdl", ".xhp", ".xlg", ".xlb", ".xlc", ".xcd", ".xhp", ".desktop",
    ".cfg", ".ini", ".json", ".xsd", ".dtd", ".ent", ".list", ".utf8",
}


def maybe_elf(rel):
    base = os.path.basename(rel)
    if ".so" in base or rel.startswith("usr/bin/"):
        return True
    ext = os.path.splitext(base)[1].lower()
    return ext not in SKIP_EXT


def extract_tree(archive, dest):
    os.makedirs(dest, exist_ok=True)
    proc = run([KPAC, "extract", "--dest", dest, archive])
    return proc.returncode == 0


def member_ships(rel, files, links, dirs):
    rel = norm(rel)
    if rel in files or rel in links or rel in dirs:
        return True
    prefix = rel + "/"
    if any(path.startswith(prefix) for path in files):
        return True
    if any(path.startswith(prefix) for path in links):
        return True
    if any(path.startswith(prefix) for path in dirs):
        return True
    return False


def base_ships(path):
    if not BASE_ROOT:
        return False
    full = os.path.join(BASE_ROOT, path.lstrip("/"))
    return os.path.lexists(full)


def launcher_paths(blob_path, script):
    if script:
        with open(blob_path, "r", errors="replace") as fh:
            text = fh.read().splitlines()
    else:
        proc = run(["strings", "-a", "-n", "4", blob_path])
        text = proc.stdout.splitlines()
    found = []
    for line in text:
        line = line.strip()
        pieces = line.split(":") if line.startswith("/") else [line]
        for piece in pieces:
            if piece in LINKER:
                continue
            if piece.startswith("/usr/") or piece.startswith("/lib/") or piece.startswith("/lib64/"):
                found.append(piece)
            elif (piece.startswith("/home") or piece.startswith("/data")
                    or "sandbox" in piece):
                found.append(piece)
    return found


def package_problems(archive, others):
    name, version, requires = parse_header(info_lines(archive))
    files, links, dirs = parse_members(list_lines(archive))
    label = "%s %s" % (name, version)
    problems = []

    visible_files = dict(files)
    visible_links = dict(links)
    visible_dirs = set(dirs)
    for req in requires:
        other = others.get(req)
        if not other:
            continue
        visible_files.update(other[0])
        visible_links.update(other[1])
        visible_dirs.update(other[2])

    work = tempfile.mkdtemp(prefix="kpac-layout-")
    tree = os.path.join(work, "tree")
    try:
        # One tree extract. Per-member extract of a large archive reads the
        # whole archive once per file. If the tree extract cannot store a
        # package attribute, extract the members that can be ELF.
        if not extract_tree(archive, tree):
            shutil.rmtree(tree, ignore_errors=True)
            os.makedirs(tree)
            print("layout fallback: %s" % label, file=sys.stderr, flush=True)
            for rel in sorted(files):
                if not maybe_elf(rel):
                    continue
                dest = os.path.join(tree, rel)
                parent = os.path.dirname(dest)
                if parent:
                    os.makedirs(parent, exist_ok=True)
                extract(archive, rel, dest)

        for rel in sorted(files):
            dest = os.path.join(tree, rel)
            if os.path.islink(dest) or not os.path.isfile(dest):
                continue
            if not is_elf(dest):
                continue
            found = dynamic(dest)
            if found is None:
                continue
            search, soname = found
            for item in runpath_problems(rel, search):
                problems.append(item)
            base = os.path.basename(rel)
            if VERSIONED_SO.match(base) and soname:
                link_path = os.path.dirname(rel)
                if link_path:
                    link_path = link_path + "/" + soname
                else:
                    link_path = soname
                target = links.get(link_path)
                resolved = follow(link_path, links, files) if target else None
                if resolved != rel:
                    problems.append(
                        "rule 2: %s has no SONAME symlink %s" % (rel, soname))

        for rel, target in sorted(links.items()):
            if follow(rel, links, files) is None:
                problems.append("rule 2: symlink %s -> %s does not resolve" % (rel, target))

        for rel, size in sorted(files.items()):
            if not rel.startswith("usr/bin/") or size > 2 * 1024 * 1024:
                continue
            dest = os.path.join(tree, rel)
            if not os.path.isfile(dest):
                parent = os.path.dirname(dest)
                if parent:
                    os.makedirs(parent, exist_ok=True)
                extract(archive, rel, dest)
            script = False
            with open(dest, "rb") as fh:
                script = fh.read(2) == b"#!"
            if os.path.islink(dest):
                continue
            if not script and not is_elf(dest):
                continue
            for path in launcher_paths(dest, script):
                rel_path = path.lstrip("/")
                shipped = member_ships(rel_path, visible_files, visible_links, visible_dirs)
                if not shipped and "kanso_base" in requires and base_ships(path):
                    shipped = True
                if not shipped:
                    problems.append(
                        "rule 3: launcher %s path %s is not shipped" % (rel, path))
    finally:
        shutil.rmtree(work, ignore_errors=True)

    return name, version, problems


def print_text(name, version, problems):
    label = "%s %s" % (name, version)
    for item in problems:
        print("layout fail: %s %s" % (label, item))
    if not problems:
        print("layout ok: %s" % label)


def print_json(results):
    rows = []
    for name, version, problems in results:
        for item in problems:
            # Every problem starts with "rule N: ".
            rule, text = item.split(": ", 1)
            rows.append({"package": name, "version": version,
                "rule": int(rule.split()[1]), "message": text})
    print(json.dumps({"tool": "kpac-layout-check", "format": 1,
        "ok": not rows, "blocks_signing": False, "findings": rows}))


def archives_of(arg):
    if os.path.isdir(arg):
        names = sorted(
            name for name in os.listdir(arg)
            if name.endswith(".kpac") and os.path.isfile(os.path.join(arg, name)))
        return [os.path.join(arg, name) for name in names]
    return [arg]


def main(argv):
    global BASE_ROOT
    as_json = "--json" in argv
    argv = [arg for arg in argv if arg != "--json"]
    args = []
    i = 0
    while i < len(argv):
        if argv[i] == "--base-root":
            i += 1
            if i >= len(argv):
                sys.exit("kpac-layout-check: --base-root needs a directory")
            BASE_ROOT = argv[i]
        else:
            args.append(argv[i])
        i += 1
    if not args:
        sys.exit("usage: kpac-layout-check.py [--json] [--base-root DIR] <file.kpac | directory> [...]")
    paths = []
    for arg in args:
        paths.extend(archives_of(arg))
    if not paths:
        sys.exit("kpac-layout-check: no packages")
    # Requires can see the other packages in this run.
    index = {}
    for path in paths:
        name, _version, _requires = parse_header(info_lines(path))
        index[name] = parse_members(list_lines(path))
    results = []
    for path in paths:
        # A package does not satisfy its own require of a different name,
        # and it already sees its own members.
        others = {key: value for key, value in index.items() if key != parse_header(info_lines(path))[0]}
        results.append(package_problems(path, others))
        if not as_json:
            print_text(*results[-1])
    if as_json:
        print_json(results)
    if any(problems for _name, _version, problems in results):
        sys.exit(1)


if __name__ == "__main__":
    main(sys.argv[1:])
