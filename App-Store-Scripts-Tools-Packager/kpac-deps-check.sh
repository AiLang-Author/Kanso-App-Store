#!/bin/sh
# Check a directory of .kpac files against a base-provides list.
#
# The directory is the whole set: base, the library packages, and the
# apps. usage: kpac-deps-check.sh [--json] <base-provides> <dir>
# --json prints one JSON object instead, described in README.md.
# Prints requires nobody provides, and exits 1 if any. Exits 1 when two
# library packages provide the same so: name. Also lists other shared
# so: names, and the size of each library file copied into more than one
# package.
set -eu

JSON=0
if [ "${1:-}" = --json ]; then
	JSON=1
	shift
fi
BASE=${1:?base-provides}
DIR=${2:?directory of .kpac}
KPAC=${KPAC:-kpac}
command -v "$KPAC" >/dev/null 2>&1 || KPAC=/usr/local/bin/kpac
[ -x "$KPAC" ] || KPAC=${KANSO_OS_DIR:-$HOME/kanso-wt/main}/build/src/kanso/tools/kpac/kpac
[ -f "$BASE" ] && [ -d "$DIR" ] || {
	echo "kpac-deps-check: base file and package directory are required" >&2
	exit 2
}

BASE="$BASE" DIR="$DIR" KPAC="$KPAC" JSON="$JSON" python3 - << 'PY'
import json, os, subprocess, sys
from collections import defaultdict

base_path = os.environ["BASE"]
directory = os.environ["DIR"]
kpac = os.environ["KPAC"]

base = set()
with open(base_path) as fh:
    for line in fh:
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("so:"):
            base.add(line[3:])
        elif line.startswith("kanso_base "):
            base.add("kanso_base")

packages = sorted(
    name for name in os.listdir(directory)
    if name.endswith(".kpac") and os.path.isfile(os.path.join(directory, name))
)

provides = defaultdict(list)   # name -> [package]
requires = []                  # (package, name)
copies = defaultdict(list)     # basename -> [(package, size)]
kinds = {}                     # package -> lib, cli, or app

def package_of(path):
    base_name = os.path.basename(path)
    # name-version-arch.kpac; the name may contain hyphens.
    if base_name.endswith("-x86_64.kpac"):
        return base_name[:-len("-x86_64.kpac")].rsplit("-", 1)[0]
    return base_name[:-5]

for filename in packages:
    path = os.path.join(directory, filename)
    proc = subprocess.run([kpac, "info", path], capture_output=True, text=True)
    if proc.returncode != 0:
        print("kpac-deps-check: info failed for %s" % filename, file=sys.stderr)
        print(proc.stderr, file=sys.stderr)
        sys.exit(1)
    pkg = package_of(path)
    kinds[pkg] = "app"
    for line in proc.stdout.splitlines():
        if line.startswith("kind\t"):
            kinds[pkg] = line.split("\t", 1)[1].strip() or "app"
            continue
        fields = line.split("\t")
        if len(fields) >= 4 and fields[0] in (
                "provides", "requires", "conflicts", "replaces", "supplements"):
            kind, name = fields[0], fields[1]
            if kind == "provides":
                provides[name].append(pkg)
            elif kind == "requires":
                requires.append((pkg, name))
        elif len(fields) >= 6 and fields[0] == "member" and fields[1] == "file":
            try:
                size = int(fields[3])
            except ValueError:
                continue
            member = fields[5]
            leaf = os.path.basename(member)
            if ".so" in leaf and size > 0:
                copies[leaf].append((pkg, size))

missing = []
for pkg, name in requires:
    key = name[3:] if name.startswith("so:") else name
    if key in base or name in base:
        continue
    if name in provides or key in provides:
        continue
    missing.append((pkg, name))

def clashing_libraries():
    """so: names that two or more library packages provide."""
    found = []
    for name, pkgs in sorted(provides.items()):
        libs = [pkg for pkg in sorted(set(pkgs)) if kinds.get(pkg) == "lib"]
        if name.startswith("so:") and len(libs) >= 2:
            found.append((name, libs))
    return found

if os.environ["JSON"] == "1":
    rows = [{"kind": "unprovided", "package": pkg,
             "message": "requires %s, which nothing provides" % name}
            for pkg, name in missing]
    rows += [{"kind": "clash", "package": libs[0],
              "message": "%s is provided by %s" % (name, ", ".join(libs))}
             for name, libs in clashing_libraries()]
    print(json.dumps({"tool": "kpac-deps-check", "format": 1,
        "ok": not rows, "blocks_signing": False, "findings": rows}))
    sys.exit(1 if rows else 0)

print("packages %d" % len(packages))
if missing:
    print("unprovided:")
    for pkg, name in missing:
        print("  %s requires %s" % (pkg, name))
else:
    print("unprovided: none")

shared = []
lib_clash = clashing_libraries()
for name, pkgs in sorted(provides.items()):
    if not name.startswith("so:"):
        continue
    uniq = sorted(set(pkgs))
    if len(uniq) < 2:
        continue
    shared.append((name, uniq))
if shared:
    print("provided by more than one package:")
    for name, pkgs in shared:
        print("  %s: %s" % (name, ", ".join(pkgs)))
else:
    print("provided by more than one package: none")
if lib_clash:
    print("provided by more than one library package:")
    for name, pkgs in lib_clash:
        print("  %s: %s" % (name, ", ".join(pkgs)))
else:
    print("provided by more than one library package: none")

rows = []
for leaf, items in copies.items():
    pkgs = sorted(set(pkg for pkg, _size in items))
    if len(pkgs) < 2:
        continue
    total = sum(size for _pkg, size in items)
    rows.append((total, len(items), leaf, len(pkgs)))
rows.sort(reverse=True)
print("bundled in more than one package:")
if not rows:
    print("  none")
else:
    print("  %-12s %8s %6s  %s" % ("bytes", "copies", "pkgs", "file"))
    for total, copies_n, leaf, pkgs_n in rows:
        print("  %-12d %8d %6d  %s" % (total, copies_n, pkgs_n, leaf))

sys.exit(1 if missing or lib_clash else 0)
PY
