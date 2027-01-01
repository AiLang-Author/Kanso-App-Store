#!/usr/bin/env python3
"""Fail a package that the Kanso installer would refuse.

The installer (libkpac, vfs/activate.cpp in Kanso OS) lets a package write
only in some folders, and lets two packages share only some directories. A
package outside those rules builds, signs and publishes, and then fails on
every user's machine. This applies the same rules before it is signed:

1. A file or link of an app may only be under PROGRAM_PREFIXES. Below
   /usr/lib/kanso/lib is for library packages only.
2. A library package may only write in /usr/lib/kanso/lib/<package>/.
3. kanso-sdk may write the compiler's files too. kanso-system, which updates
   the system itself, may write the system's folders, but not the kernel
   modules, the database server or the signing key.
4. No package may carry the programs or use the names of the system's core
   apps, except the App Store's own package and the system's.
5. A directory outside SHARED_DIRS belongs to one package. Two packages of
   one run that have the same one cannot be installed together. Neither can
   two that carry the same file, unless one conflicts with the other by
   declaration. A package that is not in the run is not seen: keep every
   directory below a shared one named after the package, as in
   /usr/share/kanso/<package>/licenses.
Command-line packages are installed elsewhere: only rule 4 applies to them.
The lists are the installer's. When it changes, change them here too;
tests/test_install_check.py compares them with a Kanso OS checkout.

usage: kpac-install-check.py [--json] <file.kpac> [...]
--json prints one JSON object instead, described in README.md.
KPAC names the kpac binary (default: kpac on PATH).
"""

import json
import os
import subprocess
import sys

KPAC = os.environ.get("KPAC", "kpac")

PROGRAM_PREFIXES = (
    "/usr/bin/",
    "/usr/lib/kanso/",
    "/usr/share/kanso/",
    "/usr/lib/iceweasel/",
    "/usr/lib/mailhound/",
)

LIB_ROOT = "/usr/lib/kanso/lib"
LIB_PARENTS = {"usr", "usr/lib", "usr/lib/kanso", "usr/lib/kanso/lib"}

CORE_PACKAGES = {
    "deskbar", "filemanager", "tracker", "depot", "drivesetup", "installer",
    "kanso-system", "kanso-updater",
}
# The core names that are published as packages. kanso-updater is the one-time
# step for systems older than 2026.4.1.
CORE_PUBLISHED = {"depot", "kanso-system", "kanso-updater"}
STORE_PACKAGE = "depot"
CORE_PATHS = {
    "/usr/bin/Deskbar",
    "/usr/bin/FileManager",
    "/usr/bin/Depot",
    "/usr/bin/DriveSetup",
    "/usr/bin/Installer",
    "/usr/lib/kanso/apps/Deskbar.so",
    "/usr/lib/kanso/apps/FileManager.so",
    "/usr/lib/kanso/apps/Depot.so",
    "/usr/lib/kanso/apps/DriveSetup.so",
    "/usr/lib/kanso/apps/Installer.so",
}
STORE_PATHS = {"/usr/bin/Depot", "/usr/lib/kanso/apps/Depot.so"}

# vfs/system_update.cpp, path_ok
SYSTEM_PACKAGE = "kanso-system"
SYSTEM_PREFIXES = (
    "/usr/bin/", "/usr/sbin/", "/usr/lib/", "/usr/libexec/", "/usr/share/",
    "/sbin/",
)
SYSTEM_DENIED = (
    "/usr/lib/modules/", "/usr/lib/postgresql/", "/usr/bin/postgres",
    "/usr/share/kanso/keys/",
)

SDK_PACKAGE = "kanso-sdk"
SDK_PREFIXES = (
    "/usr/include/",
    "/usr/libexec/",
    "/usr/lib/gcc/",
    "/usr/lib/cmake/",
)
SDK_PATHS = {
    "/etc/profile.d/kanso-sdk.sh",
    "/usr/lib/libc.so",
    "/usr/lib/libm.so",
    "/usr/lib/libcrypt.so",
}
SDK_LIB_NAMES = {
    "crt1.o", "crti.o", "crtn.o", "Scrt1.o", "grcrt1.o", "rcrt1.o",
    "Mcrt1.o", "crtbegin.o", "crtbeginS.o", "crtbeginT.o",
    "crtend.o", "crtendS.o", "libc_nonshared.a", "libgcc.a",
    "libgcc_eh.a", "libsupc++.a", "libstdc++.a", "libstdc++fs.a",
    "libstdc++exp.a", "libdl.a", "libpthread.a", "librt.a",
    "libutil.a", "libanl.a",
}
SDK_LIB_PREFIXES = ("libgmp.so", "libmpfr.so", "libmpc.so")

SHARED_DIRS = {
    "usr",
    "usr/bin",
    "usr/lib",
    "usr/lib/kanso",
    "usr/lib/kanso/lib",
    "usr/lib/kanso/add-ons",
    "usr/lib/kanso/add-ons/media",
    "usr/lib/kanso/add-ons/media/VST3",
    "usr/lib/kanso/apps",
    "usr/lib/kanso/bin",
    "usr/lib/kanso/boot",
    "usr/lib/kanso/non-packaged",
    "usr/lib/kanso/non-packaged/add-ons",
    "usr/lib/kanso/non-packaged/add-ons/Translators",
    "usr/lib/kanso/non-packaged/add-ons/media",
    "usr/lib/kanso/non-packaged/bin",
    "usr/lib/kanso/non-packaged/lib",
    "usr/lib/kanso/package-links",
    "usr/lib/kanso/servers",
    "usr/share",
    "usr/share/kanso",
    "usr/share/kanso/add-ons",
    "usr/share/kanso/add-ons/Translators",
    "usr/share/kanso/add-ons/media",
    "usr/share/kanso/apps",
    "usr/share/kanso/demos",
    "usr/share/kanso/deskbar",
    "usr/share/kanso/deskbar/menu",
    "usr/share/kanso/deskbar/menu/Internet & Networking",
    "usr/share/kanso/deskbar/menu/Graphics & Media",
    "usr/share/kanso/deskbar/menu/Productivity",
    "usr/share/kanso/deskbar/menu/Development",
    "usr/share/kanso/deskbar/menu/Games",
    "usr/share/kanso/deskbar/menu/Utilities",
    "usr/share/kanso/deskbar/menu/System",
    "usr/share/kanso/deskbar/menu/Desktop applets",
    "usr/share/kanso/deskbar/menu/Preferences",
    "usr/share/kanso/deskbar/menu/Demos",
    "usr/share/kanso/develop",
    "usr/share/kanso/develop/headers",
    "usr/share/kanso/documentation",
    "usr/share/kanso/fonts",
    "usr/share/kanso/non-packaged",
    "usr/share/kanso/non-packaged/develop",
    "usr/share/kanso/non-packaged/develop/headers",
    "usr/share/kanso/non-packaged/documentation",
    "usr/share/kanso/non-packaged/fonts",
    "usr/share/kanso/non-packaged/sounds",
    "usr/share/kanso/packages",
    "usr/share/kanso/preferences",
    "usr/share/kanso/sounds",
    "usr/share/man",
    "usr/share/man/man1",
    "usr/share/man/man8",
}

class Package:
    def __init__(self, path):
        self.path = path
        self.name = self.version = ""
        self.kind = "app"
        self.dirs = set()
        self.files = set()
        self.conflicts = set()
        for line in run("info", path):
            fields = line.split("\t")
            if fields[0] == "kpac" and len(fields) >= 4:
                self.name, self.version = fields[2], fields[3]
            elif fields[0] == "kind" and len(fields) >= 2:
                self.kind = fields[1]
            elif fields[0] == "conflicts" and len(fields) >= 2:
                self.conflicts.add(fields[1])
            elif fields[0] == "member" and len(fields) >= 6:
                # A link has its target after the path.
                if fields[1] == "dir":
                    self.dirs.add(fields[5])
                else:
                    self.files.add(fields[5])
        if not self.name:
            sys.exit("kpac-install-check: %s: no package name" % path)


def run(command, path):
    try:
        done = subprocess.run([KPAC, command, path], capture_output=True)
    except OSError as error:
        sys.exit("kpac-install-check: cannot run %s: %s" % (KPAC, error))
    if done.returncode != 0:
        sys.exit("kpac-install-check: %s: kpac %s failed: %s" % (
            path, command, done.stderr.decode("utf-8", "replace").strip()))
    # Only a newline ends a line: a name may hold other separators.
    return done.stdout.decode("utf-8", "surrogateescape").split("\n")


def components_ok(path):
    return (path.startswith("/")
            and all(part not in ("", ".", "..")
                    for part in path[1:].split("/")))


def under(path, prefixes):
    return any(path.startswith(p) and len(path) > len(p) for p in prefixes)


def in_lib_tree(path):
    return path == LIB_ROOT or path.startswith(LIB_ROOT + "/")


def sdk_ok(path):
    base = path.rsplit("/", 1)[-1]
    return (under(path, SDK_PREFIXES) or path in SDK_PATHS
            or (path.startswith("/usr/lib/")
                and (base in SDK_LIB_NAMES
                     or base.startswith(SDK_LIB_PREFIXES))))


def file_problem(package, path):
    """Why the installer refuses this file, or None."""
    if package.name == SYSTEM_PACKAGE:
        if (components_ok(path) and "\n" not in path
                and under(path, SYSTEM_PREFIXES)
                and not path.startswith(SYSTEM_DENIED)):
            return None
        return "is outside what a system update may replace"
    if path in CORE_PATHS and not (
            package.name == STORE_PACKAGE and path in STORE_PATHS):
        return "is a program of the system"
    if package.kind == "cli":
        return None
    if not components_ok(path) or "\n" in path or "\r" in path:
        return "is not a plain path"
    if package.kind == "lib":
        own = "%s/%s/" % (LIB_ROOT, package.name)
        if not under(path, (own,)):
            return "is outside %s, the only place for this library package" % own
        return None
    if in_lib_tree(path):
        return "is in %s, which is for library packages" % LIB_ROOT
    if under(path, PROGRAM_PREFIXES):
        return None
    if package.name == SDK_PACKAGE and sdk_ok(path):
        return None
    return "is outside the folders a package may write in"


def dir_problem(package, path):
    if package.kind == "cli":
        return None
    if package.kind == "lib":
        own = "%s/%s" % (LIB_ROOT[1:], package.name)
        if (path in LIB_PARENTS or path == own
                or path.startswith(own + "/")):
            return None
        return "is outside /%s, the only place for this library package" % own
    if in_lib_tree("/" + path) and "/" + path != LIB_ROOT:
        return "is in %s, which is for library packages" % LIB_ROOT
    return None


def check(package):
    problems = []
    if package.name in CORE_PACKAGES - CORE_PUBLISHED:
        problems.append("the name %s is kept for the system" % package.name)
    if package.name == SDK_PACKAGE and package.kind == "cli":
        problems.append("the SDK is marked kind cli, which installs only its "
                        "commands and leaves out the compiler behind them")
    for path in sorted(package.files):
        why = file_problem(package, "/" + path)
        if why:
            problems.append("/%s %s" % (path, why))
    for path in sorted(package.dirs):
        why = dir_problem(package, path)
        if why:
            problems.append("/%s %s" % (path, why))
    return problems


def clashes(packages):
    """What two packages of this run both claim. {package path: [text]}"""
    found = {}
    owners = {}
    for package in packages:
        # A system update replaces the system's files and does not own them.
        if package.kind == "cli" or package.name == SYSTEM_PACKAGE:
            continue
        for path in sorted((package.dirs - SHARED_DIRS) | package.files):
            other = owners.setdefault(path, package)
            # Two versions of one package replace each other.
            if (other.name != package.name
                    and other.name not in package.conflicts
                    and package.name not in other.conflicts):
                found.setdefault(package.path, []).append(
                    "/%s is in %s too, and only one package may have it"
                    % (path, other.name))
    return found


def print_json(packages, both):
    rows = [{"package": package.name, "version": package.version,
             "message": text}
            for package in packages
            for text in check(package) + both.get(package.path, [])]
    print(json.dumps({"tool": "kpac-install-check", "format": 1,
        "ok": not rows, "blocks_signing": True, "findings": rows}))
    return 1 if rows else 0


def main(argv):
    as_json = "--json" in argv
    argv = [arg for arg in argv if arg != "--json"]
    if not argv or any(arg.startswith("-") for arg in argv):
        sys.exit("usage: kpac-install-check.py [--json] <file.kpac> [...]")
    packages = [Package(path) for path in argv]
    both = clashes(packages)
    if as_json:
        return print_json(packages, both)
    failed = False
    for package in packages:
        problems = check(package) + both.get(package.path, [])
        label = "%s %s" % (package.name, package.version)
        if not problems:
            print("install ok: %s" % label)
            continue
        failed = True
        for text in problems[:10]:
            print("install fail: %s: %s" % (label, text))
        if len(problems) > 10:
            print("install fail: %s: and %d more" % (label, len(problems) - 10))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
