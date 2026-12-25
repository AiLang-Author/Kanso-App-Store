#!/usr/bin/env python3
# Repack one Qt app onto the shared Qt packages.
#
# Drops every bundled file whose name or DT_SONAME a library package
# provides, and the Qt plug-ins and libbglstub.so by filename. Remaining
# ELF files get a RUNPATH of $ORIGIN for a library this package still
# carries, and /usr/lib/kanso/lib/<package>/lib for one it does not.
# An ELF that needs a libstdc++ or libgcc symbol the base image does not
# define was built with a newer compiler and is refused. Nothing is signed.
#
# usage: kpac-share-qt.py <in.kpac> <out.kpac> <version> [--launcher SRC.c]

import os
import re
import shutil
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
KPAC = os.environ.get("KPAC", "/usr/local/bin/kpac")
PATCHELF = os.environ.get(
    "PATCHELF", os.path.expanduser("~/kanso-br/host/bin/patchelf"))
LIBDIR = os.environ.get(
    "KANSO_LIB_OUT",
    os.path.expanduser("~/kanso-kpac-out/repack-2026.4/lib"))
BASE = os.environ.get(
    "KANSO_BASE_PROVIDES",
    os.path.expanduser("~/kanso-br/images/base-provides-2026.4.txt"))
TARGET = os.environ.get(
    "KANSO_TARGET", os.path.expanduser("~/kanso-br/target"))
READELF = "/usr/bin/readelf"

# Plug-ins have no SONAME, so the library list does not name them.
DROP_FILES = {
    "libqhaiku.so",
    "libqhaikustyle.so",
    "libqgif.so",
    "libqico.so",
    "libqjpeg.so",
    "libqsqlite.so",
    "libqopensslbackend.so",
    "libqcertonlybackend.so",
    "libqwebp.so",
    "libqsvg.so",
    "libqsvgicon.so",
    "libbglstub.so",
}

SONAME_RE = re.compile(r"\(SONAME\)\s+Library soname: \[([^\]]+)\]")
NEEDED_RE = re.compile(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]")
RUN_RE = re.compile(r"\(RUNPATH\)\s+Library runpath: \[([^\]]*)\]")
RPATH_RE = re.compile(r"\(RPATH\)\s+Library rpath: \[([^\]]*)\]")
FILE_RE = re.compile(r"File:\s+(\S+)")
VER_RE = re.compile(r"Name:\s+(\S+)")
RUNTIME_LIBS = ("libstdc++.so.6", "libgcc_s.so.1")


def run(cmd):
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        sys.stderr.write(proc.stdout)
        sys.stderr.write(proc.stderr)
        sys.exit("kpac-share-qt: command failed: %s" % " ".join(cmd[:6]))
    return proc


def norm(path):
    parts = []
    for piece in path.split("/"):
        if piece in ("", "."):
            continue
        if piece == "..":
            if parts:
                parts.pop()
            continue
        parts.append(piece)
    return "/".join(parts)


def is_elf(path):
    try:
        with open(path, "rb") as fh:
            return fh.read(4) == b"\x7fELF"
    except OSError:
        return False


def dynamic(path):
    proc = subprocess.run([READELF, "-d", path], capture_output=True, text=True)
    if proc.returncode != 0:
        return None
    needed = []
    soname = None
    runpath = None
    rpath = None
    for line in proc.stdout.splitlines():
        match = NEEDED_RE.search(line)
        if match:
            needed.append(match.group(1))
            continue
        match = SONAME_RE.search(line)
        if match:
            soname = match.group(1)
            continue
        match = RUN_RE.search(line)
        if match:
            runpath = match.group(1)
            continue
        match = RPATH_RE.search(line)
        if match:
            rpath = match.group(1)
    return needed, soname, runpath, rpath


def version_section(path, want_need):
    proc = subprocess.run([READELF, "-V", path], capture_output=True, text=True)
    if proc.returncode != 0:
        return None
    found = []
    defs = set()
    in_need = False
    in_def = False
    current = None
    for line in proc.stdout.splitlines():
        if "Version needs section" in line:
            in_need = True
            in_def = False
            current = None
            continue
        if "Version definition section" in line:
            in_def = True
            in_need = False
            continue
        if want_need and in_need and "File:" in line:
            match = FILE_RE.search(line)
            current = match.group(1) if match else None
            continue
        if "Name:" not in line:
            continue
        match = VER_RE.search(line)
        if not match:
            continue
        if want_need and in_need and current:
            found.append((current, match.group(1)))
        if not want_need and in_def:
            defs.add(match.group(1))
    return found if want_need else defs


def repo_map():
    # SONAME -> absolute directory the loader searches.
    found = {}
    owners = {}
    for name in sorted(os.listdir(LIBDIR)):
        if not name.endswith(".kpac"):
            continue
        path = os.path.join(LIBDIR, name)
        proc = run([KPAC, "info", path])
        pkg = None
        provides = []
        for line in proc.stdout.splitlines():
            fields = line.split("\t")
            if fields[0] == "kpac" and len(fields) >= 3:
                pkg = fields[2]
            elif len(fields) >= 2 and fields[0] == "provides" and fields[1].startswith("so:"):
                provides.append(fields[1][3:])
        if not pkg:
            sys.exit("kpac-share-qt: no name in %s" % name)
        directory = "/usr/lib/kanso/lib/%s/lib" % pkg
        for soname in provides:
            if soname in found and found[soname] != directory:
                sys.exit("kpac-share-qt: %s is in two packages" % soname)
            found[soname] = directory
            owners[soname] = pkg
    if "libQt6Core.so.6" not in found:
        sys.exit("kpac-share-qt: qt6-base is not in %s" % LIBDIR)
    return found, owners


def header_of(archive):
    proc = run([KPAC, "info", archive])
    name = version = summary = None
    applets = []
    origin = []
    for line in proc.stdout.splitlines():
        fields = line.split("\t")
        if fields[0] == "kpac" and len(fields) >= 6:
            name = fields[2]
            version = fields[3]
            summary = fields[5]
        elif fields[0] == "applet" and len(fields) >= 4:
            applets.append(fields[1:])
        elif (len(fields) == 5 and fields[0] == "attr"
                and fields[2].startswith("KANSO:origin_")):
            # The repacked package still comes from the same app folder.
            origin.append(fields[1:4] + [fields[4].encode().hex()])
    if not name or not summary:
        sys.exit("kpac-share-qt: %s has no name" % archive)
    return name, version, summary, applets, origin


def extract_tree(archive, stage):
    if os.path.isdir(stage):
        shutil.rmtree(stage)
    os.makedirs(stage)
    run([KPAC, "extract", "--dest", stage, archive])


def walk(stage):
    found = []
    for dirpath, dirnames, filenames in os.walk(stage):
        for name in filenames:
            found.append(os.path.join(dirpath, name))
    return found


def drop_shared(stage, sonames):
    removed = []
    for path in walk(stage):
        if os.path.islink(path):
            name = os.path.basename(path)
            if name in sonames or name in DROP_FILES:
                os.remove(path)
                removed.append(os.path.relpath(path, stage))
            continue
        if not os.path.isfile(path):
            continue
        name = os.path.basename(path)
        soname = None
        if is_elf(path):
            dyn = dynamic(path)
            if dyn:
                soname = dyn[1]
        if name in sonames or name in DROP_FILES or (soname and soname in sonames):
            os.remove(path)
            removed.append(os.path.relpath(path, stage))
    return removed


def resolve_in_stage(path, stage):
    seen = set()
    cur = path
    hops = 0
    while os.path.islink(cur):
        if cur in seen or hops >= 8:
            return None
        seen.add(cur)
        hops += 1
        target = os.readlink(cur)
        if os.path.isabs(target):
            cur = os.path.join(stage, target.lstrip("/"))
        else:
            cur = os.path.join(os.path.dirname(cur), target)
    if os.path.isfile(cur):
        return cur
    return None


def drop_dangling(stage):
    removed = []
    changed = True
    while changed:
        changed = False
        for path in walk(stage):
            if not os.path.islink(path):
                continue
            if resolve_in_stage(path, stage) is None:
                os.remove(path)
                removed.append(os.path.relpath(path, stage))
                changed = True
    return removed


def index_names(stage):
    # basename and DT_SONAME -> the regular file the loader would open.
    # A SONAME symlink counts under its own name.
    found = {}

    def add(name, path):
        found.setdefault(name, []).append(path)

    for path in walk(stage):
        if os.path.islink(path):
            target = resolve_in_stage(path, stage)
            if target:
                add(os.path.basename(path), target)
            continue
        if not os.path.isfile(path):
            continue
        add(os.path.basename(path), path)
        if not is_elf(path):
            continue
        dyn = dynamic(path)
        if dyn and dyn[1]:
            add(dyn[1], path)
    return found


def origin_of(elf_dir, lib_path):
    rel = os.path.relpath(os.path.dirname(lib_path), elf_dir).replace(os.sep, "/")
    if rel == ".":
        return "$ORIGIN"
    return "$ORIGIN/" + rel


def closest(paths, elf_dir):
    best = None
    best_key = None
    for path in paths:
        rel = os.path.relpath(os.path.dirname(path), elf_dir)
        key = (rel.count(".."), len(rel))
        if best is None or key < best_key:
            best = path
            best_key = key
    return best


def base_runtime_defs():
    defs = {}
    for soname, rel in (
            ("libstdc++.so.6", "usr/lib/libstdc++.so.6"),
            ("libgcc_s.so.1", "lib/libgcc_s.so.1")):
        path = os.path.join(TARGET, rel)
        if not os.path.exists(path):
            sys.exit("kpac-share-qt: base runtime missing %s" % path)
        got = version_section(path, False)
        if got is None:
            sys.exit("kpac-share-qt: readelf -V failed on %s" % path)
        defs[soname] = got
    return defs


def needs_newer_gcc(path, base_defs):
    needs = version_section(path, True)
    if needs is None:
        sys.exit("kpac-share-qt: readelf -V failed on %s" % path)
    for lib, ver in needs:
        if lib in RUNTIME_LIBS and ver not in base_defs[lib]:
            return True
    return False


def load_base():
    found = set()
    with open(BASE) as fh:
        for line in fh:
            line = line.strip()
            if line.startswith("so:"):
                found.add(line[3:])
    return found


def rpath_for(path, needed, names, sonames, base_names):
    elf_dir = os.path.dirname(path)
    parts = []
    seen = set()

    def add(entry):
        if entry and entry not in seen:
            seen.add(entry)
            parts.append(entry)

    for name in needed:
        hits = [item for item in names.get(name, []) if os.path.isfile(item)]
        if not hits:
            continue
        add(origin_of(elf_dir, closest(hits, elf_dir)))
    for name in needed:
        if names.get(name):
            continue
        # The base image supplies this SONAME.
        if name in base_names:
            continue
        directory = sonames.get(name)
        if directory:
            add(directory)
    return ":".join(parts)


def retarget(stage, sonames, base_defs, base_names):
    names = index_names(stage)
    changed = 0
    for path in walk(stage):
        if os.path.islink(path) or not is_elf(path):
            continue
        dyn = dynamic(path)
        if dyn is None:
            continue
        needed, _soname, runpath, rpath = dyn
        if needs_newer_gcc(path, base_defs):
            sys.exit("kpac-share-qt: %s needs a newer libstdc++ or libgcc than "
                     "the base image has. Rebuild it with the Kanso GCC 13."
                     % os.path.relpath(path, stage))
        new = rpath_for(path, needed, names, sonames, base_names)
        if new:
            run([PATCHELF, "--set-rpath", new, path])
        elif runpath or rpath:
            run([PATCHELF, "--remove-rpath", path])
        changed += 1
    return changed


def compile_launcher(src, dest):
    run(["gcc", "-O2", "-o", dest, src])
    proc = subprocess.run(
        ["objdump", "-T", dest], capture_output=True, text=True)
    for token in re.findall(r"GLIBC_(\d+)\.(\d+)", proc.stdout):
        if (int(token[0]), int(token[1])) > (2, 38):
            sys.exit("kpac-share-qt: launcher needs GLIBC_%s.%s" % token)


def write_meta(path, name, version, summary, applets, origin):
    with open(path, "w") as fh:
        fh.write("name %s\n" % name)
        fh.write("version %s\n" % version)
        fh.write("architecture x86_64\n")
        fh.write("summary %s\n" % summary)
        fh.write("provides %s = %s\n" % (name, version))
        fh.write("requires kanso_base >= 2026.4\n")
        fh.write("requires qt6-base >= 6.10\n")
        fh.write("requires bglstub >= 1.0.0\n")
        fh.write("kind app\n")
        for category, label, target in applets:
            fh.write("applet\t%s\t%s\t%s\n" % (category, label, target))
        for attribute in origin:
            fh.write("attr\t%s\n" % "\t".join(attribute))


def append_deps(stage, meta):
    run([
        os.path.join(TOOLS, "kpac-deps.sh"),
        "--stage", stage,
        "--append", meta,
        "--base", BASE,
        "--readelf", READELF,
        "--repo-provides", os.path.join(stage, ".repo-provides.txt"),
    ])


def repo_file(stage, sonames):
    path = os.path.join(stage, ".repo-provides.txt")
    with open(path, "w") as fh:
        for soname in sorted(sonames):
            fh.write("so:%s\n" % soname)
    return path


def create(stage, meta, out):
    parent = os.path.dirname(out)
    if parent:
        os.makedirs(parent, exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    # The deps list is not a package member.
    extra = os.path.join(stage, ".repo-provides.txt")
    if os.path.exists(extra):
        os.remove(extra)
    run([KPAC, "create", "--stage", stage, "--meta", meta, "--output", out])


def main(argv):
    if len(argv) < 4 or "-" in argv[3]:
        sys.exit("usage: kpac-share-qt.py <in.kpac> <out.kpac> <version> [--launcher SRC.c]")
    archive, out, version = argv[1], argv[2], argv[3]
    launcher = None
    if len(argv) == 6 and argv[4] == "--launcher":
        launcher = argv[5]
    elif len(argv) != 4:
        sys.exit("usage: kpac-share-qt.py <in.kpac> <out.kpac> <version> [--launcher SRC.c]")
    for tool in (KPAC, PATCHELF, BASE, LIBDIR):
        if not os.path.exists(tool):
            sys.exit("kpac-share-qt: missing %s" % tool)
    sonames, _owners = repo_map()
    name, old_version, summary, applets, origin = header_of(archive)
    stage = out + ".stage"
    extract_tree(archive, stage)
    removed = drop_shared(stage, sonames)
    removed.extend(drop_dangling(stage))
    if launcher:
        # The old launcher names the private plug-in directory.
        bins = []
        bin_dir = os.path.join(stage, "usr/bin")
        if os.path.isdir(bin_dir):
            bins = [os.path.join(bin_dir, item) for item in os.listdir(bin_dir)]
        if len(bins) != 1:
            sys.exit("kpac-share-qt: expected one usr/bin launcher, found %s" % bins)
        compile_launcher(launcher, bins[0])
        os.chmod(bins[0], 0o755)
    base_defs = base_runtime_defs()
    patched = retarget(stage, sonames, base_defs, load_base())
    meta = stage + ".meta"
    write_meta(meta, name, version, summary, applets, origin)
    repo_file(stage, sonames)
    append_deps(stage, meta)
    create(stage, meta, out)
    shutil.rmtree(stage)
    os.remove(meta)
    print("repacked %s %s -> %s" % (name, old_version, version))
    print("removed %d" % len(removed))
    for rel in sorted(removed):
        print("removed %s" % rel)
    print("retargeted %d" % patched)
    print("wrote %s" % out)


if __name__ == "__main__":
    main(sys.argv)
