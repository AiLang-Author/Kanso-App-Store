#!/usr/bin/env python3
"""Record, or read, the source folder and commit a package came from.

usage: kpac-origin.py write --folder DIR --stage DIR --append META
       kpac-origin.py read FILE.kpac

A package's metadata has a closed set of directives, and kpac create
refuses any other. The two fields origin_folder and origin_commit are
therefore typed attributes on the first program or file in the package:

    attr <member> KANSO:origin_folder 43535452 <hex>
    attr <member> KANSO:origin_commit 43535452 <hex>

kpac info prints them, and an older reader accepts them.

The folder is <Category>/<app> for an App Store app. A program of the
Kanso OS repository, such as the App Store itself, is written as
kanso-os:src/kanso/<folder>.

write adds "-dirty" to the commit when the folder, or THIRD_PARTY.md, has
changes that are not committed. Such a package cannot be signed, because
nobody can look at what it was built from. A Kanso OS program is linked
with the libraries beside it, so for one the whole of src/, cmake/ and
CMakeLists.txt has to be committed.

read prints "<folder> <commit>", or fails when the package records neither.
KPAC names the kpac binary (default: kpac on PATH).
"""

import argparse
import os
import re
import subprocess
import sys

TYPE_CODE = "43535452"  # 'CSTR', B_STRING_TYPE
FOLDER_NAME = "KANSO:origin_folder"
COMMIT_NAME = "KANSO:origin_commit"

OS_PREFIX = "kanso-os:"
STORE_FOLDER = r"[\w-]+/[\w+.-]+"
OS_FOLDER = r"src/kanso(?:/[\w+.-]+)+"


def fail(reason):
    sys.exit("kpac-origin: " + reason)


def git(folder, *arguments):
    done = subprocess.run(["git", "-C", folder] + list(arguments),
        capture_output=True, text=True)
    if done.returncode != 0:
        fail("git %s: %s" % (arguments[0], done.stderr.strip()))
    return done.stdout.strip()


def origin_of(folder):
    """(recorded folder, commit) for an app folder."""
    top = git(folder, "rev-parse", "--show-toplevel")
    relative = os.path.relpath(os.path.realpath(folder), os.path.realpath(top))
    checked = [relative, "THIRD_PARTY.md"]
    recorded = relative
    if re.fullmatch(OS_FOLDER, relative):
        checked = ["src", "cmake", "CMakeLists.txt"]
        recorded = OS_PREFIX + relative
    elif not re.fullmatch(STORE_FOLDER, relative):
        fail("%s is not <Category>/<app> in its repository" % folder)
    commit = git(top, "rev-parse", "HEAD")
    if git(top, "status", "--porcelain", "--", *checked):
        commit += "-dirty"
    return recorded, commit


def member_for(stage):
    """The regular file that carries the attributes: a program if any."""
    programs = []
    others = []
    for directory, _, names in os.walk(stage):
        for name in names:
            path = os.path.join(directory, name)
            if os.path.islink(path) or not os.path.isfile(path):
                continue
            relative = os.path.relpath(path, stage)
            group = programs if relative.startswith("usr/bin/") else others
            group.append(relative)
    if not programs and not others:
        fail("no file in %s to record the origin on" % stage)
    return min(programs or others)


def write(options):
    folder, commit = origin_of(options.folder)
    member = member_for(options.stage)
    with open(options.append, "a", encoding="utf-8") as meta:
        for name, value in ((FOLDER_NAME, folder), (COMMIT_NAME, commit)):
            meta.write("attr\t%s\t%s\t%s\t%s\n"
                % (member, name, TYPE_CODE, value.encode().hex()))


def read(options):
    kpac = os.environ.get("KPAC", "kpac")
    done = subprocess.run(
        [kpac, "info", options.package], capture_output=True, text=True)
    if done.returncode != 0:
        fail("%s: kpac info failed" % options.package)
    found = {}
    for line in done.stdout.splitlines():
        fields = line.split("\t")
        if len(fields) == 5 and fields[0] == "attr":
            found[fields[2]] = fields[4]
    if FOLDER_NAME not in found or COMMIT_NAME not in found:
        fail("%s records no source folder and commit" % options.package)
    folder, commit = found[FOLDER_NAME], found[COMMIT_NAME]
    if not re.fullmatch("%s|%s%s" % (STORE_FOLDER, OS_PREFIX, OS_FOLDER),
            folder) or ".." in folder \
            or not re.fullmatch(r"[0-9a-f]{40,64}(?:-dirty)?", commit):
        fail("%s records a bad source folder or commit" % options.package)
    print(folder, commit)


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="command", required=True)
    writer = commands.add_parser("write")
    writer.add_argument("--folder", required=True)
    writer.add_argument("--stage", required=True)
    writer.add_argument("--append", required=True)
    writer.set_defaults(run=write)
    reader = commands.add_parser("read")
    reader.add_argument("package")
    reader.set_defaults(run=read)
    options = parser.parse_args()
    options.run(options)


if __name__ == "__main__":
    main()
