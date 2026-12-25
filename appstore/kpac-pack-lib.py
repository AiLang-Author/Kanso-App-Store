#!/usr/bin/env python3
# Pack the 2026.4 shared libraries as kind-lib packages.
#
# usage: kpac-pack-lib.py [group or package ...]     (default: all)
#
# The packages are listed in System-Libraries/<group>/packages.json.
# "files" says where each library comes from:
#   host      a library of the machine this runs on, by its SONAME
#   library   a file, from a path or from the Telegram package (kpac:...)
#   plugin    the same, put under plugins/
#
# Each package contains only its own libraries, plug-ins and licenses,
# under usr/lib/kanso/lib/<package>/. RUNPATH is set here to that
# package's lib directory and the lib directories it links. Nothing
# is signed.

import glob
import json
import os
import shutil
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
OS_DIR = os.environ.get(
    "KANSO_OS_DIR", os.path.expanduser("~/kanso-wt/main"))
KPAC = os.environ.get(
    "KPAC", os.path.join(OS_DIR, "build/src/kanso/tools/kpac/kpac"))
PATCHELF = os.environ.get(
    "PATCHELF", os.path.expanduser("~/kanso-br/host/bin/patchelf"))
BASE = os.environ.get(
    "KANSO_BASE_PROVIDES",
    os.path.expanduser("~/kanso-br/images/base-provides-2026.4.txt"))
OUT = os.environ.get(
    "KANSO_LIB_OUT",
    os.path.expanduser("~/kanso-kpac-out/repack-2026.4/lib"))
LGPL = "/usr/share/common-licenses/LGPL-2.1"
STORE = os.environ.get("KANSO_APP_STORE_DIR", os.path.dirname(TOOLS))
GROUPS = os.path.join(STORE, "System-Libraries")
PHASE1 = os.path.expanduser("~/kanso-kpac-out/deps-phase1")

# Places a packages.json may name. Each can be set in the environment.
PLACES = {
    "KANSO_OS_DIR": OS_DIR,
    "KANSO_QT_WORK": "~/kanso-qt",
    "KANSO_QT_PREFIX": "~/kanso-qt/install",
    "KANSO_QT_EXTRA": "~/kanso-telegram/qt-extra",
    "KANSO_TELEGRAM_WORK": "~/kanso-telegram",
}


def telegram_kpac():
    found = sorted(glob.glob(os.path.join(PHASE1, "telegram-desktop-*-x86_64.kpac")))
    if len(found) != 1:
        sys.exit("kpac-pack-lib: expected one telegram-desktop kpac, found %s" % found)
    return found[0]


def expand(path):
    """Replace the leading $NAME of a path with the place it stands for."""
    if not path.startswith("$"):
        return path
    name, _, rest = path[1:].partition("/")
    if name not in PLACES:
        sys.exit("kpac-pack-lib: unknown place $%s" % name)
    place = os.path.expanduser(os.environ.get(name, PLACES[name]))
    return os.path.join(place, rest)


def item_of(entry):
    """One entry of "files" as (kind, ...), the form place_item takes."""
    if "host" in entry:
        return ("lib", entry["host"])
    kind = "file" if "library" in entry else "plug"
    return (kind, entry.get("library") or entry["plugin"],
        expand(entry["from"]))


def load_catalog():
    """Every package of every System-Libraries/<group>/packages.json."""
    catalog = []
    for path in sorted(glob.glob(os.path.join(GROUPS, "*/packages.json"))):
        with open(path, encoding="utf-8") as fh:
            entries = json.load(fh)
        for entry in entries:
            pkg = dict(name=entry["name"], version=entry["version"],
                summary=entry["summary"], deps=entry["depends"],
                group=os.path.basename(os.path.dirname(path)),
                lic=[expand(p) for p in entry.get("licences", [])],
                items=[item_of(e) for e in entry["files"]])
            if "licence_folder" in entry:
                pkg["licdir"] = expand(entry["licence_folder"])
            catalog.append(pkg)
    return catalog


def run(cmd):
    proc = subprocess.run(cmd, text=True, capture_output=True)
    if proc.returncode != 0:
        sys.stderr.write(proc.stdout)
        sys.stderr.write(proc.stderr)
        sys.exit("kpac-pack-lib: command failed: %s" % " ".join(cmd[:6]))
    return proc


def ldconfig_map():
    out = subprocess.check_output(["ldconfig", "-p"], text=True)
    paths = {}
    for line in out.splitlines():
        if "=>" not in line or "x86-64" not in line:
            continue
        name, path = line.split("=>", 1)
        paths.setdefault(name.split()[0], path.strip())
    return paths


def load_base():
    names = set()
    with open(BASE) as fh:
        for line in fh:
            line = line.strip()
            if line.startswith("so:"):
                names.add(line[3:])
    return names


def is_elf(path):
    try:
        with open(path, "rb") as fh:
            return fh.read(4) == b"\x7fELF"
    except OSError:
        return False


def soname_of(path):
    proc = subprocess.run(["readelf", "-d", path], capture_output=True, text=True)
    if proc.returncode != 0:
        return None
    for line in proc.stdout.splitlines():
        if "Library soname:" not in line:
            continue
        i = line.find("[")
        j = line.find("]", i + 1)
        if i >= 0 and j > i:
            return line[i + 1:j]
    return None


def place_library(src, dest_dir, leaf):
    # The versioned file and the SONAME symlink are both members.
    # Copying through realpath stored only the SONAME name, and an
    # extract that kept that one file still left the loader with no
    # libQt6Core.so.6 -> libQt6Core.so.6.10.3 link when the names differ.
    os.makedirs(dest_dir, exist_ok=True)
    if src.startswith("kpac:"):
        dest = os.path.join(dest_dir, leaf)
        run([KPAC, "extract", "--member", src[5:], "--output", dest,
             telegram_kpac()])
        return dest
    if not os.path.lexists(src):
        sys.exit("kpac-pack-lib: missing %s" % src)
    cur = src
    seen = set()
    while os.path.islink(cur):
        if cur in seen:
            sys.exit("kpac-pack-lib: symlink loop %s" % src)
        seen.add(cur)
        target = os.readlink(cur)
        if os.path.isabs(target):
            cur = target
        else:
            cur = os.path.join(os.path.dirname(cur), target)
    if not os.path.isfile(cur):
        sys.exit("kpac-pack-lib: missing %s" % src)
    real_name = os.path.basename(cur)
    dest_real = os.path.join(dest_dir, real_name)
    shutil.copyfile(cur, dest_real)
    if leaf != real_name:
        link = os.path.join(dest_dir, leaf)
        if os.path.lexists(link):
            os.remove(link)
        os.symlink(real_name, link)
    return dest_real


def place_item(item, libdir, plugdir, ld):
    kind = item[0]
    if kind == "lib":
        soname = item[1]
        src = ld.get(soname)
        if not src:
            sys.exit("kpac-pack-lib: ldconfig has no %s" % soname)
        return place_library(src, libdir, soname)
    if kind == "file":
        leaf, src = item[1], item[2]
        return place_library(src, libdir, leaf)
    if kind == "plug":
        rel, src = item[1], item[2]
        dest_dir = os.path.dirname(os.path.join(plugdir, rel))
        return place_library(src, dest_dir, os.path.basename(rel))
    sys.exit("kpac-pack-lib: bad item %s" % (kind,))


def copy_licenses(pkg, stage_pkg):
    dest = os.path.join(stage_pkg, "licenses")
    os.makedirs(dest, exist_ok=True)
    n = 0
    for path in pkg.get("lic") or []:
        if not os.path.isfile(path):
            sys.exit("kpac-pack-lib: license missing %s" % path)
        name = os.path.basename(path)
        if name == "copyright":
            name = os.path.basename(os.path.dirname(path)) + "-copyright"
        shutil.copyfile(path, os.path.join(dest, name))
        os.chmod(os.path.join(dest, name), 0o644)
        n += 1
    licdir = pkg.get("licdir")
    if licdir:
        if not os.path.isdir(licdir):
            sys.exit("kpac-pack-lib: license dir missing %s" % licdir)
        target = os.path.join(dest, "LICENSES")
        shutil.copytree(licdir, target)
        for dirpath, dirnames, filenames in os.walk(target):
            os.chmod(dirpath, 0o755)
            for fn in filenames:
                os.chmod(os.path.join(dirpath, fn), 0o644)
        n += 1
    if n == 0:
        sys.exit("kpac-pack-lib: %s has no license" % pkg["name"])


def rpath_for(pkg):
    dirs = ["/usr/lib/kanso/lib/%s/lib" % pkg["name"]]
    for dep in pkg["deps"]:
        dirs.append("/usr/lib/kanso/lib/%s/lib" % dep)
    return ":".join(dirs)


def stage_package(pkg, work, ld):
    name = pkg["name"]
    root = os.path.join(work, name)
    if os.path.isdir(root):
        shutil.rmtree(root)
    libdir = os.path.join(root, "usr/lib/kanso/lib", name, "lib")
    plugdir = os.path.join(root, "usr/lib/kanso/lib", name, "plugins")
    os.makedirs(libdir, 0o755)
    copied = []
    for item in pkg["items"]:
        dest = place_item(item, libdir, plugdir, ld)
        if is_elf(dest):
            os.chmod(dest, 0o755)
            run([PATCHELF, "--set-rpath", rpath_for(pkg), dest])
        copied.append(dest)
    copy_licenses(pkg, os.path.join(root, "usr/lib/kanso/lib", name))
    for dirpath, dirnames, filenames in os.walk(root):
        os.chmod(dirpath, 0o755)
    return root, copied


def repo_provides(work, packages):
    lines = []
    for pkg in packages:
        root = os.path.join(work, pkg["name"])
        for dirpath, dirnames, filenames in os.walk(root):
            for fn in filenames:
                full = os.path.join(dirpath, fn)
                if not is_elf(full):
                    continue
                soname = soname_of(full)
                if soname:
                    lines.append("so:%s" % soname)
    path = os.path.join(work, "repo-provides.txt")
    with open(path, "w") as fh:
        fh.write("\n".join(sorted(set(lines))) + "\n")
    return path


def write_meta(pkg, stage, repo, meta_path):
    with open(meta_path, "w") as fh:
        fh.write("name %s\n" % pkg["name"])
        fh.write("version %s\n" % pkg["version"])
        fh.write("architecture x86_64\n")
        fh.write("summary %s\n" % pkg["summary"])
        fh.write("provides %s = %s\n" % (pkg["name"], pkg["version"]))
        fh.write("requires kanso_base >= 2026.4\n")
        # Qt 6 keeps the public ABI across minor releases. A 6.10 app
        # runs on a later 6.x qt6-base. Private-API apps do not use this.
        if "qt6-base" in pkg["deps"]:
            fh.write("requires qt6-base >= 6.10\n")
        fh.write("kind lib\n")
    run([
        os.path.join(TOOLS, "kpac-deps.sh"),
        "--stage", stage,
        "--append", meta_path,
        "--base", BASE,
        "--readelf", "/usr/bin/readelf",
        "--repo-provides", repo,
        "--origin", os.path.join(GROUPS, pkg["group"]),
    ])


def create_package(pkg, stage, meta_path):
    os.makedirs(OUT, exist_ok=True)
    # A version must not contain '-': the deps check takes the last
    # hyphen segment as the version.
    if "-" in pkg["version"]:
        sys.exit("kpac-pack-lib: version must not contain '-': %s" % pkg["version"])
    out = os.path.join(
        OUT, "%s-%s-x86_64.kpac" % (pkg["name"], pkg["version"]))
    if os.path.exists(out):
        os.remove(out)
    run([KPAC, "create", "--stage", stage, "--meta", meta_path, "--output", out])
    return out


def check_rpath(path, expect_prefix):
    proc = subprocess.run(["readelf", "-d", path], capture_output=True, text=True)
    if proc.returncode != 0:
        sys.exit("kpac-pack-lib: readelf failed on %s" % path)
    runpath = None
    for line in proc.stdout.splitlines():
        if "RUNPATH" not in line or "[" not in line:
            continue
        i = line.find("[")
        j = line.find("]", i + 1)
        runpath = line[i + 1:j]
    if not runpath or not runpath.startswith(expect_prefix):
        sys.exit("kpac-pack-lib: RUNPATH of %s is %s" % (path, runpath))


def main():
    for tool in (KPAC, PATCHELF, BASE, LGPL):
        if not os.path.exists(tool):
            sys.exit("kpac-pack-lib: missing %s" % tool)
    ld = ldconfig_map()
    base = load_base()
    catalog = load_catalog()
    names = [p["name"] for p in catalog]
    if len(names) != len(set(names)):
        sys.exit("kpac-pack-lib: duplicate package name")
    for pkg in catalog:
        for dep in pkg["deps"]:
            if dep not in names:
                sys.exit("kpac-pack-lib: %s depends on unknown %s" % (pkg["name"], dep))
    packages = catalog
    if len(sys.argv) > 1:
        groups = {p["group"] for p in catalog}
        wanted = []
        for name in sys.argv[1:]:
            wanted += [p["name"] for p in catalog
                if p["group"] == name] if name in groups else [name]
        for name in wanted:
            if name not in names:
                sys.exit("kpac-pack-lib: unknown package %s" % name)
        packages = [p for p in catalog if p["name"] in wanted]
    work = os.path.join(OUT, ".stage")
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work, exist_ok=True)
    staged = []
    for pkg in packages:
        print("stage %s" % pkg["name"], flush=True)
        root, copied = stage_package(pkg, work, ld)
        check_rpath(copied[0], "/usr/lib/kanso/lib/%s/lib" % pkg["name"])
        staged.append((pkg, root))
    repo = repo_provides(work, packages)
    # A packaged SONAME that the base image already provides would make
    # two copies of one identity. Refuse that.
    with open(repo) as fh:
        for line in fh:
            name = line.strip()[3:]
            if name in base:
                sys.exit("kpac-pack-lib: %s is already in the base image" % name)
    if len(sys.argv) > 1:
        # Requires are resolved against library packages already in OUT.
        extra = []
        for filename in sorted(os.listdir(OUT)):
            if not filename.endswith(".kpac"):
                continue
            proc = subprocess.run(
                [KPAC, "info", os.path.join(OUT, filename)],
                capture_output=True, text=True)
            if proc.returncode != 0:
                sys.exit("kpac-pack-lib: info failed for %s" % filename)
            for line in proc.stdout.splitlines():
                if line.startswith("provides\tso:"):
                    extra.append(line.split("\t", 2)[1])
        if extra:
            with open(repo, "a") as fh:
                for item in sorted(set(extra)):
                    fh.write(item + "\n")
    built = []
    for pkg, root in staged:
        meta = os.path.join(work, pkg["name"] + ".meta")
        write_meta(pkg, root, repo, meta)
        out = create_package(pkg, root, meta)
        built.append(out)
        print("packed %s" % out, flush=True)
    check = os.path.join(TOOLS, "kpac-deps-check.sh")
    env = os.environ.copy()
    env["KPAC"] = KPAC
    proc = subprocess.run([check, BASE, OUT], env=env)
    if proc.returncode != 0:
        sys.exit("kpac-pack-lib: deps check failed")
    shutil.rmtree(work)
    print("kpac-pack-lib: %d packages, check passed" % len(built))


if __name__ == "__main__":
    main()
