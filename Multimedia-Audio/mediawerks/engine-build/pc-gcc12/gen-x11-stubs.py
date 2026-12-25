#!/usr/bin/env python3
"""Zero-returning Xlib stubs for symbols the Kanso shim does not implement.

gcc -aux-info lists every prototype a header declares. Flags of NC are
declarations with no body. Those become C definitions that return a
zeroed value. The shim already provides the window, event, and image
calls, so those names are left out.
"""
import os
import re
import subprocess
import sys

# Defined with C linkage in Shim.cpp. A second definition will not link.
SKIP = {
    "XOpenDisplay",
    "XCloseDisplay",
    "XFlush",
    "XSync",
    "XPending",
    "XNextEvent",
    "DefaultScreen",
    "RootWindow",
    "DisplayWidth",
    "DisplayHeight",
    "DefaultDepth",
    "DefaultVisual",
    "XDestroyWindow",
    "XStoreName",
    "XMapWindow",
    "XUnmapWindow",
    "XMoveWindow",
    "XResizeWindow",
    "XMoveResizeWindow",
    "XRaiseWindow",
    "XCreateWindow",
    "XCreateSimpleWindow",
    "XChangeWindowAttributes",
    "XSelectInput",
    "XSetTransientForHint",
    "XInternAtom",
    "XSetWMProtocols",
    "XCreateGC",
    "XFreeGC",
    "XSetForeground",
    "XFillRectangle",
    "XCreateImage",
    "XDestroyImage",
    "XPutImage",
}

# Pulled into libX11 so YDK can resolve them without -lXrender.
CORE = [
    "X11/Xlib.h",
    "X11/Xutil.h",
    "X11/Xresource.h",
    "X11/XKBlib.h",
    "X11/Xlibint.h",
    "X11/Xcms.h",
    "X11/Xlocale.h",
    "X11/Xregion.h",
    "X11/ImUtil.h",
    "X11/extensions/Xrender.h",
    "X11/extensions/XShm.h",
    "X11/extensions/sync.h",
    "X11/extensions/shape.h",
    "X11/extensions/Xfixes.h",
    "X11/extensions/Xrandr.h",
    "X11/extensions/XInput.h",
    "X11/extensions/XInput2.h",
    "X11/extensions/Xcomposite.h",
    "X11/extensions/Xdamage.h",
    "X11/extensions/Xinerama.h",
]

# Also installed as their own shared libraries. YDK links several of these.
# Extension headers do not include Xlib.h. The scan and the stub file do.
PRELUDE = ["X11/Xlib.h", "X11/Xproto.h"]

GROUPS = {
    "Xext": [
        "X11/extensions/XShm.h",
        "X11/extensions/sync.h",
        "X11/extensions/shape.h",
    ],
    "Xfixes": ["X11/extensions/Xfixes.h"],
    "Xrender": ["X11/extensions/Xrender.h"],
    "Xrandr": ["X11/extensions/Xrandr.h"],
    "Xi": ["X11/extensions/XInput.h", "X11/extensions/XInput2.h"],
    "Xcomposite": ["X11/extensions/Xcomposite.h"],
    "Xdamage": ["X11/extensions/Xdamage.h"],
    "Xinerama": ["X11/extensions/Xinerama.h"],
}

LINE = re.compile(r"^/\* (.+):(\d+):([A-Z]+) \*/ (.*)$")


def existing(inc, headers):
    found = []
    missing = []
    for header in headers:
        path = os.path.join(inc, header)
        if os.path.isfile(path):
            found.append(header)
        else:
            missing.append(header)
    return found, missing


def aux_prototypes(inc, headers):
    work = "/tmp/kanso-x11-aux"
    os.makedirs(work, exist_ok=True)
    src = os.path.join(work, "scan.c")
    aux = os.path.join(work, "scan.aux")
    with open(src, "w") as fh:
        fh.write("/* generated */\n")
        for header in headers:
            fh.write("#include <%s>\n" % header)
    cmd = [
        "gcc", "-aux-info", aux, "-c", src,
        "-I", inc, "-D_GNU_SOURCE", "-fPIC",
        "-o", os.path.join(work, "scan.o"),
    ]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        sys.stderr.write(proc.stdout)
        sys.stderr.write(proc.stderr)
        raise SystemExit("gcc -aux-info failed for %s" % ", ".join(headers))
    protos = []
    seen = set()
    with open(aux) as fh:
        for raw in fh:
            match = LINE.match(raw.rstrip())
            if not match:
                continue
            path, _line, flags, rest = match.groups()
            if flags != "NC":
                continue
            if "/X11/" not in path.replace("\\", "/"):
                continue
            rest = re.sub(r"\s*/\*.*\*/\s*$", "", rest).strip()
            if not rest.startswith("extern "):
                continue
            body = rest[len("extern "):].strip()
            if body.endswith(";"):
                body = body[:-1].strip()
            parsed = split_decl(body)
            if parsed is None:
                sys.stderr.write("skip prototype: %s\n" % rest)
                continue
            name, text = parsed
            if name in seen or name in SKIP:
                continue
            seen.add(name)
            protos.append((path, name, text))
    return protos


def split_decl(body):
    """Return (name, definition text) for one Xlib prototype."""
    pointer_return = re.search(r"\(\*\s*([A-Za-z_][A-Za-z0-9_]*)\b", body)
    paren = first_param_paren(body)
    if pointer_return and (paren < 0 or pointer_return.start() <= paren):
        name = pointer_return.group(1)
        return name, guard(name, body + " { return 0; }")
    if paren < 0:
        return None
    head = body[:paren].rstrip()
    args = body[paren:]
    name_match = re.search(r"([A-Za-z_][A-Za-z0-9_]*)$", head)
    if not name_match:
        return None
    name = name_match.group(1)
    ret = head[:name_match.start()].strip()
    if not ret:
        return None
    if ret == "void":
        impl = "%s %s%s { }" % (ret, name, args)
    else:
        impl = "%s %s%s {\n    %s _kanso_r;\n    memset(&_kanso_r, 0, sizeof _kanso_r);\n    return _kanso_r;\n}" % (
            ret, name, args, ret)
    return name, guard(name, impl)


def first_param_paren(body):
    """Index of the '(' that opens the function parameter list, or a huge value."""
    depth = 0
    for i, ch in enumerate(body):
        if ch == "(":
            if depth == 0:
                return i
            depth += 1
        elif ch == ")":
            depth = max(0, depth - 1)
    return -1


def guard(name, impl):
    return "#ifdef %s\n#undef %s\n#endif\n%s" % (name, name, impl)


def with_prelude(inc, headers):
    found, _missing = existing(inc, PRELUDE)
    out = []
    for header in found + headers:
        if header not in out:
            out.append(header)
    return out


def write_c(path, headers, protos):
    chunks = [
        "/* Generated by gen-x11-stubs.py. Do not edit. */",
        "#include <string.h>",
    ]
    for header in headers:
        chunks.append("#include <%s>" % header)
    chunks.append("")
    for _path, _name, text in protos:
        chunks.append(text)
        chunks.append("")
    if not protos:
        chunks.append("int kanso_%s_keep;" % os.path.basename(path).replace(".", "_").replace("-", "_"))
        chunks.append("")
    with open(path, "w") as fh:
        fh.write("\n".join(chunks))
    cmd = ["gcc", "-c", "-fPIC", "-I", inc, "-D_GNU_SOURCE", "-o", path + ".o", path]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr)
        raise SystemExit("stub compile failed: %s" % path)


def belongs(path, headers):
    norm = path.replace("\\", "/")
    for header in headers:
        if norm.endswith("/" + header) or norm.endswith(header):
            return True
    return False


def main():
    global inc
    if len(sys.argv) != 3:
        raise SystemExit("usage: gen-x11-stubs.py OUT_DIR INCLUDE_DIR")
    out_dir = sys.argv[1]
    inc = sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)

    core_headers, missing = existing(inc, CORE)
    required = {
        "X11/Xlib.h",
        "X11/Xutil.h",
        "X11/Xlibint.h",
        "X11/XKBlib.h",
        "X11/extensions/XShm.h",
        "X11/extensions/sync.h",
        "X11/extensions/shape.h",
        "X11/extensions/Xrender.h",
    }
    absent = sorted(required.intersection(missing))
    if absent:
        raise SystemExit("missing X headers: %s" % ", ".join(absent))
    if missing:
        sys.stderr.write("optional headers absent: %s\n" % ", ".join(missing))

    core_protos = aux_prototypes(inc, core_headers)
    if len(core_protos) < 50:
        raise SystemExit("only %d X prototypes found; headers look wrong" % len(core_protos))
    write_c(os.path.join(out_dir, "x11-extra.c"), core_headers, core_protos)
    sys.stderr.write("x11-extra.c %d stubs\n" % len(core_protos))

    for lib, headers in GROUPS.items():
        have, _skip = existing(inc, headers)
        if not have:
            write_c(os.path.join(out_dir, lib + ".c"), with_prelude(inc, []), [])
            continue
        scan = with_prelude(inc, have)
        protos = [p for p in aux_prototypes(inc, scan) if belongs(p[0], have)]
        write_c(os.path.join(out_dir, lib + ".c"), scan, protos)
        sys.stderr.write("%s.c %d stubs\n" % (lib, len(protos)))


if __name__ == "__main__":
    main()
