#!/usr/bin/env python3
"""Pack the Kanso SDK plugin into a .vsix, without npm or vsce.

usage: pack-vsix.py <output folder>

Takes the last committed files of this folder from git, and leaves out what
.vscodeignore names. The same commit always gives the same file. Prints the
path of the .vsix.
"""
import fnmatch
import io
import json
import os
import subprocess
import sys
import tarfile
import zipfile
from xml.sax.saxutils import escape, quoteattr

TYPES = {".vsixmanifest": "text/xml", ".md": "text/markdown",
         ".json": "application/json", ".js": "application/javascript",
         ".png": "image/png", ".svg": "image/svg+xml"}


def ignored(name, patterns):
    return any(name == each or fnmatch.fnmatchcase(name, each)
               or (each.endswith("/**") and name.startswith(each[:-2]))
               for each in patterns)


def manifest(package):
    return ('<?xml version="1.0" encoding="utf-8"?>'
        '<PackageManifest Version="2.0.0" xmlns='
        '"http://schemas.microsoft.com/developer/vsx-schema/2011"><Metadata>'
        '<Identity Language="en-US" Id=%s Version=%s Publisher=%s/>'
        '<DisplayName>%s</DisplayName>'
        '<Description xml:space="preserve">%s</Description>'
        '<Categories>%s</Categories><Properties>'
        '<Property Id="Microsoft.VisualStudio.Code.Engine" Value=%s/>'
        '<Property Id="Microsoft.VisualStudio.Code.ExtensionKind" Value=%s/>'
        '</Properties></Metadata><Installation>'
        '<InstallationTarget Id="Microsoft.VisualStudio.Code"/></Installation>'
        '<Dependencies/><Assets>'
        '<Asset Type="Microsoft.VisualStudio.Code.Manifest"'
        ' Path="extension/package.json" Addressable="true"/>'
        '</Assets></PackageManifest>') % (
            quoteattr(package["name"]), quoteattr(package["version"]),
            quoteattr(package["publisher"]), escape(package["displayName"]),
            escape(package["description"]),
            escape(",".join(package.get("categories", []))),
            quoteattr(package["engines"]["vscode"]),
            quoteattr(",".join(package.get("extensionKind", ["workspace"]))))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    here = os.path.dirname(os.path.abspath(__file__))
    # In a subfolder, git archive takes that folder only.
    archive = subprocess.run(["git", "-C", here, "archive", "HEAD"],
                             check=True, capture_output=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        files = {m.name: tar.extractfile(m).read()
                 for m in tar.getmembers() if m.isfile()}
    patterns = [line.strip() for line in
                files.get(".vscodeignore", b"").decode().splitlines()
                if line.strip() and not line.startswith("#")]
    patterns += [".vscodeignore", os.path.basename(__file__)]
    files = {n: d for n, d in files.items() if not ignored(n, patterns)}
    package = json.loads(files["package.json"])
    suffixes = sorted({os.path.splitext(n)[1] for n in files} - {""}
                      | {".vsixmanifest"})
    types = ('<?xml version="1.0" encoding="utf-8"?><Types xmlns='
        '"http://schemas.openxmlformats.org/package/2006/content-types">'
        + "".join('<Default Extension="%s" ContentType="%s"/>'
                  % (s, TYPES.get(s, "application/octet-stream"))
                  for s in suffixes) + "</Types>")
    path = os.path.join(out, "%s-%s.vsix" % (package["name"], package["version"]))
    entries = [("extension.vsixmanifest", manifest(package).encode()),
               ("[Content_Types].xml", types.encode())]
    entries += [("extension/" + n, files[n]) for n in sorted(files)]
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as made:
        for name, data in entries:
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            made.writestr(info, data)
    print(path)


if __name__ == "__main__":
    main()
